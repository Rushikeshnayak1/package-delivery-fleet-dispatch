#ifndef DISPATCH_CENTER_H
#define DISPATCH_CENTER_H
#include "Domain.h"
#include "HashTable.h"
#include "PriorityQueue.h"
#include "Queue.h"
#include <iosfwd>

class DispatchCenter {
public:
    DispatchCenter();
    DispatchCenter(const DispatchCenter& other); // clone polymorphic domain objects
    DispatchCenter& operator=(const DispatchCenter& other);
    void swap(DispatchCenter& other) noexcept;
    void addShipment(const std::string& type, const std::string& id, const std::string& recipient,
                     const std::string& address, double weight, const std::string& route);
    const Shipment& findShipment(const std::string& id) const;
    void updateShipment(const std::string& id, const std::string& recipient, const std::string& address);
    void cancelShipment(const std::string& id);
    void deleteShipment(const std::string& id);
    void addDriver(const std::string& id, const std::string& name);
    void renameDriver(const std::string& id, const std::string& name);
    void deleteDriver(const std::string& id);
    void addVehicle(const std::string& type, const std::string& id, double capacity);
    void deleteVehicle(const std::string& id);
    void addRoute(const std::string& id, const std::string& destination);
    void deleteRoute(const std::string& id);
    std::string dispatchNext();
    void finishDelivery(const std::string& id, bool success, const std::string& note);
    void retryDelivery(const std::string& id);
    void viewShipments(std::ostream& out, const std::string& status = "") const;
    void viewResources(std::ostream& out) const;
    void statusReport(std::ostream& out) const;
    void rankedReport(std::ostream& out) const;
    void driverReport(std::ostream& out) const;
    void historyReport(std::ostream& out, const std::string& id = "") const;
    void seed(std::size_t count);
    std::size_t shipmentCount() const { return shipments.size(); }
    std::size_t pendingCount() const { return pending.size(); }
    std::size_t availableDriverCount() const { return availableDrivers.size(); }
    void validate() const;
    void writeSnapshot(std::ostream& out) const;
    static DispatchCenter readSnapshot(std::istream& in);
private:
    HashTable<std::shared_ptr<Shipment>> shipments;
    HashTable<bool> usedTracking;
    std::vector<Driver> drivers;
    std::vector<std::shared_ptr<Vehicle>> vehicles;
    std::vector<Route> routes;
    std::vector<Assignment> assignments;
    LinkedList<DeliveryEvent> events;
    Queue<std::string> availableDrivers;
    PriorityQueue<DispatchEntry, DispatchHigher> pending;
    std::uint64_t nextSequence;
    Shipment& mutableShipment(const std::string& id);
    void event(const std::string& id, const std::string& action, const std::string& detail);
    void removePending(const std::string& id);
    bool vehicleBusy(const std::string& id) const;
    bool driverBusy(const std::string& id) const;
};
#endif
