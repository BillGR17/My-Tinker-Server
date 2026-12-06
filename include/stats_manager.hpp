#ifndef STATS_MANAGER_HPP
#define STATS_MANAGER_HPP

#include <string>
#include <chrono>
#include <mutex>
#include <unordered_map>
#include <functional>
#include <crow/json.h>

class StatsManager {
public:
  using Collector = std::function<std::string()>;

  void register_metric(const std::string &name, std::chrono::seconds interval, Collector collect);

  crow::json::wvalue get_all();

private:
  struct MetricSlot {
    Collector collect;
    std::string cached_value;
    std::chrono::steady_clock::time_point last_updated;
    std::chrono::seconds interval;
  };

  std::unordered_map<std::string, MetricSlot> metrics_;
  std::mutex mutex_;
};

#endif
