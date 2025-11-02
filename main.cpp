// main.cpp
// g++ -std=c++17 main.cpp -o threadpool_server -pthread
// Run: ./threadpool_server 8080 4   (port and number of worker threads)
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <atomic>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <fstream>
#include <functional>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <filesystem>
#include "database.hpp"

namespace fs = std::filesystem;

class ThreadPool
{
public:
  ThreadPool(size_t n) : stop(false)
  {
    for (size_t i = 0; i < n; ++i)
    {
      workers.emplace_back([this]
                           {
                for (;;) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->mtx);
                        this->cv.wait(lock, [this] { return this->stop || !this->tasks.empty(); });
                        if (this->stop && this->tasks.empty()) return;
                        task = std::move(this->tasks.front());
                        this->tasks.pop_front();
                    }
                    task();
                } });
    }
  }
  ~ThreadPool()
  {
    {
      std::unique_lock<std::mutex> lock(mtx);
      stop = true;
    }
    cv.notify_all();
    for (auto &t : workers)
      t.join();
  }
  void enqueue(std::function<void()> f)
  {
    {
      std::unique_lock<std::mutex> lock(mtx);
      tasks.emplace_back(std::move(f));
    }
    cv.notify_one();
  }

  std::vector<std::string> paths;
  std::unordered_map<std::string, std::string> routeMap;

private:
  std::vector<std::thread> workers;
  std::deque<std::function<void()>> tasks;
  std::mutex mtx;
  std::condition_variable cv;
  bool stop;
};

std::string create_response_body(const std::string &status_line, const std::string &headers, const std::string &response_body)
{
  return status_line + headers + response_body;
}

void loadRoutes(ThreadPool &pool, const std::string &templateDir)
{
  for (const auto &entry : fs::directory_iterator(templateDir))
  {
    if (fs::is_regular_file(entry.status()))
    {
      std::string name = entry.path().stem().string(); // e.g. "home"
      if (name != "index")
      {
        pool.routeMap["/" + name] = entry.path().string();
      }
    }
  }
  pool.routeMap["/"] = templateDir + "/index.html"; // root route
}

std::string readFile(const std::string &path)
{
  std::ifstream t(path);
  if (!t.is_open())
    return "File not found";
  std::ostringstream ss;
  ss << t.rdbuf();
  return ss.str();
}

void get(ThreadPool &pool, int client_fd, const std::string &path)
{
  std::string body;
  std::stringstream buffer;
  if (pool.routeMap.find(path) != pool.routeMap.end())
  {
    body = readFile(pool.routeMap[path]);
  }
  else
  {
    body = readFile("./templates/404.html");
  }

  std::string response =
      "HTTP/1.0 200 OK\r\n"
      "Content-Type: text/html; charset=utf-8\r\n"
      "Content-Length: " +
      std::to_string(body.length()) + "\r\n"
                                      "Connection: close\r\n"
                                      "\r\n";

  response += body;
  write(client_fd, response.c_str(), response.size());
  std::cout << "Sent response for GET request\n";
  close(client_fd);
}

void post(ThreadPool &pool, int client_fd, const std::string &path, const std::string &body)
{
  auto *db = DatabaseManager::getInstance();

  // Find the position of name and email in the body string
  size_t name_pos = body.find("\"name\":\"");
  size_t email_pos = body.find("\"email\":\"");
  size_t password_pos = body.find("\"password\":\"");

  if (name_pos == std::string::npos || email_pos == std::string::npos || password_pos == std::string::npos)
  {
    // Handle error case
    std::string error = "Invalid request body";
    write(client_fd, error.c_str(), error.length());
    close(client_fd);
    return;
  }

  // Extract name and email
  name_pos += 8;  // Length of "\"name\":\""
  email_pos += 9; // Length of "\"email\":\""

  size_t name_end = body.find("\"", name_pos);
  size_t email_end = body.find("\"", email_pos);

  std::string name = body.substr(name_pos, name_end - name_pos);
  std::string email = body.substr(email_pos, email_end - email_pos);

  auto doc = make_document(
      kvp("name", name),
      kvp("email", email),
      kvp("password", body.substr(password_pos + 12, body.find("\"", password_pos + 12) - (password_pos + 12))));

  auto id = db->insertDocument(doc.view());
  if (id)
  {
    std::cout << "Inserted user profile with ID: " << *id << std::endl;
  }
}

