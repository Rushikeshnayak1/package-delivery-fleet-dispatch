#include "Persistence.h"
#include <filesystem>
#include <fstream>
#include <stdexcept>
namespace fs = std::filesystem;
bool Persistence::exists(const std::string& path) { return fs::exists(path); }
void Persistence::save(const DispatchCenter& center, const std::string& path) {
    const fs::path target(path), temporary(path + ".tmp"), backup(path + ".bak");
    for (const auto& candidate : {target, temporary, backup}) {
        if (fs::exists(candidate) && !fs::is_regular_file(candidate))
            throw std::runtime_error("Save path is not a regular file: " + candidate.string());
    }
    if (!target.parent_path().empty()) fs::create_directories(target.parent_path());
    // A previous interrupted replacement may leave only the backup. Recover first.
    if (!fs::exists(target) && fs::exists(backup)) fs::rename(backup, target);
    {
        std::ofstream out(temporary, std::ios::trunc);
        if (!out) throw std::runtime_error("Cannot open temporary save file: " + temporary.string());
        center.writeSnapshot(out); out.flush();
        if (!out) throw std::runtime_error("Save flush failed; previous snapshot retained.");
        out.close(); if (!out) throw std::runtime_error("Save close failed.");
    }
    // Cross-platform replacement: retain the previous snapshot as a recoverable backup.
    bool movedOld = false;
    try {
        if (fs::exists(target)) {
            if (fs::exists(backup)) fs::remove(backup);
            fs::rename(target, backup); movedOld = true;
        }
        fs::rename(temporary, target);
    } catch (...) {
        if (movedOld && !fs::exists(target)) {
            std::error_code ignored; fs::rename(backup, target, ignored);
        }
        throw;
    }
}
void Persistence::load(DispatchCenter& center, const std::string& path) {
    std::ifstream in(path);
    if (!in) throw std::runtime_error("Cannot open snapshot: " + path);
    // Parse and validate a separate center. Failed reload leaves live data unchanged.
    DispatchCenter staged = DispatchCenter::readSnapshot(in);
    center.swap(staged);
}
