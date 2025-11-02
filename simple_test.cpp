// simple_test.cpp
// Simple test to verify MongoDB connection
#include "database.hpp"
#include <iostream>

int main()
{
  std::cout << "Testing MongoDB Connection..." << std::endl;

  try
  {
    // Get database instance
    auto *db = DatabaseManager::getInstance();

    // Test connection
    if (db->isConnected())
    {
      std::cout << "✓ Successfully connected to MongoDB!" << std::endl;

      // Test basic operations
      std::cout << "\nTesting basic operations..." << std::endl;

      // Count documents
      auto count = db->countDocuments();
      std::cout << "Total documents in collection: " << count << std::endl;

      std::cout << "✓ Database test completed successfully!" << std::endl;
      return 0;
    }
    else
    {
      std::cerr << "✗ Failed to connect to MongoDB!" << std::endl;
      return 1;
    }
  }
  catch (const std::exception &e)
  {
    std::cerr << "✗ Error: " << e.what() << std::endl;
    return 1;
  }
}
