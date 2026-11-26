#include "Persistence.h"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <vector>
namespace fs = std::filesystem;
namespace {
int passed = 0;
void check(bool condition, const std::string& name) {
    if (!condition) throw std::runtime_error("FAIL: " + name);
    ++passed; std::cout << "PASS: " << name << '\n';
}
void rejects(const std::function<void()>& function, const std::string& name) {
    bool caught = false;
    try { function(); } catch (const std::exception&) { caught = true; }
    check(caught, name);
}
DispatchCenter base() {
    DispatchCenter c; c.addRoute("R", "Synthetic District");
    c.addDriver("D1", "Demo One"); c.addDriver("D2", "Demo Two");
    c.addVehicle("Van", "V1", 10); c.addVehicle("Truck", "V2", 100);
    return c;
}
void add(DispatchCenter& c, const std::string& type, const std::string& id, double kg = 2) {
    c.addShipment(type, id, "Demo Recipient", "Synthetic Street", kg, "R");
}
std::string snapshot(const DispatchCenter& c) { std::ostringstream out; c.writeSnapshot(out); return out.str(); }
void malformed(const std::string& data, const std::string& name) {
    rejects([&] { std::istringstream in(data); DispatchCenter::readSnapshot(in); }, name);
}
}
int main() {
    try {
        fs::create_directories("tests_tmp");
        LinkedList<int> list; rejects([&] { list.popFront(); }, "empty list removal");
        list.pushBack(1); list.pushBack(2); list.pushBack(3);
        LinkedList<int> copied(list); copied.popFront(); check(list.front() == 1 && copied.front() == 2, "list deep copy");
        LinkedList<int> assigned; assigned = list; assigned = assigned; assigned.popFront();
        check(list.front() == 1 && assigned.size() == 2, "list assignment and self assignment");
        check(list.removeIf([](int v) { return v == 2; }) && list.size() == 2, "remove middle node");
        check(list.removeIf([](int v) { return v == 3; }) && list.removeIf([](int v) { return v == 1; }) && list.empty(), "remove tail and head");
        list.pushBack(9); check(list.popFront() == 9 && list.empty(), "reuse after last removal");
        Queue<std::string> fifo; fifo.enqueue("a"); fifo.enqueue("b");
        check(fifo.dequeue() == "a" && fifo.dequeue() == "b", "driver FIFO order");
        rejects([&] { fifo.front(); }, "empty queue front");
        HashTable<int> table;
        for (int i = 0; i < 10000; ++i) table.insert("k" + std::to_string(i), i);
        bool all = true; for (int i = 0; i < 10000; ++i) all = all && *table.find("k" + std::to_string(i)) == i;
        check(all && table.size() == 10000, "hash growth preserves 10000 records");
        rejects([&] { table.insert("k1", 3); }, "duplicate hash key");
        check(table.erase("k1") && !table.erase("k1") && !table.find("missing"), "hash delete and missing search");
        HashTable<int> tableCopy(table); tableCopy.erase("k2"); check(table.find("k2") && !tableCopy.find("k2"), "hash independent copy");
        PriorityQueue<int, std::greater<int>> heap;
        std::mt19937 generator(42); std::vector<int> numbers;
        for (int i = 0; i < 500; ++i) { int n = static_cast<int>(generator() % 10000); numbers.push_back(n); heap.push(n); }
        std::sort(numbers.begin(), numbers.end(), std::greater<int>());
        bool ordered = true; for (int n : numbers) ordered = ordered && heap.pop() == n;
        check(ordered, "heap matches independently sorted random values");
        rejects([&] { heap.pop(); }, "empty heap removal");
        for (int i = 0; i < 100; ++i) heap.push(i);
        heap.removeIf([](int x) { return x % 2 == 0; });
        bool odds = heap.size() == 50; for (int i = 99; i >= 1; i -= 2) odds = odds && heap.pop() == i;
        check(odds, "heap remove/filter restores order");
        DispatchCenter c = base();
        rejects([&] { c.dispatchNext(); }, "dispatch empty center");
        rejects([&] { c.findShipment("unknown"); }, "tracking number not found");
        rejects([&] { c.addShipment("Standard", "bad", "Demo", "Address", 1, "unknown"); }, "unknown route rejected");
        rejects([&] { add(c, "Standard", "zero", 0); }, "zero weight rejected");
        rejects([&] { add(c, "Standard", "nan", std::numeric_limits<double>::quiet_NaN()); }, "nonfinite weight rejected");
        rejects([&] { add(c, "Other", "wrong"); }, "invalid shipment type");
        add(c, "Standard", "S"); add(c, "Express", "E1"); add(c, "Fragile", "F"); add(c, "Express", "E2", 50);
        rejects([&] { add(c, "Standard", "S"); }, "duplicate tracking number");
        check(c.findShipment("E1").priority() == 3 && c.findShipment("F").handling().find("padded") != std::string::npos, "virtual shipment behavior");
        check(c.findShipment("S") < c.findShipment("E1") && c.findShipment("S") == c.findShipment("S"), "comparison operators");
        std::ostringstream output; output << c.findShipment("F"); check(output.str().find("Fragile") != std::string::npos, "output operator");
        check(c.dispatchNext().find("E1 -> driver D1") == 0, "Express first and FIFO driver");
        check(c.dispatchNext().find("E2 -> driver D2") == 0, "same-priority registration order and truck fit");
        c.validate(); rejects([&] { c.dispatchNext(); }, "no available driver"); c.validate();
        rejects([&] { c.deleteShipment("E1"); }, "cannot delete active shipment");
        rejects([&] { c.deleteDriver("D1"); }, "cannot delete busy driver");
        rejects([&] { c.deleteVehicle("V1"); }, "cannot delete busy vehicle");
        rejects([&] { c.cancelShipment("E1"); }, "cannot cancel active shipment");
        rejects([&] { c.updateShipment("E1", "new", "new"); }, "cannot edit active shipment");
        c.finishDelivery("E1", false, "Recipient unavailable");
        check(c.findShipment("E1").getStatus() == Status::Failed && c.availableDriverCount() == 1, "failed delivery releases driver");
        c.retryDelivery("E1"); check(c.pendingCount() == 3, "retry restores pending heap");
        check(c.dispatchNext().find("E1 -> driver D1") == 0 && c.findShipment("E1").getAttempts() == 2, "retry dispatch increments attempts");
        c.finishDelivery("E1", true, "Handed to demo recipient");
        rejects([&] { c.retryDelivery("E1"); }, "delivered shipment cannot retry");
        rejects([&] { c.finishDelivery("E1", true, "again"); }, "cannot finish twice");
        c.cancelShipment("F"); check(c.findShipment("F").getStatus() == Status::Cancelled, "cancel pending shipment");
        c.deleteShipment("F"); rejects([&] { add(c, "Fragile", "F"); }, "deleted tracking number cannot be reused");
        std::ostringstream history; c.historyReport(history, "F"); check(history.str().find("Deleted") != std::string::npos, "deleted audit history retained");
        c.updateShipment("S", "Updated Demo", "New Synthetic Address"); check(c.findShipment("S").getRecipient() == "Updated Demo", "getter setter update");
        const std::string beforeInvalid = snapshot(c);
        rejects([&] { c.updateShipment("S", "Should not apply", ""); }, "invalid address rejected");
        check(c.findShipment("S").getRecipient() == "Updated Demo", "validation prevents partial update");
        DispatchCenter independent(c); independent.updateShipment("S", "Independent", "Elsewhere");
        check(c.findShipment("S").getRecipient() == "Updated Demo", "DispatchCenter copy clones shipments");
        DispatchCenter assignment; assignment = c; assignment = assignment;
        assignment.renameDriver("D1", "Changed only in copy");
        check(snapshot(c) == beforeInvalid, "DispatchCenter assignment independent and self safe");
        Persistence::save(c, "tests_tmp/snapshot.txt"); DispatchCenter loaded;
        Persistence::load(loaded, "tests_tmp/snapshot.txt");
        check(snapshot(c) == snapshot(loaded), "exact save load round trip with active delivery");
        loaded.finishDelivery("E2", true, "Restored active assignment completed"); loaded.validate();
        check(loaded.availableDriverCount() == 2, "restored assignment and resources work");
        Persistence::save(c, "tests_tmp/snapshot.txt"); check(fs::exists("tests_tmp/snapshot.txt.bak"), "second save retains backup");
        std::ofstream("tests_tmp/corrupt.txt") << "DISPATCH 1\nNEXT 4\n";
        const auto stable = snapshot(loaded);
        rejects([&] { Persistence::load(loaded, "tests_tmp/corrupt.txt"); }, "truncated load rejected");
        check(stable == snapshot(loaded), "failed reload preserves live data");
        rejects([&] { Persistence::load(loaded, "tests_tmp/missing.txt"); }, "missing file rejected");
        rejects([&] { Persistence::save(c, "tests_tmp"); }, "directory cannot replace snapshot");
        malformed("DISPATCH 9\n", "unsupported version rejected");
        malformed("DISPATCH 1\nNEXT 1\nEND 0 extra\n", "extra fields rejected");
        malformed("DISPATCH 1\nNEXT 1\nEND 0\nX\n", "records after footer rejected");
        malformed("DISPATCH 1\nNEXT 1\nD \"D\" \"Demo\"\nQ \"D\"\nQ \"D\"\nEND 0\n", "duplicate available driver rejected");
        malformed("DISPATCH 1\nNEXT 1\nD \"D\" \"Demo\"\nEND 0\n", "missing available driver rejected");
        malformed("DISPATCH 1\nNEXT 2\nS \"Standard\" \"S\" \"Demo\" \"Address\" 2 \"missing\" 1 \"Pending\" 0\nEND 1\n", "orphan route rejected");
        malformed("DISPATCH 1\nNEXT 1\nBOGUS\nEND 0\n", "unknown record rejected");
        c.validate();
        DispatchCenter heavy = base(); add(heavy, "Express", "H", 101);
        rejects([&] { heavy.dispatchNext(); }, "capacity shortage rejected");
        check(heavy.pendingCount() == 1 && heavy.availableDriverCount() == 2, "capacity failure preserves queues"); heavy.validate();
        heavy.deleteShipment("H"); heavy.deleteRoute("R"); heavy.deleteDriver("D1"); heavy.deleteVehicle("V1"); heavy.validate();
        check(heavy.shipmentCount() == 0, "safe resource and record deletion");
        DispatchCenter seeded; seeded.seed(20); seeded.validate();
        rejects([&] { seeded.seed(20); }, "seed does not overwrite data");
        std::ostringstream reports; seeded.statusReport(reports); seeded.rankedReport(reports); seeded.driverReport(reports);
        check(reports.str().find("Pending: 20") != std::string::npos, "reports include correct summary");
        // Random workflow simulation catches stale heap and queue entries after many transitions.
        for (int step = 0; step < 600; ++step) {
            int id = 1 + static_cast<int>(generator() % 20); std::string key = "PKG" + std::to_string(id);
            try {
                auto status = seeded.findShipment(key).getStatus();
                if (status == Status::Failed) seeded.retryDelivery(key);
                else if (status == Status::Dispatched) seeded.finishDelivery(key, generator() % 2, "Random synthetic outcome");
                else seeded.dispatchNext();
            } catch (const std::exception&) { /* Expected resource/status rejection. */ }
            seeded.validate();
        }
        check(true, "600 randomized workflow steps preserve all invariants");
        fs::remove_all("tests_tmp");
        std::cout << "\nTOTAL " << passed << " checks passed.\n"; return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
