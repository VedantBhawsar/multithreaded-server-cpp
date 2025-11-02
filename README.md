# Multithreaded HTTP Server with MongoDB Integration

This project implements a high-performance HTTP server using C++ with a thread pool architecture and MongoDB database integration.

## Features

### Server Components

- **Thread Pool**: Efficient worker thread management for handling concurrent requests
- **HTTP Server**: Basic HTTP request handling with routing capabilities
- **MongoDB Integration**: Complete CRUD operations with connection management
- **Singleton Pattern**: Thread-safe database manager implementation

### Database Capabilities

- ✅ **Connection Management**: Automatic connection handling with health checks
- ✅ **CRUD Operations**: Full Create, Read, Update, Delete functionality
- ✅ **Document Management**: JSON to BSON conversion utilities
- ✅ **Error Handling**: Comprehensive exception management
- ✅ **Thread Safety**: Singleton pattern with mutex protection

## Project Structure

```
multithreaded-server-cpp/
├── main.cpp              # Main server implementation with ThreadPool
├── database.hpp          # Complete MongoDB integration (header-only)
├── database_example.cpp  # Comprehensive database usage examples
├── simple_test.cpp       # Basic connection test
├── Makefile             # Build configuration
├── CMakeLists.txt       # CMake build configuration
└── README.md           # This file
```

## Prerequisites

### System Requirements

- C++17 compatible compiler (GCC 7+ or Clang 5+)
- MongoDB C++ Driver (libmongocxx, libbsoncxx)
- pthread support

### Installing MongoDB C++ Driver

#### Ubuntu/Debian:

```bash
sudo apt update
sudo apt install libmongocxx-dev libbsoncxx-dev
```

#### From Source:

```bash
# Install dependencies
sudo apt install cmake libssl-dev libsasl2-dev

# Build and install mongo-c-driver
git clone https://github.com/mongodb/mongo-c-driver.git
cd mongo-c-driver
mkdir cmake-build && cd cmake-build
cmake -DENABLE_AUTOMATIC_INIT_AND_CLEANUP=OFF ..
make -j$(nproc)
sudo make install

# Build and install mongo-cxx-driver
git clone https://github.com/mongodb/mongo-cxx-driver.git
cd mongo-cxx-driver/build
cmake .. -DCMAKE_BUILD_TYPE=Release -DMONGOCXX_OVERRIDE_DEFAULT_INSTALL_PREFIX=OFF
make -j$(nproc)
sudo make install
```

## Building the Project

### Using Make (Recommended)

```bash
# Check MongoDB driver installation
make check_mongo

# Build all targets
make all

# Build specific components
make threadpool_server    # Server without MongoDB
make server_with_db      # Server with MongoDB support
make db_example          # Database usage examples
make simple_test         # Basic connection test
```

### Using CMake

```bash
mkdir build && cd build
cmake ..
make
```

## Database Configuration

### MongoDB Setup

The default configuration connects to MongoDB Atlas:

```cpp
// Default connection string (database.hpp line 40)
uri_string = "mongodb+srv://admin:admin@cluster0.bzq3w4b.mongodb.net/test"
db_name = "sample_mflix"
collection_name = "movies"
```

### Customizing Connection

```cpp
// Get custom database instance
auto* db = DatabaseManager::getInstance(
    "your_connection_string",
    "your_database_name",
    "your_collection_name"
);
```

## API Reference

### DatabaseManager Class

#### Connection Management

```cpp
// Get singleton instance
auto* db = DatabaseManager::getInstance();

// Check connection health
bool connected = db->isConnected();
```

#### Create Operations

```cpp
// Insert single document
auto doc = make_document(kvp("title", "Movie Title"), kvp("year", 2023));
auto id = db->insertDocument(doc.view());

// Insert multiple documents
std::vector<bsoncxx::document::view> docs = {doc1.view(), doc2.view()};
bool success = db->insertDocuments(docs);
```

#### Read Operations

```cpp
// Find by ID
auto doc = db->findById("document_id");

// Find with filter
auto filter = make_document(kvp("genre", "Action"));
auto results = db->findDocuments(filter.view(), 10, 0); // limit, skip

// Find all documents
auto all_docs = db->findAll(100); // limit

// Count documents
int64_t count = db->countDocuments();
```

#### Update Operations

```cpp
// Update by ID
auto update = make_document(kvp("$set", make_document(kvp("rating", 8.5))));
bool updated = db->updateById("document_id", update.view());

// Update multiple documents
auto filter = make_document(kvp("year", 2023));
auto update_doc = make_document(kvp("$set", make_document(kvp("status", "current"))));
int64_t modified_count = db->updateMany(filter.view(), update_doc.view());
```

#### Delete Operations

