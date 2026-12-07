#include "stats.hpp"
#include "tools.hpp"

namespace stats {

static std::string getActiveDevice(std::string route_content) {
  std::istringstream iss(route_content);
  std::string line;
  std::getline(iss, line); // Skip header

  while (std::getline(iss, line)) {
    std::istringstream fields(line);
    std::string iface, dest, gateway, flags;
    fields >> iface >> dest >> gateway >> flags;
    if (dest == "00000000") {
      return iface;
    }
  }
  return "";
}

double getTemperature() {
  FileReader f_temp("/sys/class/thermal/thermal_zone0/temp");
  double temp = std::stoi(f_temp.getContent()) / 1000.0;
  return temp;
}

std::string getNetworkStats() {
  FileReader f_net_route("/proc/net/route");
  std::string active = getActiveDevice(f_net_route.getContent());

  FileReader f_rx("/sys/class/net/" + active + "/statistics/rx_bytes");
  FileReader f_tx("/sys/class/net/" + active + "/statistics/tx_bytes");

  double rx = std::stoll(f_rx.getContent()) / 1024.0 / 1024.0 / 1024.0;
  double tx = std::stoll(f_tx.getContent()) / 1024.0 / 1024.0 / 1024.0;

  std::ostringstream oss;
  oss << std::fixed << std::setprecision(2) << "D: " << rx << "gb U: " << tx << "gb";
  std::string output = oss.str();
  return output;
}

long getUptimeHours() {
  struct sysinfo info;
  sysinfo(&info);
  long uptime_hours = info.uptime / 3600;
  return uptime_hours;
}

std::string getMemoryInfo() {
  struct sysinfo info;
  sysinfo(&info);
  double ram_total = (double)info.totalram * info.mem_unit / 1024.0 / 1024.0 / 1024.0;
  double ram_free = (double)info.freeram * info.mem_unit / 1024.0 / 1024.0 / 1024.0;
  std::ostringstream oss;
  oss << std::fixed << std::setprecision(2) << "Ram: " << ram_free << "gb / " << ram_total << "gb";
  std::string output = oss.str();
  return output;
}

std::string getUpdates() {
  std::ostringstream oss;
  std::unique_ptr<FILE, decltype(&pclose)> pipe(
      popen("apt update >/dev/null 2>&1 || exit 100; apt list --upgradable 2>/dev/null | grep -v Listing", "r"), pclose);
  if (!pipe)
    throw std::runtime_error("popen failed");

  char buf[512];
  bool first = true;
  while (fgets(buf, sizeof(buf), pipe.get())) {
    std::string line(buf);
    if (!line.empty() && line.back() == '\n')
      line.pop_back();
    if (!first)
      oss << "<br>";
    oss << line;
    first = false;
  }

  int status = pclose(pipe.release());
  if (!WIFEXITED(status) || WEXITSTATUS(status) == 100)
    throw std::runtime_error("apt update failed (not root? no network?)");

  return first ? "No updates" : oss.str();
}

} // namespace stats
