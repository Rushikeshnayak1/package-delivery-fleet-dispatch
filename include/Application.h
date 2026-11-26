#ifndef DISPATCH_APPLICATION_H
#define DISPATCH_APPLICATION_H
#include "Persistence.h"
#include "Performance.h"
class Application {
public:
    explicit Application(const std::string& directory);
    int run();
private:
    DispatchCenter center;
    std::string directory, snapshot, lastPersistence;
    bool dirty, startupBlocked;
    std::string input(const std::string& prompt) const;
    int number(const std::string& prompt, int low, int high) const;
    double positive(const std::string& prompt) const;
    void shipmentsMenu();
    void resourcesMenu();
    void operationsMenu();
    void reportsMenu() const;
    void persistenceMenu();
    void timed(const std::string& operation, const std::function<void()>& action);
    void save();
};
#endif
