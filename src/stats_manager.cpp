#include "stats_manager.hpp"

void StatsManager::register_metric(const std::string &name, std::chrono::seconds interval, Collector collect) {
  std::lock_guard<std::mutex> lock(mutex_);
  metrics_[name] = {std::move(collect), "", std::chrono::steady_clock::time_point{}, interval};
}

crow::json::wvalue StatsManager::get_all() {
  crow::json::wvalue result;
  std::lock_guard<std::mutex> lock(mutex_);

  for (auto &[name, slot] : metrics_) {
    auto now = std::chrono::steady_clock::now();
    bool stale = slot.cached_value.empty() || std::chrono::duration_cast<std::chrono::seconds>(now - slot.last_updated) >= slot.interval;

    if (stale) {
      slot.cached_value = slot.collect();
      slot.last_updated = now;
    }

    result[name] = slot.cached_value;
  }

  return result;
}
