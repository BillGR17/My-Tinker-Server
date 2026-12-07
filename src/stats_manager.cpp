#include "stats_manager.hpp"

namespace {
// After a failed collection, try again after this long (or the metric's own interval if that is shorter).
constexpr std::chrono::seconds kRetryDelay{60};
} // namespace

StatsManager::~StatsManager() { stop(); }

void StatsManager::register_metric(const std::string &name, std::chrono::seconds interval, Collector collect) {
  auto slot = std::make_unique<MetricSlot>();
  slot->name = name;
  slot->collect = std::move(collect);
  slot->interval = interval;
  MetricSlot *raw = slot.get(); // the slot's address stays valid until the manager is destroyed

  std::lock_guard<std::mutex> lock(mutex_);
  metrics_.push_back(std::move(slot));
  workers_.emplace_back([this, raw] { worker_loop(*raw); });
}

crow::response StatsManager::get_all() {
  // Crow's JSON objects are unordered (the keys come out in an arbitrary order), so write the object by hand to
  // keep registration order. wvalue(...).dump() takes care of the quoting and escaping.
  std::string json = "{";
  bool first = true;
  {
    std::lock_guard<std::mutex> lock(mutex_); // only held while building a few short strings
    for (const auto &slot : metrics_) {
      if (!first)
        json += ',';
      json += crow::json::wvalue(slot->name).dump();
      json += ':';
      json += crow::json::wvalue(slot->value).dump();
      first = false;
    }
  }
  json += '}';

  crow::response res(200, std::move(json));
  res.set_header("Content-Type", "application/json");
  return res;
}

void StatsManager::stop() {
  std::vector<std::thread> workers;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_ = true;
    workers.swap(workers_);
  }
  wake_.notify_all();
  for (auto &t : workers)
    t.join();
}

void StatsManager::worker_loop(MetricSlot &slot) {
  std::unique_lock<std::mutex> lock(mutex_);
  bool was_failing = false;

  while (!stopping_) {
    lock.unlock();
    std::string value, error;
    bool ok = false;
    try {
      value = slot.collect();
      ok = true;
    } catch (const std::exception &e) {
      error = e.what();
    } catch (...) {
      error = "unknown error";
    }

    was_failing = !ok;

    lock.lock();
    if (ok)
      slot.value = std::move(value);
    else
      slot.value = "unavailable";

    // sleep until the next refresh, but wake up immediately if we are shutting down
    const auto delay = ok ? slot.interval : std::min(slot.interval, kRetryDelay);
    wake_.wait_for(lock, delay, [this] { return stopping_; });
  }
}
