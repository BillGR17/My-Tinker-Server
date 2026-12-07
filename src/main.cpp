#include <crow.h>
#include "stats.hpp"
#include "stats_manager.hpp"

int main() {
  crow::SimpleApp app;
  CROW_ROUTE(app, "/")
  ([] {
    std::string html = R"html(
  <!DOCTYPE html>
  <html>
    <head>
      <title>Tinker</title>
     <style>
        body {
          padding: 50px;
          font: 14px "Lucida Grande", Helvetica, Arial, sans-serif;
          background: #333;
          color: #fff;
        }
        body table{
          width: 100%
        }
        body table td,
        body table th {
          border: 1px dashed #ddd;
          padding: 8px;
          white-space: nowrap;
          text-align: center
        }
      </style>
    </head>
    <body>
      <div id="stats"></div>
      <script>
        let status = document.getElementById("stats");
        const capitalize = (s) => {
          return (typeof s !== "string") ? "" : s.charAt(0).toUpperCase() + s.slice(1);
        };
        //this function will place all the data
        const place_data = (d) => {
          status.innerHTML = "";
          let table = document.createElement("table"),
          r = table.insertRow(0);
          //print names
          for (let i in d) {
            r.insertCell().innerHTML = capitalize(i.replace(/_/g, " "));
          }
          //print values
          let r2 = table.insertRow(1);
          for (let i in d) {
            r2.insertCell().innerHTML = (d[i] !== null) ? d[i].toString().replace(/\n/g, "<br>") : null;
          }
          status.appendChild(table);
        };
        //collects all the data, shows it, then schedules the next poll
        //(waiting for the reply first means requests can never pile up on a slow server)
        const request_data = async () => {
          try {
            const r = await fetch("/json");
            if (r.ok) place_data(await r.json());
          } catch (e) {
            // server unreachable, just try again on the next tick
          }
          setTimeout(request_data, 1000);
        };
        request_data();
      </script>
    </body>
  </html>
    )html";
    return html;
  });

  StatsManager manager;

  manager.register_metric("temperature", std::chrono::seconds(1), []() { return std::to_string(stats::getTemperature()); });

  manager.register_metric("memory", std::chrono::seconds(1), []() { return stats::getMemoryInfo(); });

  manager.register_metric("network", std::chrono::seconds(5), []() { return stats::getNetworkStats(); });

  manager.register_metric("uptime", std::chrono::seconds(60), []() { return std::to_string(stats::getUptimeHours()); });

  manager.register_metric("updates", std::chrono::seconds(60 * 60 * 12), []() { return stats::getUpdates(); });

  CROW_ROUTE(app, "/json")
  ([&manager] { return manager.get_all(); });

  app.run();
}
