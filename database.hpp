#ifndef DATABASE_HPP
#define DATABASE_HPP

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/oid.hpp>
#include <bsoncxx/exception/exception.hpp>
#include <mongocxx/client.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/database.hpp>
#include <mongocxx/exception/exception.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/uri.hpp>
#include <mongocxx/result/insert_one.hpp>
#include <mongocxx/result/update.hpp>
#include <mongocxx/result/delete.hpp>

#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <optional>
#include <vector>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_array;
using bsoncxx::builder::basic::make_document;

class DatabaseManager
{
private:
  std::unique_ptr<mongocxx::instance> instance_;
  std::unique_ptr<mongocxx::client> client_;
  mongocxx::database db_;
  mongocxx::collection collection_;

  static std::unique_ptr<DatabaseManager> instance_ptr_;
  static std::mutex mutex_;

  // Private constructor for singleton
  DatabaseManager(const std::string &uri_string, const std::string &db_name, const std::string &collection_name);

public:
  // Singleton pattern
  static DatabaseManager *getInstance(
      const std::string &uri_string = "mongodb+srv://admin:admin@cluster0.bzq3w4b.mongodb.net/test",
      const std::string &db_name = "sample_mflix",
      const std::string &collection_name = "movies");

  // Delete copy constructor and assignment operator
  DatabaseManager(const DatabaseManager &) = delete;
  DatabaseManager &operator=(const DatabaseManager &) = delete;

  // Destructor
  ~DatabaseManager();

  // Connection health check
  bool isConnected();

  // CRUD Operations

  // CREATE - Insert a single document
  std::optional<std::string> insertDocument(const bsoncxx::document::view &doc);

  // CREATE - Insert multiple documents
  bool insertDocuments(const std::vector<bsoncxx::document::view> &docs);

  // READ - Find a single document by ID
  std::optional<bsoncxx::document::value> findById(const std::string &id);

  // READ - Find documents by query
  std::vector<bsoncxx::document::value> findDocuments(
      const bsoncxx::document::view &filter,
      int limit = 0,
      int skip = 0);

  // READ - Find all documents
  std::vector<bsoncxx::document::value> findAll(int limit = 0, int skip = 0);

  // READ - Count documents
  int64_t countDocuments(const bsoncxx::document::view &filter = {});

  // UPDATE - Update a single document by ID
  bool updateById(const std::string &id, const bsoncxx::document::view &update);

  // UPDATE - Update documents by filter
  int64_t updateMany(const bsoncxx::document::view &filter, const bsoncxx::document::view &update);

  // DELETE - Delete a single document by ID
  bool deleteById(const std::string &id);

  // DELETE - Delete documents by filter
  int64_t deleteMany(const bsoncxx::document::view &filter);

  // Utility functions
  std::string documentToJson(const bsoncxx::document::view &doc);
  std::optional<bsoncxx::document::value> jsonToDocument(const std::string &json);

  // Get collection reference for advanced operations
  mongocxx::collection &getCollection() { return collection_; }
};

// Static member definitions
std::unique_ptr<DatabaseManager> DatabaseManager::instance_ptr_ = nullptr;
std::mutex DatabaseManager::mutex_;

// Implementation

DatabaseManager::DatabaseManager(const std::string &uri_string, const std::string &db_name, const std::string &collection_name)
{
  try
  {
    // Initialize MongoDB driver instance
    instance_ = std::make_unique<mongocxx::instance>();

    // Create client
    mongocxx::uri uri(uri_string);
    client_ = std::make_unique<mongocxx::client>(uri);

    // Get database and collection
    db_ = (*client_)[db_name];
    collection_ = db_[collection_name];

    std::cout << "Connected to MongoDB successfully!" << std::endl;
    std::cout << "Database: " << db_name << ", Collection: " << collection_name << std::endl;
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "MongoDB connection error: " << e.what() << std::endl;
    throw;
  }
}

DatabaseManager *DatabaseManager::getInstance(const std::string &uri_string, const std::string &db_name, const std::string &collection_name)
{
  std::lock_guard<std::mutex> lock(mutex_);
  if (instance_ptr_ == nullptr)
  {
    instance_ptr_ = std::unique_ptr<DatabaseManager>(new DatabaseManager(uri_string, db_name, collection_name));
  }
  return instance_ptr_.get();
}

