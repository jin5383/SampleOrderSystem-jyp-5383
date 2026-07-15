#pragma once

// Persistence layer (PRD.md 5.4). This class is the single source of truth
// for Sample/Order/ProductionQueueItem storage and must be reused (not
// re-implemented) by every feat-* agent (CLAUDE.md 4장).
//
// NOTE on pointer stability: FindSample()/FindOrder() return raw pointers
// into internal std::vector storage. Those pointers/references are only
// valid until the next Add*/Delete* call on the same container (standard
// std::vector invalidation rules). Callers should use the pointer
// immediately and not retain it across further DataStore mutations.

#include <string>
#include <vector>

#include "Order.h"
#include "ProductionQueueItem.h"
#include "Sample.h"

namespace sos::model {

// Default relative path (relative to the working directory the executable
// is run from) used by AppController if no other path is specified.
constexpr const char* kDefaultDataFilePath = "data/samples_orders.json";

class DataStore {
public:
    // Loads samples/orders/productionQueue from filePath into memory,
    // replacing current contents. Returns false if the file does not exist
    // or could not be parsed (in which case the store is left unchanged).
    bool Load(const std::string& filePath);

    // Serializes current in-memory state to filePath as JSON, creating
    // parent directories if needed.
    void Save(const std::string& filePath) const;

    // ---- Sample CRUD ----
    // Registers a new sample. id is auto-assigned via nextSampleId_; stock
    // is always initialized to 0 (PRD.md 10장 #3).
    Sample AddSample(const std::string& name, double avgProductionTime, double yield);
    const std::vector<Sample>& GetAllSamples() const;
    Sample* FindSample(int id);
    const Sample* FindSample(int id) const;
    std::vector<Sample> FindSamplesByName(const std::string& keyword) const;
    bool UpdateSample(const Sample& sample);
    bool DeleteSample(int id);

    // ---- Order CRUD ----
    // Creates a new order. id is auto-assigned via nextOrderId_; status is
    // always initialized to RESERVED (PRD.md 7.2).
    Order AddOrder(int sampleId, const std::string& customerName, int quantity);
    const std::vector<Order>& GetAllOrders() const;
    Order* FindOrder(int id);
    const Order* FindOrder(int id) const;
    bool UpdateOrder(const Order& order);
    bool DeleteOrder(int id);

    // ---- Production queue (container only; FIFO/advance logic belongs to
    // feat-production-line) ----
    std::vector<ProductionQueueItem>& GetProductionQueue();
    const std::vector<ProductionQueueItem>& GetProductionQueue() const;
    void AddProductionQueueItem(const ProductionQueueItem& item);

private:
    std::vector<Sample> samples_;
    std::vector<Order> orders_;
    std::vector<ProductionQueueItem> productionQueue_;
    int nextSampleId_ = 1;
    int nextOrderId_ = 1;
};

} // namespace sos::model
