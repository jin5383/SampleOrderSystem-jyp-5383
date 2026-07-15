#include "DataStore.h"

#include <algorithm>

#include "Json.h"

namespace sos::model {

bool DataStore::Load(const std::string& filePath) {
    std::string content;
    if (!json::LoadTextFile(filePath, content)) {
        return false;
    }

    json::Value root = json::Value::Parse(content);

    std::vector<Sample> loadedSamples;
    if (const json::Value* samplesField = root.Get("samples")) {
        for (const json::Value& item : samplesField->Items()) {
            loadedSamples.push_back(Sample::FromJson(item));
        }
    }

    std::vector<Order> loadedOrders;
    if (const json::Value* ordersField = root.Get("orders")) {
        for (const json::Value& item : ordersField->Items()) {
            loadedOrders.push_back(Order::FromJson(item));
        }
    }

    std::vector<ProductionQueueItem> loadedQueue;
    if (const json::Value* queueField = root.Get("productionQueue")) {
        for (const json::Value& item : queueField->Items()) {
            loadedQueue.push_back(ProductionQueueItem::FromJson(item));
        }
    }

    samples_ = std::move(loadedSamples);
    orders_ = std::move(loadedOrders);
    productionQueue_ = std::move(loadedQueue);

    if (const json::Value* field = root.Get("nextSampleId")) {
        nextSampleId_ = field->AsInt();
    } else {
        nextSampleId_ = 1;
        for (const Sample& sample : samples_) {
            nextSampleId_ = std::max(nextSampleId_, sample.id + 1);
        }
    }

    if (const json::Value* field = root.Get("nextOrderId")) {
        nextOrderId_ = field->AsInt();
    } else {
        nextOrderId_ = 1;
        for (const Order& order : orders_) {
            nextOrderId_ = std::max(nextOrderId_, order.id + 1);
        }
    }

    return true;
}

void DataStore::Save(const std::string& filePath) const {
    json::Value root = json::Value::MakeObject();
    root.Set("nextSampleId", nextSampleId_);
    root.Set("nextOrderId", nextOrderId_);

    json::Value samplesJson = json::Value::MakeArray();
    for (const Sample& sample : samples_) {
        samplesJson.Append(sample.ToJson());
    }
    root.Set("samples", samplesJson);

    json::Value ordersJson = json::Value::MakeArray();
    for (const Order& order : orders_) {
        ordersJson.Append(order.ToJson());
    }
    root.Set("orders", ordersJson);

    json::Value queueJson = json::Value::MakeArray();
    for (const ProductionQueueItem& item : productionQueue_) {
        queueJson.Append(item.ToJson());
    }
    root.Set("productionQueue", queueJson);

    json::SaveTextFile(filePath, root.Stringify());
}

Sample DataStore::AddSample(const std::string& name, double avgProductionTime, double yield) {
    Sample sample;
    sample.id = nextSampleId_++;
    sample.name = name;
    sample.avgProductionTime = avgProductionTime;
    sample.yield = yield;
    sample.stock = 0; // PRD.md 10장 #3: initial stock is always 0.
    samples_.push_back(sample);
    return sample;
}

const std::vector<Sample>& DataStore::GetAllSamples() const {
    return samples_;
}

Sample* DataStore::FindSample(int id) {
    for (Sample& sample : samples_) {
        if (sample.id == id) {
            return &sample;
        }
    }
    return nullptr;
}

const Sample* DataStore::FindSample(int id) const {
    for (const Sample& sample : samples_) {
        if (sample.id == id) {
            return &sample;
        }
    }
    return nullptr;
}

std::vector<Sample> DataStore::FindSamplesByName(const std::string& keyword) const {
    std::vector<Sample> matches;
    for (const Sample& sample : samples_) {
        if (sample.name.find(keyword) != std::string::npos) {
            matches.push_back(sample);
        }
    }
    return matches;
}

bool DataStore::UpdateSample(const Sample& sample) {
    Sample* existing = FindSample(sample.id);
    if (existing == nullptr) {
        return false;
    }
    *existing = sample;
    return true;
}

bool DataStore::DeleteSample(int id) {
    auto it = std::find_if(samples_.begin(), samples_.end(),
                            [id](const Sample& sample) { return sample.id == id; });
    if (it == samples_.end()) {
        return false;
    }
    samples_.erase(it);
    return true;
}

Order DataStore::AddOrder(int sampleId, const std::string& customerName, int quantity) {
    Order order;
    order.id = nextOrderId_++;
    order.sampleId = sampleId;
    order.customerName = customerName;
    order.quantity = quantity;
    order.status = OrderStatus::RESERVED;
    orders_.push_back(order);
    return order;
}

const std::vector<Order>& DataStore::GetAllOrders() const {
    return orders_;
}

Order* DataStore::FindOrder(int id) {
    for (Order& order : orders_) {
        if (order.id == id) {
            return &order;
        }
    }
    return nullptr;
}

const Order* DataStore::FindOrder(int id) const {
    for (const Order& order : orders_) {
        if (order.id == id) {
            return &order;
        }
    }
    return nullptr;
}

bool DataStore::UpdateOrder(const Order& order) {
    Order* existing = FindOrder(order.id);
    if (existing == nullptr) {
        return false;
    }
    *existing = order;
    return true;
}

bool DataStore::DeleteOrder(int id) {
    auto it = std::find_if(orders_.begin(), orders_.end(),
                            [id](const Order& order) { return order.id == id; });
    if (it == orders_.end()) {
        return false;
    }
    orders_.erase(it);
    return true;
}

std::vector<ProductionQueueItem>& DataStore::GetProductionQueue() {
    return productionQueue_;
}

const std::vector<ProductionQueueItem>& DataStore::GetProductionQueue() const {
    return productionQueue_;
}

void DataStore::AddProductionQueueItem(const ProductionQueueItem& item) {
    productionQueue_.push_back(item);
}

} // namespace sos::model
