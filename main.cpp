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
  if (argc != 3)
  {
    std::cerr << "Usage: " << argv[0] << " <port> <num_workers>\n";
    return 1;
  }
  int port = std::stoi(argv[1]);
  int num_workers = std::stoi(argv[2]);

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
  std::cout << "ThreadPool server listening on " << port << " with " << num_workers << " workers\n";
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
