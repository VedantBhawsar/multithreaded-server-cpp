# Makefile for Multithreaded Server with MongoDB
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
MONGODB_CFLAGS = $(shell pkg-config --cflags libmongocxx libbsoncxx)
MONGODB_LIBS = $(shell pkg-config --libs libmongocxx libbsoncxx)
THREAD_FLAGS = -pthread

# Targets
.PHONY: all clean server db_example

all: threadpool_server db_example

# Main server (without MongoDB for now)
threadpool_server: main.cpp
	$(CXX) $(CXXFLAGS) $(THREAD_FLAGS) main.cpp -o threadpool_server

# Server with MongoDB support
server_with_db: main.cpp database.hpp
	$(CXX) $(CXXFLAGS) $(THREAD_FLAGS) $(MONGODB_CFLAGS) -DUSE_MONGODB main.cpp $(MONGODB_LIBS) -o threadpool_server_db

# Database example
db_example: database_example.cpp database.hpp
	$(CXX) $(CXXFLAGS) $(MONGODB_CFLAGS) database_example.cpp $(MONGODB_LIBS) -o db_example

# Simple test
simple_test: simple_test.cpp database.hpp
	$(CXX) $(CXXFLAGS) $(MONGODB_CFLAGS) simple_test.cpp $(MONGODB_LIBS) -o simple_test

# Test MongoDB connection
test_db: db_example
	./db_example

# Clean build artifacts
clean:
	rm -f threadpool_server threadpool_server_db db_example

# Check if MongoDB C++ driver is installed
check_mongo:
	@echo "Checking MongoDB C++ driver installation..."
	@pkg-config --exists libmongocxx && echo "✓ libmongocxx found" || echo "✗ libmongocxx not found"
	@pkg-config --exists libbsoncxx && echo "✓ libbsoncxx found" || echo "✗ libbsoncxx not found"
	@echo "MongoDB CFLAGS: $(MONGODB_CFLAGS)"
	@echo "MongoDB LIBS: $(MONGODB_LIBS)"

# Install MongoDB C++ driver (Ubuntu/Debian)
install_mongo_driver:
	@echo "Installing MongoDB C++ driver..."
	sudo apt update
	sudo apt install -y libmongocxx-dev libbsoncxx-dev

# Run server
run: threadpool_server
	./threadpool_server 8080 4

# Help
help:
	@echo "Available targets:"
	@echo "  all                - Build all targets"
	@echo "  threadpool_server  - Build server without MongoDB"
	@echo "  server_with_db     - Build server with MongoDB support"
	@echo "  db_example         - Build database example"
	@echo "  test_db            - Run database example"
	@echo "  check_mongo        - Check MongoDB driver installation"
	@echo "  install_mongo_driver - Install MongoDB C++ driver"
	@echo "  run                - Run the server on port 8080 with 4 threads"
	@echo "  clean              - Clean build artifacts"
