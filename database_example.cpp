// database_example.cpp
// Example usage of DatabaseManager
// Compile with: g++ -std=c++17 database_example.cpp -o db_example $(pkg-config --cflags --libs libmongocxx)

#include "database.hpp"
#include <iostream>
#include <string>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;

void demonstrateBasicOperations()
{
  std::cout << "\n=== Database Operations Demo ===" << std::endl;

  try
  {
    // Get database instance (Singleton pattern)
    auto *db = DatabaseManager::getInstance();

    if (!db->isConnected())
    {
      std::cerr << "Failed to connect to database!" << std::endl;
      return;
    }

    std::cout << "✓ Database connection successful!" << std::endl;

    // 1. INSERT OPERATIONS
    std::cout << "\n--- INSERT OPERATIONS ---" << std::endl;

    // Insert a single movie document
    auto movie_doc = make_document(
        kvp("title", "The Matrix"),
        kvp("year", 1999),
        kvp("genre", "Sci-Fi"),
        kvp("director", "The Wachowskis"),
        kvp("rating", 8.7));

    auto inserted_id = db->insertDocument(movie_doc.view());
    if (inserted_id)
    {
      std::cout << "✓ Inserted movie with ID: " << *inserted_id << std::endl;
    }

    // Insert multiple documents
    std::vector<bsoncxx::document::view> movies;

    auto movie2 = make_document(
        kvp("title", "Inception"),
        kvp("year", 2010),
        kvp("genre", "Sci-Fi"),
        kvp("director", "Christopher Nolan"),
        kvp("rating", 8.8));

    auto movie3 = make_document(
        kvp("title", "Pulp Fiction"),
        kvp("year", 1994),
        kvp("genre", "Crime"),
        kvp("director", "Quentin Tarantino"),
        kvp("rating", 8.9));

    movies.push_back(movie2.view());
    movies.push_back(movie3.view());

    if (db->insertDocuments(movies))
    {
      std::cout << "✓ Inserted " << movies.size() << " movies successfully!" << std::endl;
    }

    // 2. READ OPERATIONS
    std::cout << "\n--- READ OPERATIONS ---" << std::endl;

    // Count all documents
    auto total_count = db->countDocuments();
    std::cout << "Total movies in database: " << total_count << std::endl;

    // Find movies by genre
    auto filter = make_document(kvp("genre", "Sci-Fi"));
    auto scifi_movies = db->findDocuments(filter.view());
    std::cout << "Sci-Fi movies found: " << scifi_movies.size() << std::endl;

    for (const auto &movie : scifi_movies)
    {
      std::cout << "  - " << db->documentToJson(movie.view()) << std::endl;
    }

    // Find movies with rating > 8.5
    auto rating_filter = make_document(
        kvp("rating", make_document(kvp("$gt", 8.5))));
    auto high_rated = db->findDocuments(rating_filter.view());
    std::cout << "\nHigh rated movies (>8.5): " << high_rated.size() << std::endl;

    // 3. UPDATE OPERATIONS
    std::cout << "\n--- UPDATE OPERATIONS ---" << std::endl;

    if (inserted_id)
    {
      // Update the rating of our inserted movie
      auto update_doc = make_document(
          kvp("$set", make_document(kvp("rating", 9.0))));

      if (db->updateById(*inserted_id, update_doc.view()))
      {
        std::cout << "✓ Updated movie rating successfully!" << std::endl;
      }
    }

    // Update all movies from 1999 to add a "classic" field
    auto year_filter = make_document(kvp("year", 1999));
    auto classic_update = make_document(
        kvp("$set", make_document(kvp("classic", true))));

    auto updated_count = db->updateMany(year_filter.view(), classic_update.view());
    std::cout << "✓ Marked " << updated_count << " movies from 1999 as classics" << std::endl;

    // 4. DELETE OPERATIONS (Commented out to preserve data)
    std::cout << "\n--- DELETE OPERATIONS (Demo only) ---" << std::endl;

    // Delete movies with rating < 7.0 (if any)
    auto low_rating_filter = make_document(
        kvp("rating", make_document(kvp("$lt", 7.0))));

    auto delete_count = db->deleteMany(low_rating_filter.view());
    std::cout << "✓ Deleted " << delete_count << " low-rated movies" << std::endl;

    std::cout << "\n=== Demo Complete ===" << std::endl;
  }
  catch (const std::exception &e)
  {
    std::cerr << "Error: " << e.what() << std::endl;
  }
}

int main()
{
  std::cout << "MongoDB C++ Driver Demo" << std::endl;
  std::cout << "=======================" << std::endl;

  demonstrateBasicOperations();

  return 0;
}
