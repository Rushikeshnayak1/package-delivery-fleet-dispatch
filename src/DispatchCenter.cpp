#include "DispatchCenter.h"
#include <algorithm>
#include <iomanip>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>

DispatchCenter::DispatchCenter() : nextSequence(1) {}
DispatchCenter::DispatchCenter(const DispatchCenter& other)
 : usedTracking(other.usedTracking), drivers(other.drivers), routes(other.routes), assignments(other.assignments), events(other.events),
   availableDrivers(other.availableDrivers), pending(other.pending), nextSequence(other.nextSequence) {
    other.shipments.forEach([&](const std::string& key, const std::shared_ptr<Shipment>& s) {
        shipments.insert(key, s->clone());
    });
    for (const auto& v : other.vehicles) vehicles.push_back(v->clone());
}
DispatchCenter& DispatchCenter::operator=(const DispatchCenter& other) {
    if (this != &other) { DispatchCenter copy(other); swap(copy); }
    return *this;
}
void DispatchCenter::swap(DispatchCenter& other) noexcept {
    shipments.swap(other.shipments); usedTracking.swap(other.usedTracking); drivers.swap(other.drivers); vehicles.swap(other.vehicles);
    routes.swap(other.routes); assignments.swap(other.assignments); events.swap(other.events);
    availableDrivers.swap(other.availableDrivers); pending.swap(other.pending);
    std::swap(nextSequence, other.nextSequence);
}
Shipment& DispatchCenter::mutableShipment(const std::string& id) {
    auto* pointer = shipments.find(id);
    if (!pointer) throw std::runtime_error("Tracking number not found: " + id);
    return **pointer;
}
const Shipment& DispatchCenter::findShipment(const std::string& id) const {
    const auto* pointer = shipments.find(id);
    if (!pointer) throw std::runtime_error("Tracking number not found: " + id);
    return **pointer;
}
void DispatchCenter::event(const std::string& id, const std::string& action, const std::string& detail) {
    events.pushBack(DeliveryEvent(timestampNow(), id, action, detail));
}
void DispatchCenter::addShipment(const std::string& type, const std::string& id,
 const std::string& recipient, const std::string& address, double weight, const std::string& route) {
    if (std::none_of(routes.begin(), routes.end(), [&](const Route& r) { return r.getId() == route; }))
        throw std::invalid_argument("Add a valid route first.");
    if (shipments.find(id)) throw std::invalid_argument("Duplicate tracking number.");
    // Tracking IDs in the permanent audit history are never reused after deletion.
    if (usedTracking.find(id))
        throw std::invalid_argument("Tracking number was used previously. Choose a new one.");
    if (nextSequence == std::numeric_limits<std::uint64_t>::max()) throw std::overflow_error("Sequence exhausted.");
    auto s = makeShipment(type, id, recipient, address, weight, route, nextSequence++);
    shipments.insert(id, s); usedTracking.insert(id, true); pending.push(DispatchEntry(id, s->priority(), s->getSequence()));
    event(id, "Created", type + " shipment registered");
}
void DispatchCenter::updateShipment(const std::string& id, const std::string& recipient, const std::string& address) {
    Shipment& s = mutableShipment(id);
    if (s.getStatus() != Status::Pending && s.getStatus() != Status::Failed)
        throw std::runtime_error("Only Pending or Failed shipments can be edited.");
    validateText(recipient, "Recipient"); validateText(address, "Address");
    s.setRecipient(recipient); s.setAddress(address); event(id, "Updated", "Recipient/address updated");
}
void DispatchCenter::removePending(const std::string& id) {
    pending.removeIf([&](const DispatchEntry& e) { return e.getId() == id; });
}
void DispatchCenter::cancelShipment(const std::string& id) {
    Shipment& s = mutableShipment(id); s.cancel(); removePending(id);
    event(id, "Cancelled", "Shipment cancelled");
}
void DispatchCenter::deleteShipment(const std::string& id) {
    const Shipment& s = findShipment(id);
    if (s.getStatus() == Status::Dispatched) throw std::runtime_error("Finish active delivery before deletion.");
    removePending(id); shipments.erase(id); event(id, "Deleted", "Record removed; audit history retained");
}
bool DispatchCenter::driverBusy(const std::string& id) const {
    return std::any_of(assignments.begin(), assignments.end(), [&](const Assignment& a) { return a.getDriver() == id; });
}
bool DispatchCenter::vehicleBusy(const std::string& id) const {
    return std::any_of(assignments.begin(), assignments.end(), [&](const Assignment& a) { return a.getVehicle() == id; });
}
void DispatchCenter::addDriver(const std::string& id, const std::string& name) {
    if (std::any_of(drivers.begin(), drivers.end(), [&](const Driver& d) { return d.getId() == id; }))
        throw std::invalid_argument("Duplicate driver ID.");
    drivers.emplace_back(id, name); availableDrivers.enqueue(id);
}
void DispatchCenter::renameDriver(const std::string& id, const std::string& name) {
    for (auto& d : drivers) if (d.getId() == id) { d.setName(name); return; }
    throw std::runtime_error("Driver not found.");
}
void DispatchCenter::deleteDriver(const std::string& id) {
    if (driverBusy(id)) throw std::runtime_error("Driver has an active delivery.");
    auto it = std::find_if(drivers.begin(), drivers.end(), [&](const Driver& d) { return d.getId() == id; });
    if (it == drivers.end()) throw std::runtime_error("Driver not found.");
    availableDrivers.remove(id); drivers.erase(it);
}
void DispatchCenter::addVehicle(const std::string& type, const std::string& id, double capacity) {
    if (std::any_of(vehicles.begin(), vehicles.end(), [&](const auto& v) { return v->getId() == id; }))
        throw std::invalid_argument("Duplicate vehicle ID.");
    if (type == "Van") vehicles.push_back(std::make_shared<Van>(id, capacity));
    else if (type == "Truck") vehicles.push_back(std::make_shared<Truck>(id, capacity));
    else throw std::invalid_argument("Vehicle type must be Van or Truck.");
}
void DispatchCenter::deleteVehicle(const std::string& id) {
    if (vehicleBusy(id)) throw std::runtime_error("Vehicle has an active delivery.");
    auto it = std::find_if(vehicles.begin(), vehicles.end(), [&](const auto& v) { return v->getId() == id; });
    if (it == vehicles.end()) throw std::runtime_error("Vehicle not found.");
    vehicles.erase(it);
}
void DispatchCenter::addRoute(const std::string& id, const std::string& destination) {
    if (std::any_of(routes.begin(), routes.end(), [&](const Route& r) { return r.getId() == id; }))
        throw std::invalid_argument("Duplicate route ID.");
    routes.emplace_back(id, destination);
}
void DispatchCenter::deleteRoute(const std::string& id) {
    bool used = false;
    shipments.forEach([&](const std::string&, const auto& s) { if (s->getRoute() == id) used = true; });
    if (used) throw std::runtime_error("Route is referenced by a shipment.");
    auto it = std::find_if(routes.begin(), routes.end(), [&](const Route& r) { return r.getId() == id; });
    if (it == routes.end()) throw std::runtime_error("Route not found.");
    routes.erase(it);
}
std::string DispatchCenter::dispatchNext() {
    const DispatchEntry entry = pending.top();
    if (availableDrivers.empty()) throw std::runtime_error("No available driver.");
    Shipment& s = mutableShipment(entry.getId());
    auto selected = vehicles.end();
    // Choose the smallest free vehicle that fits. No bypass of the top priority parcel.
    for (auto it = vehicles.begin(); it != vehicles.end(); ++it) {
        if (!vehicleBusy((*it)->getId()) && (*it)->canCarry(s) &&
            (selected == vehicles.end() || (*it)->getCapacity() < (*selected)->getCapacity())) selected = it;
    }
    if (selected == vehicles.end()) throw std::runtime_error("No free vehicle fits top shipment; add capacity or cancel it.");
    const std::string driver = availableDrivers.front();
    const std::string detail = "Driver " + driver + ", vehicle " + (*selected)->getId();
    validateText(detail, "Dispatch event detail");
    if (s.getAttempts() >= 1000000) throw std::runtime_error("Attempt limit reached.");
    assignments.emplace_back(s.getId(), driver, (*selected)->getId());
    s.dispatch(); availableDrivers.dequeue(); pending.pop();
    event(s.getId(), "Dispatched", detail);
    return s.getId() + " -> driver " + driver + ", " + (*selected)->instructions() + "; " + s.handling();
}
void DispatchCenter::finishDelivery(const std::string& id, bool success, const std::string& note) {
    validateText(note, "Delivery note");
    Shipment& s = mutableShipment(id);
    auto it = std::find_if(assignments.begin(), assignments.end(), [&](const Assignment& a) { return a.getShipment() == id; });
    if (s.getStatus() != Status::Dispatched || it == assignments.end()) throw std::runtime_error("Shipment is not dispatched.");
    const std::string detail = "Driver " + it->getDriver() + ": " + note;
    validateText(detail, "Combined delivery note");
    const std::string driver = it->getDriver();
    availableDrivers.enqueue(driver); s.finish(success); assignments.erase(it);
    event(id, success ? "Delivered" : "Failed", detail);
}
void DispatchCenter::retryDelivery(const std::string& id) {
    Shipment& s = mutableShipment(id); s.retry();
    pending.push(DispatchEntry(id, s.priority(), s.getSequence())); event(id, "Retry", "Requeued after failed attempt");
}
void DispatchCenter::viewShipments(std::ostream& out, const std::string& status) const {
    if (!status.empty()) parseStatus(status);
    std::size_t matches = 0;
    shipments.forEach([&](const std::string&, const auto& s) {
        if (status.empty() || statusName(s->getStatus()) == status) { out << *s << '\n'; ++matches; }
    });
    if (!matches) out << "No matching shipments.\n";
}
void DispatchCenter::viewResources(std::ostream& out) const {
    out << "ROUTES\n";
    for (const auto& r : routes) out << r.getId() << " | " << r.getDestination() << '\n';
    out << "DRIVERS\n";
    for (const auto& d : drivers) out << d.getId() << " | " << d.getName() << " | " << (driverBusy(d.getId()) ? "Busy" : "Available") << '\n';
    out << "AVAILABLE DRIVER FIFO: "; availableDrivers.forEach([&](const std::string& id) { out << id << ' '; });
    out << "\nVEHICLES\n";
    for (const auto& v : vehicles) out << v->getId() << " | " << v->type() << " | " << v->getCapacity() << " kg | "
      << (vehicleBusy(v->getId()) ? "Busy" : "Available") << " | " << v->instructions() << '\n';
    out << "ACTIVE ASSIGNMENTS\n";
    for (const auto& a : assignments) out << a.getShipment() << " | driver " << a.getDriver() << " | vehicle " << a.getVehicle() << '\n';
}
void DispatchCenter::statusReport(std::ostream& out) const {
    std::map<std::string, std::size_t> totals;
    for (auto s : {Status::Pending, Status::Dispatched, Status::Delivered, Status::Failed, Status::Cancelled}) totals[statusName(s)] = 0;
    shipments.forEach([&](const std::string&, const auto& s) { ++totals[statusName(s->getStatus())]; });
    out << "STATUS SUMMARY\n"; for (const auto& row : totals) out << row.first << ": " << row.second << '\n';
}
void DispatchCenter::rankedReport(std::ostream& out) const {
    std::vector<std::shared_ptr<Shipment>> sorted;
    shipments.forEach([&](const std::string&, const auto& s) { sorted.push_back(s); });
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return *b < *a; });
    out << "RANKED SHIPMENTS (priority descending; registration sequence ascending)\n";
    for (const auto& s : sorted) out << *s << '\n';
    if (sorted.empty()) out << "No shipments.\n";
}
void DispatchCenter::driverReport(std::ostream& out) const {
    out << "DRIVER WORKLOAD (current assignments)\n";
    for (const auto& d : drivers) out << d.getId() << " | " << d.getName() << " | active deliveries " << (driverBusy(d.getId()) ? 1 : 0) << '\n';
    out << "Available: " << availableDrivers.size() << ", active: " << assignments.size() << '\n';
}
void DispatchCenter::historyReport(std::ostream& out, const std::string& id) const {
    std::size_t count = 0;
    events.forEach([&](const DeliveryEvent& e) { if (id.empty() || e.getShipment() == id) {
        out << e.getTimestamp() << " | " << e.getShipment() << " | " << e.getAction() << " | " << e.getDetail() << '\n'; ++count;
    }});
    if (!count) out << "No history.\n";
}
void DispatchCenter::seed(std::size_t count) {
    if (count == 0 || count > 20000) throw std::invalid_argument("Seed count must be 1-20000.");
    if (!shipments.empty() || !drivers.empty() || !vehicles.empty() || !routes.empty() || !events.empty())
        throw std::runtime_error("Seed requires an empty center. Existing records will not be replaced.");
    addRoute("R001", "Synthetic North District"); addRoute("R002", "Synthetic South District");
    addDriver("D001", "Demo Driver One"); addDriver("D002", "Demo Driver Two");
    addVehicle("Van", "V001", 100); addVehicle("Truck", "V002", 1000);
    const std::string types[] = {"Standard", "Express", "Fragile"};
    for (std::size_t i = 0; i < count; ++i)
        addShipment(types[i % 3], "PKG" + std::to_string(i + 1), "Demo Recipient " + std::to_string(i + 1),
                    "Synthetic Address " + std::to_string(i + 1), 1.0 + i % 50, i % 2 ? "R002" : "R001");
}
void DispatchCenter::validate() const {
    std::set<std::string> driverIds, vehicleIds, routeIds, busyDrivers, busyVehicles, assignedShipments, available;
    std::set<std::uint64_t> sequences;
    for (const auto& d : drivers) if (!driverIds.insert(d.getId()).second) throw std::runtime_error("Duplicate driver.");
    for (const auto& v : vehicles) if (!vehicleIds.insert(v->getId()).second) throw std::runtime_error("Duplicate vehicle.");
    for (const auto& r : routes) if (!routeIds.insert(r.getId()).second) throw std::runtime_error("Duplicate route.");
    for (const auto& a : assignments) {
        const auto& s = findShipment(a.getShipment());
        if (!driverIds.count(a.getDriver()) || !vehicleIds.count(a.getVehicle()) || s.getStatus() != Status::Dispatched ||
            !busyDrivers.insert(a.getDriver()).second || !busyVehicles.insert(a.getVehicle()).second ||
            !assignedShipments.insert(a.getShipment()).second) throw std::runtime_error("Inconsistent active assignment.");
        for (const auto& v : vehicles) if (v->getId() == a.getVehicle() && !v->canCarry(s)) throw std::runtime_error("Vehicle overloaded.");
    }
    availableDrivers.forEach([&](const std::string& id) {
        if (!driverIds.count(id) || busyDrivers.count(id) || !available.insert(id).second)
            throw std::runtime_error("Inconsistent available driver queue.");
    });
    if (available.size() + busyDrivers.size() != drivers.size()) throw std::runtime_error("Driver missing from workflow.");
    std::size_t pendingExpected = 0;
    shipments.forEach([&](const std::string& key, const auto& s) {
        if (key != s->getId() || !routeIds.count(s->getRoute()) || s->getSequence() == 0 ||
            s->getSequence() >= nextSequence || !sequences.insert(s->getSequence()).second)
            throw std::runtime_error("Invalid shipment identity, sequence, or route.");
        if ((s->getStatus() == Status::Dispatched) != static_cast<bool>(assignedShipments.count(key)))
            throw std::runtime_error("Dispatched record/assignment mismatch.");
        if ((s->getStatus() == Status::Dispatched || s->getStatus() == Status::Delivered || s->getStatus() == Status::Failed)
            && s->getAttempts() == 0) throw std::runtime_error("Delivery status without an attempt.");
        if (s->getStatus() == Status::Pending) ++pendingExpected;
    });
    auto heapCopy = pending; std::set<std::string> queued;
    while (!heapCopy.empty()) {
        auto e = heapCopy.pop(); const auto& s = findShipment(e.getId());
        if (s.getStatus() != Status::Pending || e.getPriority() != s.priority() || e.getSequence() != s.getSequence()
            || !queued.insert(e.getId()).second) throw std::runtime_error("Invalid pending heap.");
    }
    if (pendingExpected != queued.size()) throw std::runtime_error("Pending heap count mismatch.");
}
// One versioned snapshot stores all resources and workflow state together.
void DispatchCenter::writeSnapshot(std::ostream& out) const {
    validate(); out << std::setprecision(17) << "DISPATCH 1\nNEXT " << nextSequence << '\n';
    for (const auto& r : routes) out << "R " << std::quoted(r.getId()) << ' ' << std::quoted(r.getDestination()) << '\n';
    for (const auto& d : drivers) out << "D " << std::quoted(d.getId()) << ' ' << std::quoted(d.getName()) << '\n';
    for (const auto& v : vehicles) out << "V " << std::quoted(v->type()) << ' ' << std::quoted(v->getId()) << ' ' << v->getCapacity() << '\n';
    shipments.forEach([&](const std::string&, const auto& s) {
        out << "S " << std::quoted(s->type()) << ' ' << std::quoted(s->getId()) << ' ' << std::quoted(s->getRecipient()) << ' '
          << std::quoted(s->getAddress()) << ' ' << s->getWeight() << ' ' << std::quoted(s->getRoute()) << ' '
          << s->getSequence() << ' ' << std::quoted(statusName(s->getStatus())) << ' ' << s->getAttempts() << '\n';
    });
    for (const auto& a : assignments) out << "A " << std::quoted(a.getShipment()) << ' ' << std::quoted(a.getDriver()) << ' ' << std::quoted(a.getVehicle()) << '\n';
    availableDrivers.forEach([&](const std::string& id) { out << "Q " << std::quoted(id) << '\n'; });
    events.forEach([&](const DeliveryEvent& e) { out << "E " << std::quoted(e.getTimestamp()) << ' ' << std::quoted(e.getShipment()) << ' '
      << std::quoted(e.getAction()) << ' ' << std::quoted(e.getDetail()) << '\n'; });
    out << "END " << shipments.size() << '\n';
    if (!out) throw std::runtime_error("Snapshot write failed.");
}
DispatchCenter DispatchCenter::readSnapshot(std::istream& in) {
    DispatchCenter staged; std::string line;
    if (!std::getline(in, line) || line != "DISPATCH 1") throw std::runtime_error("Unsupported snapshot header.");
    bool nextSeen = false, ended = false;
    std::size_t lineNumber = 1;
    while (std::getline(in, line)) {
        ++lineNumber; if (line.size() > 4096) throw std::runtime_error("Oversized snapshot line.");
        if (ended) { if (!line.empty()) throw std::runtime_error("Data after END marker."); else continue; }
        std::istringstream row(line); std::string tag; row >> tag;
        try {
            if (tag == "NEXT") {
                if (nextSeen) throw std::runtime_error("Repeated NEXT.");
                row >> staged.nextSequence; nextSeen = true;
                if (staged.nextSequence == 0 || staged.nextSequence == std::numeric_limits<std::uint64_t>::max()) throw std::runtime_error("Invalid NEXT.");
            } else if (tag == "R") {
                std::string id, destination; row >> std::quoted(id) >> std::quoted(destination); staged.addRoute(id, destination);
            } else if (tag == "D") {
                std::string id, name; row >> std::quoted(id) >> std::quoted(name);
                if (std::any_of(staged.drivers.begin(), staged.drivers.end(), [&](const Driver& d) { return d.getId() == id; })) throw std::runtime_error("Duplicate driver.");
                staged.drivers.emplace_back(id, name);
            } else if (tag == "V") {
                std::string type, id; double capacity = 0; row >> std::quoted(type) >> std::quoted(id) >> capacity; staged.addVehicle(type, id, capacity);
            } else if (tag == "S") {
                std::string type, id, recipient, address, route, status; double weight = 0; std::uint64_t sequence = 0; unsigned attempts = 0;
                row >> std::quoted(type) >> std::quoted(id) >> std::quoted(recipient) >> std::quoted(address) >> weight
                    >> std::quoted(route) >> sequence >> std::quoted(status) >> attempts;
                if (!row || attempts > 1000000) throw std::runtime_error("Invalid shipment fields.");
                auto s = makeShipment(type, id, recipient, address, weight, route, sequence);
                s->restoreWorkflow(parseStatus(status), attempts);
                staged.shipments.insert(id, s);
                if (!staged.usedTracking.find(id)) staged.usedTracking.insert(id, true);
                if (s->getStatus() == Status::Pending) staged.pending.push(DispatchEntry(id, s->priority(), sequence));
            } else if (tag == "A") {
                std::string s, d, v; row >> std::quoted(s) >> std::quoted(d) >> std::quoted(v);
                staged.assignments.emplace_back(s, d, v);
            } else if (tag == "Q") {
                std::string id; row >> std::quoted(id); staged.availableDrivers.enqueue(id);
            } else if (tag == "E") {
                std::string time, id, action, detail; row >> std::quoted(time) >> std::quoted(id) >> std::quoted(action) >> std::quoted(detail);
                staged.events.pushBack(DeliveryEvent(time, id, action, detail));
                if (!staged.usedTracking.find(id)) staged.usedTracking.insert(id, true);
            } else if (tag == "END") {
                std::size_t count = 0; row >> count;
                if (count != staged.shipments.size()) throw std::runtime_error("END count mismatch.");
                ended = true;
            } else throw std::runtime_error("Unknown record type.");
            if (!row) throw std::runtime_error("Missing or invalid field.");
            row >> std::ws; if (!row.eof()) throw std::runtime_error("Unexpected extra field.");
        } catch (const std::exception& e) {
            throw std::runtime_error("Snapshot line " + std::to_string(lineNumber) + ": " + e.what());
        }
    }
    if (in.bad() || !ended || !nextSeen) throw std::runtime_error("Snapshot incomplete: NEXT/END missing or read failed.");
    staged.validate(); return staged;
}
