#ifndef DISPATCH_PERSISTENCE_H
#define DISPATCH_PERSISTENCE_H
#include "DispatchCenter.h"
#include <string>
class Persistence {
public:
    static void save(const DispatchCenter& center, const std::string& path);
    static void load(DispatchCenter& center, const std::string& path);
    static bool exists(const std::string& path);
};
#endif