```cpp
// Delete by ID
bool deleted = db->deleteById("document_id");

// Delete multiple documents
auto filter = make_document(kvp("rating", make_document(kvp("$lt", 5.0))));
int64_t deleted_count = db->deleteMany(filter.view());
```

#### Utility Functions

```cpp
// Convert document to JSON string
std::string json = db->documentToJson(doc.view());

// Convert JSON string to document
auto doc_opt = db->jsonToDocument(json_string);

// Get direct collection access for advanced operations
mongocxx::collection& coll = db->getCollection();
```

## Usage Examples

### Basic Server Usage

```bash
# Run HTTP server on port 8080 with 4 worker threads
./threadpool_server 8080 4
```

### Database Testing

```bash
# Test basic connection
./simple_test

# Run comprehensive database examples
./db_example
```

### Server with Database Integration

```bash
# Build and run server with MongoDB support
make server_with_db
./threadpool_server_db 8080 4
```

## Code Examples

### Document Creation and Insertion

```cpp
#include "database.hpp"

int main() {
    auto* db = DatabaseManager::getInstance();

    // Create a movie document
    auto movie = make_document(
        kvp("title", "The Matrix"),
        kvp("year", 1999),
        kvp("genre", "Sci-Fi"),
        kvp("rating", 8.7),
        kvp("cast", make_array("Keanu Reeves", "Laurence Fishburne"))
    );

    // Insert the document
    auto id = db->insertDocument(movie.view());
    if (id) {
        std::cout << "Inserted with ID: " << *id << std::endl;
    }

    return 0;
}
```

### Query and Update Operations

```cpp
// Find high-rated movies
auto filter = make_document(
    kvp("rating", make_document(kvp("$gte", 8.0)))
);

auto movies = db->findDocuments(filter.view());
std::cout << "Found " << movies.size() << " high-rated movies" << std::endl;

// Update all movies from a specific year
auto year_filter = make_document(kvp("year", 1999));
auto update_doc = make_document(
    kvp("$set", make_document(kvp("classic", true)))
);

auto updated_count = db->updateMany(year_filter.view(), update_doc.view());
std::cout << "Marked " << updated_count << " movies as classics" << std::endl;
```

## Error Handling

The database manager includes comprehensive error handling:

- Connection failures
- Invalid document operations
- Network timeouts
- Authentication errors
- Query syntax errors

All methods use appropriate return types (`std::optional`, `bool`, counts) to indicate success/failure.

## Performance Considerations

### Thread Safety

- Singleton pattern with mutex protection
- MongoDB C++ driver is thread-safe by default
- Connection pooling handled internally by the driver

### Best Practices

- Use connection health checks periodically
- Implement proper error handling for all operations
- Use appropriate indexes in your MongoDB collections
- Consider using bulk operations for multiple documents

## Troubleshooting

### Common Issues

1. **Compilation Errors**

   ```bash
   # Check if MongoDB C++ driver is installed
   make check_mongo

   # Install if missing
   make install_mongo_driver
   ```

2. **Connection Failures**

   - Verify MongoDB connection string
   - Check network connectivity
   - Verify authentication credentials
   - Ensure MongoDB server is running

3. **Linking Errors**

   ```bash
   # Check library paths
   pkg-config --libs libmongocxx libbsoncxx

   # Update LD_LIBRARY_PATH if needed
   export LD_LIBRARY_PATH=/usr/local/lib:$LD_LIBRARY_PATH
   ```

## Advanced Usage

### Custom Exception Handling

```cpp
try {
    auto* db = DatabaseManager::getInstance();
    // Database operations...
} catch (const mongocxx::exception& e) {
    std::cerr << "MongoDB error: " << e.what() << std::endl;
} catch (const bsoncxx::exception& e) {
    std::cerr << "BSON error: " << e.what() << std::endl;
} catch (const std::exception& e) {
    std::cerr << "General error: " << e.what() << std::endl;
}
```

### Integration with HTTP Server

The database manager can be easily integrated with the HTTP server to create RESTful APIs:

```cpp
// In your HTTP handler
void handleMoviesRequest(int client_fd, const std::string& path) {
    auto* db = DatabaseManager::getInstance();

    if (path == "/movies") {
        auto movies = db->findAll(50); // Get first 50 movies
        std::string json_response = "[";

        for (size_t i = 0; i < movies.size(); ++i) {
            if (i > 0) json_response += ",";
            json_response += db->documentToJson(movies[i].view());
        }
        json_response += "]";

        // Send HTTP response with JSON data
        send_json_response(client_fd, json_response);
    }
}
```

## Contributing

1. Fork the repository
2. Create a feature branch
3. Add comprehensive tests
4. Ensure all builds pass
5. Submit a pull request

## License

This project is provided as-is for educational and development purposes.
