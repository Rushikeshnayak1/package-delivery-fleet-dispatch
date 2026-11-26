#ifndef DISPATCH_DOMAIN_H
#define DISPATCH_DOMAIN_H
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

void validateText(const std::string& value, const std::string& field);
enum class Status { Pending, Dispatched, Delivered, Failed, Cancelled };
std::string statusName(Status status);
Status parseStatus(const std::string& value);

class Shipment {
public:
    Shipment();
    Shipment(const std::string& id, const std::string& recipient, const std::string& address,
             double weight, const std::string& route, std::uint64_t sequence);
    Shipment(const Shipment& other); // std::string members copy their own storage.
    virtual ~Shipment() = default;
    virtual std::string type() const = 0;
    virtual int priority() const = 0;
    virtual std::string handling() const = 0;
    virtual std::shared_ptr<Shipment> clone() const = 0;
    const std::string& getId() const { return id; }
    const std::string& getRecipient() const { return recipient; }
    const std::string& getAddress() const { return address; }
    const std::string& getRoute() const { return route; }
    double getWeight() const { return weight; }
    std::uint64_t getSequence() const { return sequence; }
    Status getStatus() const { return status; }
    unsigned getAttempts() const { return attempts; }
    void setRecipient(const std::string& value);
    void setAddress(const std::string& value);
    void dispatch();
    void finish(bool success);
    void retry();
    void cancel();
    void restoreWorkflow(Status savedStatus, unsigned savedAttempts);
    bool operator==(const Shipment& other) const { return id == other.id; }
    bool operator<(const Shipment& other) const;
    friend std::ostream& operator<<(std::ostream& out, const Shipment& value);
private:
    std::string id, recipient, address;
    double weight;
    std::string route;
    std::uint64_t sequence;
    Status status;
    unsigned attempts;

};
class StandardShipment : public Shipment {
public:
    StandardShipment() = default;
    using Shipment::Shipment;
    std::string type() const override { return "Standard"; }
    int priority() const override { return 1; }
    std::string handling() const override { return "Normal parcel handling"; }
    std::shared_ptr<Shipment> clone() const override { return std::make_shared<StandardShipment>(*this); }
};
class ExpressShipment : public Shipment {
public:
    ExpressShipment() = default;
    using Shipment::Shipment;
    std::string type() const override { return "Express"; }
    int priority() const override { return 3; }
    std::string handling() const override { return "Dispatch before lower-priority parcels"; }
    std::shared_ptr<Shipment> clone() const override { return std::make_shared<ExpressShipment>(*this); }
};
class FragileShipment : public Shipment {
public:
    FragileShipment() = default;
    using Shipment::Shipment;
    std::string type() const override { return "Fragile"; }
    int priority() const override { return 2; }
    std::string handling() const override { return "Upright, padded and careful handling"; }
    std::shared_ptr<Shipment> clone() const override { return std::make_shared<FragileShipment>(*this); }
};
std::shared_ptr<Shipment> makeShipment(const std::string& type, const std::string& id,
 const std::string& recipient, const std::string& address, double weight,
 const std::string& route, std::uint64_t sequence);
class Vehicle {
public:
    Vehicle();
    Vehicle(const std::string& id, double capacity);
    virtual ~Vehicle() = default;
    const std::string& getId() const { return id; }
    double getCapacity() const { return capacity; }
    virtual std::string type() const = 0;
    virtual std::string instructions() const = 0;
    virtual std::shared_ptr<Vehicle> clone() const = 0;
    bool canCarry(const Shipment& s) const { return s.getWeight() <= capacity; }
private:
    std::string id;
    double capacity;
};
class Van : public Vehicle {
public:
    Van() : Vehicle("DEFAULT_VAN", 100) {}
    Van(const std::string& id, double capacity) : Vehicle(id, capacity) {}
    std::string type() const override { return "Van"; }
    std::string instructions() const override { return "Local delivery using van"; }
    std::shared_ptr<Vehicle> clone() const override { return std::make_shared<Van>(*this); }
};
class Truck : public Vehicle {
public:
    Truck() : Vehicle("DEFAULT_TRUCK", 1000) {}
    Truck(const std::string& id, double capacity) : Vehicle(id, capacity) {}
    std::string type() const override { return "Truck"; }
    std::string instructions() const override { return "Truck delivery with loading check"; }
    std::shared_ptr<Vehicle> clone() const override { return std::make_shared<Truck>(*this); }
};
class Driver {
public:
    Driver() : id("DEFAULT_DRIVER"), name("Demo Driver") {}
    Driver(const std::string& id, const std::string& name);
    const std::string& getId() const { return id; }
    const std::string& getName() const { return name; }
    void setName(const std::string& value) { validateText(value, "Driver name"); name = value; }
private:
    std::string id, name;
};
class Route {
public:
    Route() : id("DEFAULT_ROUTE"), destination("Demo destination") {}
    Route(const std::string& id, const std::string& destination);
    const std::string& getId() const { return id; }
    const std::string& getDestination() const { return destination; }
private:
    std::string id, destination;
};
class Assignment {
public:
    Assignment(const std::string& shipment, const std::string& driver, const std::string& vehicle)
      : shipment(shipment), driver(driver), vehicle(vehicle) {}
    const std::string& getShipment() const { return shipment; }
    const std::string& getDriver() const { return driver; }
    const std::string& getVehicle() const { return vehicle; }
private:
    std::string shipment, driver, vehicle;
};
class DeliveryEvent {
public:
    DeliveryEvent(const std::string& timestamp, const std::string& shipment,
                  const std::string& action, const std::string& detail);
    const std::string& getTimestamp() const { return timestamp; }
    const std::string& getShipment() const { return shipment; }
    const std::string& getAction() const { return action; }
    const std::string& getDetail() const { return detail; }
private:
    std::string timestamp, shipment, action, detail;
};
// Immutable heap key: status/address edits cannot silently invalidate heap ordering.
class DispatchEntry {
public:
    DispatchEntry(const std::string& id, int priority, std::uint64_t sequence)
      : id(id), priority(priority), sequence(sequence) {}
    const std::string& getId() const { return id; }
    int getPriority() const { return priority; }
    std::uint64_t getSequence() const { return sequence; }
private:
    std::string id;
    int priority;
    std::uint64_t sequence;
};
class DispatchHigher {
public:
    bool operator()(const DispatchEntry& a, const DispatchEntry& b) const {
        return a.getPriority() != b.getPriority() ? a.getPriority() > b.getPriority()
                                                : a.getSequence() < b.getSequence();
    }
};
std::string timestampNow();
#endif