void handle_client(ThreadPool &pool, int client_fd)
{
  char buffer[8192];
  ssize_t n = read(client_fd, buffer, sizeof(buffer) - 1);
  if (n <= 0)
  {
    close(client_fd);
    return;
  }
  buffer[n] = '\0';
  std::istringstream ss(buffer);
  std::string method, path, proto;
  ss >> method >> path >> proto;

  std::string response_body;
  std::string status_line = "HTTP/1.0 200 OK\r\n";
  std::string headers = "Content-Type: text/html; charset=utf-8\r\n";

  if (method == "GET")
  {
    std::cout << "Handling GET request for " << path << std::endl;
    get(pool, client_fd, path);
    return;
  }
  else if (method == "POST")
  {
    std::cout << "Handling POST request for " << path << std::endl;
    // Read headers to find Content-Length
    std::string line;
    size_t content_length = 0;
    while (std::getline(ss, line) && line != "\r")
    {
      if (line.find("Content-Length:") != std::string::npos)
      {
        content_length = std::stoul(line.substr(16));
      }
    }
    // Read body
    std::string body;
    if (content_length > 0)
    {
      body.resize(content_length);
      ss.read(&body[0], content_length);
    }
    post(pool, client_fd, path, body);
    return;
  }
  else
  {
    std::string filename = "index.html";
    if (path != "/" && path.size() > 1)
    {
      if (path.find("..") != std::string::npos)
      {
        status_line = "HTTP/1.0 400 Bad Request\r\n";
        response_body = "<html><body><h1>400 Bad Request</h1></body></html>";
      }
      else
      {
        filename = path.substr(1);
      }
    }
    if (response_body.empty())
    {
      std::ifstream ifs(filename);
      if (!ifs)
      {
        status_line = "HTTP/1.0 404 Not Found\r\n";
        response_body = "<html><body><h1>404 Not Found</h1></body></html>";
      }
      else
      {
        std::ostringstream oss;
        oss << ifs.rdbuf();
        response_body = oss.str();
      }
    }
    headers += "Content-Length: " + std::to_string(response_body.size()) + "\r\n";
    headers += "Connection: close\r\n\r\n";
    std::string full = status_line + headers + response_body;
    write(client_fd, full.c_str(), full.size());
    close(client_fd);
  }
}

int main(int argc, char *argv[])
{
  if (argc != 4)
  {
    std::cerr << "Usage: " << argv[0] << " <port> <num_workers> <mongo_url>\n";
    return 1;
  }
  int port = std::stoi(argv[1]);
  int num_workers = std::stoi(argv[2]);
  std::string mongo_url = argv[3];

  int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0)
  {
    perror("socket");
    return 1;
  }

  int opt = 1;
  setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = INADDR_ANY;
  addr.sin_port = htons(port);

  if (bind(listen_fd, (sockaddr *)&addr, sizeof(addr)) < 0)
  {
    perror("bind");
    return 1;
  }
  if (listen(listen_fd, 128) < 0)
  {
    perror("listen");
    return 1;
  }

  ThreadPool pool(num_workers);
  auto *db = DatabaseManager::getInstance(mongo_url, "users", "profiles");
  std::cout
      << "ThreadPool server listening on " << port << " with " << num_workers << " workers\n";
  loadRoutes(pool, "./templates");

  while (true)
  {
    sockaddr_in client{};
    socklen_t client_len = sizeof(client);
    int client_fd = accept(listen_fd, (sockaddr *)&client, &client_len);
    if (client_fd < 0)
    {
      perror("accept");
      continue;
    }

    // Move handling to threadpool
    pool.enqueue([&pool, client_fd]
                 { handle_client(pool, client_fd); });
  }

  close(listen_fd);
  return 0;
}
