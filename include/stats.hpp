#ifndef STATS_H
#define STATS_H

#include <string>
#include <vector>
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <sys/sysinfo.h>
#include <vector>
#include <stdexcept>
#include <sys/wait.h>

namespace stats {
double getTemperature();
std::string getMemoryInfo();
long getUptimeHours();
std::string getNetworkStats();
std::string getUpdates();
} // namespace stats

#endif
