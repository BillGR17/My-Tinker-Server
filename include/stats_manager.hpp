#ifndef STATS_MANAGER_HPP
#define STATS_MANAGER_HPP

#include <chrono>
#include <condition_variable>
#include <crow/http_response.h>
#include <crow/json.h>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class StatsManager {
public:
  using Collector = std::function<std::string()>;

  StatsManager() = default;
  ~StatsManager(); // stops and joins the workers
  StatsManager(const StatsManager &) = delete;
  StatsManager &operator=(const StatsManager &) = delete;

  void register_metric(const std::string &name, std::chrono::seconds interval, Collector collect);

  crow::response get_all();

  // Stops all workers (the destructor calls this). Waits for collectors that are currently running.
  void stop();

private:
  struct MetricSlot {
    std::string name;
    Collector collect;
    std::chrono::seconds interval{0};
    std::string value = "Loading...";
  };

  void worker_loop(MetricSlot &slot);

  std::mutex mutex_;
  std::condition_variable wake_;
  bool stopping_ = false;
  std::vector<std::unique_ptr<MetricSlot>> metrics_;
  std::vector<std::thread> workers_;
};

#endif
