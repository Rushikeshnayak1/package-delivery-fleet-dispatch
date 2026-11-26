#ifndef DISPATCH_PERFORMANCE_H
#define DISPATCH_PERFORMANCE_H
#include <chrono>
#include <functional>
#include <iosfwd>
#include <string>
class Performance {
public:
    static double measure(const std::function<void()>& operation);
    static void log(const std::string& path, std::size_t size, const std::string& operation,
                    double microseconds, const std::string& interpretation);
    static void benchmark(const std::string& directory, std::ostream& out);
};
#endif