DatabaseManager::~DatabaseManager()
{
  std::cout << "DatabaseManager destroyed" << std::endl;
}

bool DatabaseManager::isConnected()
{
  try
  {
    // Ping the database to check connection
    auto result = db_.run_command(make_document(kvp("ping", 1)));
    return true;
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Connection check failed: " << e.what() << std::endl;
    return false;
  }
}

std::optional<std::string> DatabaseManager::insertDocument(const bsoncxx::document::view &doc)
{
  try
  {
    auto result = collection_.insert_one(doc);
    if (result)
    {
      return result->inserted_id().get_oid().value.to_string();
    }
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Insert error: " << e.what() << std::endl;
  }
  return std::nullopt;
}

bool DatabaseManager::insertDocuments(const std::vector<bsoncxx::document::view> &docs)
{
  try
  {
    auto result = collection_.insert_many(docs);
    return result && result->inserted_count() == static_cast<int32_t>(docs.size());
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Insert many error: " << e.what() << std::endl;
    return false;
  }
}

std::optional<bsoncxx::document::value> DatabaseManager::findById(const std::string &id)
{
  try
  {
    bsoncxx::oid oid(id);
    auto filter = make_document(kvp("_id", oid));
    auto result = collection_.find_one(filter.view());
    if (result)
    {
      return *result;
    }
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Find by ID error: " << e.what() << std::endl;
  }
  return std::nullopt;
}

std::vector<bsoncxx::document::value> DatabaseManager::findDocuments(
    const bsoncxx::document::view &filter, int limit, int skip)
{

  std::vector<bsoncxx::document::value> results;
  try
  {
    mongocxx::options::find opts{};
    if (limit > 0)
      opts.limit(limit);
    if (skip > 0)
      opts.skip(skip);

    auto cursor = collection_.find(filter, opts);
    for (auto &&doc : cursor)
    {
      results.emplace_back(bsoncxx::document::value{doc});
    }
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Find documents error: " << e.what() << std::endl;
  }
  return results;
}

std::vector<bsoncxx::document::value> DatabaseManager::findAll(int limit, int skip)
{
  return findDocuments({}, limit, skip);
}

int64_t DatabaseManager::countDocuments(const bsoncxx::document::view &filter)
{
  try
  {
    return collection_.count_documents(filter);
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Count documents error: " << e.what() << std::endl;
    return -1;
  }
}

bool DatabaseManager::updateById(const std::string &id, const bsoncxx::document::view &update)
{
  try
  {
    bsoncxx::oid oid(id);
    auto filter = make_document(kvp("_id", oid));
    auto result = collection_.update_one(filter.view(), update);
    return result && result->modified_count() > 0;
  }
  catch (const bsoncxx::exception &e)
  {
    std::cerr << "Update by ID error: " << e.what() << std::endl;
    return false;
  }
}

int64_t DatabaseManager::updateMany(const bsoncxx::document::view &filter, const bsoncxx::document::view &update)
{
  try
  {
    auto result = collection_.update_many(filter, update);
    return result ? result->modified_count() : 0;
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Update many error: " << e.what() << std::endl;
    return 0;
  }
}

bool DatabaseManager::deleteById(const std::string &id)
{
  try
  {
    bsoncxx::oid oid(id);
    auto filter = make_document(kvp("_id", oid));
    auto result = collection_.delete_one(filter.view());
    return result && result->deleted_count() > 0;
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Delete by ID error: " << e.what() << std::endl;
    return false;
  }
}

int64_t DatabaseManager::deleteMany(const bsoncxx::document::view &filter)
{
  try
  {
    auto result = collection_.delete_many(filter);
    return result ? result->deleted_count() : 0;
  }
  catch (const mongocxx::exception &e)
  {
    std::cerr << "Delete many error: " << e.what() << std::endl;
    return 0;
  }
}

std::string DatabaseManager::documentToJson(const bsoncxx::document::view &doc)
{
  return bsoncxx::to_json(doc);
}

std::optional<bsoncxx::document::value> DatabaseManager::jsonToDocument(const std::string &json)
{
  try
  {
    return bsoncxx::from_json(json);
  }
  catch (const bsoncxx::exception &e)
  {
    std::cerr << "JSON to document conversion error: " << e.what() << std::endl;
    return std::nullopt;
  }
}

#endif // DATABASE_HPP
