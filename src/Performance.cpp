#include "Performance.h"
#include "Persistence.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
double Performance::measure(const std::function<void()>& operation) {
    const auto start = std::chrono::steady_clock::now(); operation();
    return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();
}
void Performance::log(const std::string& path, std::size_t size, const std::string& operation,
 double microseconds, const std::string& interpretation) {
    const std::filesystem::path p(path);
    if (!p.parent_path().empty()) std::filesystem::create_directories(p.parent_path());
    bool header = !std::filesystem::exists(p) || std::filesystem::file_size(p) == 0;
    std::ofstream out(path, std::ios::app);
    if (!out) throw std::runtime_error("Cannot write performance log.");
    if (header) out << "timestamp_utc,dataset_size,operation,microseconds,interpretation\n";
    out << timestampNow() << ',' << size << ',' << operation << ',' << std::fixed << std::setprecision(3)
        << microseconds << ',' << std::quoted(interpretation) << '\n';
    if (!out) throw std::runtime_error("Performance log write failed.");
}
void Performance::benchmark(const std::string& directory, std::ostream& out) {
    std::filesystem::create_directories(directory);
    const std::string path = directory + "/benchmark_snapshot.txt";
    const std::string logPath = directory + "/performance.csv";
    out << "BENCHMARK: 3 sizes x 5 repetitions. All values are batch microseconds.\n"
        << "Optimized-build results depend on the host and cache. Find batch = n successful lookups.\n";
    for (std::size_t n : {100U, 1000U, 10000U}) {
        for (unsigned repeat = 1; repeat <= 5; ++repeat) {
            DispatchCenter center;
            auto record = [&](const std::string& operation, const std::function<void()>& f, const std::string& note) {
                const double us = measure(f);
                out << "n=" << n << " repetition=" << repeat << ' ' << operation << " = " << std::fixed << std::setprecision(3) << us << " us\n";
                log(logPath, n, operation, us, note + "; repetition " + std::to_string(repeat));
            };
            record("seed_insert_batch", [&] { center.seed(n); }, "n creates with heap inserts and amortized hash growth; expected O(n log n)");
            std::size_t found = 0;
            record("find_batch", [&] { for (std::size_t i = 1; i <= n; ++i) {
                if (center.findShipment("PKG" + std::to_string(i)).getId().size()) ++found;
            }}, "n hash lookups; expected O(n) total and O(1) per lookup");
            if (found != n) throw std::runtime_error("Benchmark lookup count incorrect.");
            record("dispatch_one", [&] { center.dispatchNext(); }, "O(log n + v*a) with v vehicles and a active assignments");
            record("save_snapshot", [&] { Persistence::save(center, path); }, "Includes invariant validation O(n log n) and filesystem work");
            DispatchCenter restored;
            record("load_snapshot", [&] { Persistence::load(restored, path); }, "Includes parsing and validation; O(n log n) for this implementation");
            record("delete_one", [&] { restored.deleteShipment("PKG1"); }, "Pending-heap filtering and heapify O(n)");
            restored.validate();
        }
    }
    out << "Saved " << logPath << "\nThese local samples illustrate behavior and do not establish Big-O by themselves.\n";
}
