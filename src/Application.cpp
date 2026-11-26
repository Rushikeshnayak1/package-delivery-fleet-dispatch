#include "Application.h"
#include <cmath>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
Application::Application(const std::string& dir)
 : directory(dir), snapshot(dir + "/dispatch.txt"), lastPersistence("No save/load yet"), dirty(false), startupBlocked(false) {}
std::string Application::input(const std::string& prompt) const {
    std::cout << prompt; std::string line;
    if (!std::getline(std::cin, line)) throw std::runtime_error("INPUT_CLOSED");
    return line;
}
int Application::number(const std::string& prompt, int low, int high) const {
    while (true) {
        const auto line = input(prompt); std::istringstream row(line); int value = 0;
        if (row >> value) { row >> std::ws; if (row.eof() && value >= low && value <= high) return value; }
        std::cout << "Enter a whole number from " << low << " to " << high << ".\n";
    }
}
double Application::positive(const std::string& prompt) const {
    while (true) {
        const auto line = input(prompt); std::istringstream row(line); double value = 0;
        if (row >> value) { row >> std::ws; if (row.eof() && std::isfinite(value) && value > 0 && value <= 100000) return value; }
        std::cout << "Enter a positive number at most 100000.\n";
    }
}
void Application::timed(const std::string& operation, const std::function<void()>& action) {
    double us = Performance::measure(action);
    std::cout << "[Timing] " << operation << ": " << us << " us\n";
    // Logging failure must not make a successful domain operation appear to fail.
    try { Performance::log(directory + "/interactive_performance.csv", center.shipmentCount(), operation, us, "Interactive operation; may include terminal I/O"); }
    catch (const std::exception& e) { std::cout << "Log warning: " << e.what() << '\n'; }
}
void Application::save() {
    timed("save", [&] { Persistence::save(center, snapshot); }); dirty = false;
    lastPersistence = "Saved " + timestampNow(); std::cout << "Save successful.\n";
}
void Application::shipmentsMenu() {
    while (true) {
        std::cout << "\nSHIPMENTS\n1 Add\n2 Find by tracking number\n3 Find by status\n4 View all\n5 Update recipient/address\n6 Cancel\n7 Delete record\n0 Back\n";
        int choice = number("Choice: ", 0, 7); if (!choice) return;
        if (choice == 1) {
            std::string type = input("Type (Standard/Express/Fragile): ");
            std::string id = input("Tracking number: "), name = input("Synthetic recipient: "), address = input("Synthetic address: ");
            double weight = positive("Weight kg: "); std::string route = input("Route ID: ");
            timed("insert", [&] { center.addShipment(type, id, name, address, weight, route); }); dirty = true;
        } else if (choice == 2) {
            std::string id = input("Tracking number: "); timed("search", [&] { std::cout << center.findShipment(id) << '\n'; });
        } else if (choice == 3) {
            center.viewShipments(std::cout, input("Status (Pending/Dispatched/Delivered/Failed/Cancelled): "));
        } else if (choice == 4) center.viewShipments(std::cout);
        else if (choice == 5) {
            std::string id = input("Tracking number: "), name = input("New recipient: "), address = input("New address: ");
            center.updateShipment(id, name, address); dirty = true;
        } else if (choice == 6) { center.cancelShipment(input("Tracking number: ")); dirty = true; }
        else { auto id = input("Tracking number: "); timed("delete", [&] { center.deleteShipment(id); }); dirty = true; }
    }
}
void Application::resourcesMenu() {
    while (true) {
        std::cout << "\nRESOURCES\n1 View all resources\n2 Add driver\n3 Rename driver\n4 Delete driver\n5 Add vehicle\n6 Delete vehicle\n7 Add route\n8 Delete route\n0 Back\n";
        int choice = number("Choice: ", 0, 8); if (!choice) return;
        if (choice == 1) { center.viewResources(std::cout); continue; }
        if (choice == 2) { auto id = input("Driver ID: "); auto name = input("Synthetic name: "); center.addDriver(id, name); }
        if (choice == 3) { auto id = input("Driver ID: "); auto name = input("New name: "); center.renameDriver(id, name); }
        if (choice == 4) center.deleteDriver(input("Driver ID: "));
        if (choice == 5) { auto type = input("Type (Van/Truck): "); auto id = input("Vehicle ID: "); double capacity = positive("Capacity kg: "); center.addVehicle(type, id, capacity); }
        if (choice == 6) center.deleteVehicle(input("Vehicle ID: "));
        if (choice == 7) { auto id = input("Route ID: "); auto destination = input("Synthetic destination: "); center.addRoute(id, destination); }
        if (choice == 8) center.deleteRoute(input("Route ID: "));
        dirty = true;
    }
}
void Application::operationsMenu() {
    while (true) {
        std::cout << "\nDISPATCH AND DELIVERY\n1 Dispatch next\n2 Mark delivered\n3 Mark failed\n4 Retry failed delivery\n5 View resources/assignments\n0 Back\n";
        int choice = number("Choice: ", 0, 5); if (!choice) return;
        if (choice == 1) timed("dispatch", [&] { std::cout << center.dispatchNext() << '\n'; });
        if (choice == 2 || choice == 3) { auto id = input("Tracking number: "); auto note = input("Delivery note: "); center.finishDelivery(id, choice == 2, note); }
        if (choice == 4) center.retryDelivery(input("Tracking number: "));
        if (choice == 5) center.viewResources(std::cout); else dirty = true;
    }
}
void Application::reportsMenu() const {
    while (true) {
        std::cout << "\nREPORTS\n1 Status summary\n2 Ranked shipments\n3 Driver workload\n4 Delivery history\n0 Back\n";
        int choice = number("Choice: ", 0, 4); if (!choice) return;
        if (choice == 1) center.statusReport(std::cout);
        if (choice == 2) center.rankedReport(std::cout);
        if (choice == 3) center.driverReport(std::cout);
        if (choice == 4) center.historyReport(std::cout, input("Tracking number (blank = all, includes deleted history): "));
    }
}
void Application::persistenceMenu() {
    while (true) {
        std::cout << "\nPERSISTENCE\n1 Save\n2 Load/reload\n3 Export backup\n4 Status\n0 Back\n";
        int choice = number("Choice: ", 0, 4); if (!choice) return;
        if (choice == 1) save();
        if (choice == 2) {
            if (dirty && input("Reload discards unsaved edits. Type RELOAD: ") != "RELOAD") continue;
            timed("load", [&] { Persistence::load(center, snapshot); }); dirty = false;
            lastPersistence = "Loaded " + timestampNow(); std::cout << "Reload successful.\n";
        }
        if (choice == 3) { auto path = input("Export path (example data/export.txt): "); Persistence::save(center, path); std::cout << "Export successful: " << path << '\n'; }
        if (choice == 4) std::cout << "File: " << snapshot << "\n" << lastPersistence << "\nUnsaved edits: " << (dirty ? "yes" : "no") << '\n';
    }
}
int Application::run() {
    std::cout << "PACKAGE DELIVERY & FLEET DISPATCH SYSTEM\nRushikesh Nayak | CSC-6021 | Synthetic data only\n";
    try {
        if (Persistence::exists(snapshot)) {
            timed("startup_load", [&] { Persistence::load(center, snapshot); });
            lastPersistence = "Loaded " + timestampNow(); std::cout << "Startup load successful.\n";
        } else if (Persistence::exists(snapshot + ".bak")) {
            timed("backup_load", [&] { Persistence::load(center, snapshot + ".bak"); });
            dirty = true; std::cout << "Primary snapshot missing. Recovered backup; save to restore primary.\n";
        } else std::cout << "No snapshot found. Starting empty. Use Demo Data or add a route first.\n";
    } catch (const std::exception& e) {
        startupBlocked = true;
        std::cout << "Startup load failed: " << e.what() << "\nExisting files preserved. Repair the file or choose another data directory.\n";
    }
    if (startupBlocked) return 1;
    bool exiting = false;
    while (!exiting) {
        try {
            std::cout << "\nMAIN MENU\n1 Shipments\n2 Drivers, Vehicles and Routes\n3 Dispatch and Delivery\n4 Reports\n5 Persistence\n6 Performance benchmark (isolated data)\n7 Generate demo data (empty center only)\n0 Save and Exit\n";
            int choice = number("Choice: ", 0, 7);
            if (!choice) { save(); exiting = true; }
            if (choice == 1) shipmentsMenu();
            if (choice == 2) resourcesMenu();
            if (choice == 3) operationsMenu();
            if (choice == 4) reportsMenu();
            if (choice == 5) persistenceMenu();
            if (choice == 6) Performance::benchmark(directory + "/benchmarks", std::cout);
            if (choice == 7) { int n = number("Synthetic shipments (1-20000): ", 1, 20000); center.seed(static_cast<std::size_t>(n)); dirty = true; std::cout << "Seed complete.\n"; }
        } catch (const std::exception& e) {
            if (std::string(e.what()) == "INPUT_CLOSED") {
                std::cout << "\nInput closed. Saving before exit.\n";
                try { save(); return 0; } catch (const std::exception& error) { std::cerr << "Save failed: " << error.what() << '\n'; return 1; }
            }
            std::cout << "Error: " << e.what() << "\nReturning to main menu.\n";
        }
    }
    return 0;
}
