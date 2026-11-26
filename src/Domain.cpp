#include "Domain.h"
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

void validateText(const std::string& value, const std::string& field) {
    if (value.empty() || value.size() > 200 || value.find_first_not_of(' ') == std::string::npos)
        throw std::invalid_argument(field + " must contain 1-200 nonblank characters.");
    for (unsigned char c : value) if (c < 32 || c == 127)
        throw std::invalid_argument(field + " cannot contain control characters.");
}
std::string statusName(Status status) {
    switch (status) {
        case Status::Pending: return "Pending";
        case Status::Dispatched: return "Dispatched";
        case Status::Delivered: return "Delivered";
        case Status::Failed: return "Failed";
        case Status::Cancelled: return "Cancelled";
    }
    throw std::invalid_argument("Unknown status.");
}
Status parseStatus(const std::string& value) {
    for (auto status : {Status::Pending, Status::Dispatched, Status::Delivered, Status::Failed, Status::Cancelled})
        if (statusName(status) == value) return status;
    throw std::invalid_argument("Invalid saved status: " + value);
}
Shipment::Shipment() : Shipment("DEFAULT", "Demo Recipient", "Demo Address", 1, "R001", 0) {}
Shipment::Shipment(const std::string& id, const std::string& recipient, const std::string& address,
 double weight, const std::string& route, std::uint64_t sequence)
 : id(id), recipient(recipient), address(address), weight(weight), route(route),
   sequence(sequence), status(Status::Pending), attempts(0) {
    validateText(id, "Tracking number"); validateText(recipient, "Recipient");
    validateText(address, "Address"); validateText(route, "Route ID");
    if (!std::isfinite(weight) || weight <= 0 || weight > 100000)
        throw std::invalid_argument("Weight must be greater than 0 and at most 100000 kg.");
}
Shipment::Shipment(const Shipment& other)
 : id(other.id), recipient(other.recipient), address(other.address), weight(other.weight),
   route(other.route), sequence(other.sequence), status(other.status), attempts(other.attempts) {}
void Shipment::setRecipient(const std::string& value) { validateText(value, "Recipient"); recipient = value; }
void Shipment::setAddress(const std::string& value) { validateText(value, "Address"); address = value; }
bool Shipment::operator<(const Shipment& other) const {
    if (priority() != other.priority()) return priority() < other.priority();
    return sequence > other.sequence;
}
std::ostream& operator<<(std::ostream& out, const Shipment& s) {
    return out << s.id << " | " << s.type() << " | " << s.recipient << " | " << s.address
      << " | " << s.weight << " kg | route " << s.route << " | " << statusName(s.status)
      << " | attempts " << s.attempts << " | " << s.handling();
}
std::shared_ptr<Shipment> makeShipment(const std::string& type, const std::string& id,
 const std::string& recipient, const std::string& address, double weight,
 const std::string& route, std::uint64_t sequence) {
    if (type == "Standard") return std::make_shared<StandardShipment>(id, recipient, address, weight, route, sequence);
    if (type == "Express") return std::make_shared<ExpressShipment>(id, recipient, address, weight, route, sequence);
    if (type == "Fragile") return std::make_shared<FragileShipment>(id, recipient, address, weight, route, sequence);
    throw std::invalid_argument("Type must be Standard, Express, or Fragile (case sensitive).");
}
Vehicle::Vehicle() : Vehicle("DEFAULT", 100) {}
Vehicle::Vehicle(const std::string& id, double capacity) : id(id), capacity(capacity) {
    validateText(id, "Vehicle ID");
    if (!std::isfinite(capacity) || capacity <= 0 || capacity > 100000)
        throw std::invalid_argument("Capacity must be greater than 0 and at most 100000 kg.");
}
Driver::Driver(const std::string& id, const std::string& name) : id(id), name(name) {
    validateText(id, "Driver ID"); validateText(name, "Driver name");
}
Route::Route(const std::string& id, const std::string& destination) : id(id), destination(destination) {
    validateText(id, "Route ID"); validateText(destination, "Destination");
}
DeliveryEvent::DeliveryEvent(const std::string& timestamp, const std::string& shipment,
 const std::string& action, const std::string& detail)
 : timestamp(timestamp), shipment(shipment), action(action), detail(detail) {
    validateText(timestamp, "Event timestamp"); validateText(shipment, "Event tracking number");
    validateText(action, "Event action"); validateText(detail, "Event detail");
}
std::string timestampNow() {
    const std::time_t now = std::time(nullptr);
    const std::tm utc = *std::gmtime(&now);
    std::ostringstream out; out << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ"); return out.str();
}

void Shipment::dispatch() {
    if (status != Status::Pending || attempts >= 1000000) throw std::runtime_error("Shipment cannot be dispatched.");
    status = Status::Dispatched; ++attempts;
}
void Shipment::finish(bool success) {
    if (status != Status::Dispatched) throw std::runtime_error("Shipment is not dispatched.");
    status = success ? Status::Delivered : Status::Failed;
}
void Shipment::retry() {
    if (status != Status::Failed) throw std::runtime_error("Only Failed shipments can be retried.");
    status = Status::Pending;
}
void Shipment::cancel() {
    if (status != Status::Pending && status != Status::Failed) throw std::runtime_error("Only Pending or Failed shipments can be cancelled.");
    status = Status::Cancelled;
}
void Shipment::restoreWorkflow(Status savedStatus, unsigned savedAttempts) {
    if (savedAttempts > 1000000 || ((savedStatus == Status::Dispatched || savedStatus == Status::Delivered || savedStatus == Status::Failed) && savedAttempts == 0))
        throw std::runtime_error("Saved status/attempt count is invalid.");
    status = savedStatus; attempts = savedAttempts;
}
