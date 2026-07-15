#include "ProductionQueueItem.h"

namespace sos::model {

std::string ToString(ProductionQueueStatus status) {
    switch (status) {
        case ProductionQueueStatus::WAITING: return "WAITING";
        case ProductionQueueStatus::IN_PROGRESS: return "IN_PROGRESS";
        case ProductionQueueStatus::DONE: return "DONE";
    }
    return "WAITING";
}

ProductionQueueStatus ProductionQueueStatusFromString(const std::string& text) {
    if (text == "WAITING") return ProductionQueueStatus::WAITING;
    if (text == "IN_PROGRESS") return ProductionQueueStatus::IN_PROGRESS;
    if (text == "DONE") return ProductionQueueStatus::DONE;
    return ProductionQueueStatus::WAITING;
}

long long ToEpochSeconds(const TimePoint& timePoint) {
    return static_cast<long long>(
        std::chrono::duration_cast<std::chrono::seconds>(timePoint.time_since_epoch()).count());
}

TimePoint FromEpochSeconds(long long epochSeconds) {
    return TimePoint(std::chrono::seconds(epochSeconds));
}

json::Value ProductionQueueItem::ToJson() const {
    json::Value value = json::Value::MakeObject();
    value.Set("orderId", orderId);
    value.Set("sampleId", sampleId);
    value.Set("producedQuantity", producedQuantity);
    value.Set("startTime", startTime.has_value()
                                ? json::Value(static_cast<double>(ToEpochSeconds(*startTime)))
                                : json::Value::MakeNull());
    value.Set("endTime", endTime.has_value()
                              ? json::Value(static_cast<double>(ToEpochSeconds(*endTime)))
                              : json::Value::MakeNull());
    value.Set("status", ToString(status));
    return value;
}

ProductionQueueItem ProductionQueueItem::FromJson(const json::Value& value) {
    ProductionQueueItem item;
    if (const json::Value* field = value.Get("orderId")) {
        item.orderId = field->AsInt();
    }
    if (const json::Value* field = value.Get("sampleId")) {
        item.sampleId = field->AsInt();
    }
    if (const json::Value* field = value.Get("producedQuantity")) {
        item.producedQuantity = field->AsInt();
    }
    if (const json::Value* field = value.Get("startTime"); field && !field->IsNull()) {
        item.startTime = FromEpochSeconds(static_cast<long long>(field->AsNumber()));
    }
    if (const json::Value* field = value.Get("endTime"); field && !field->IsNull()) {
        item.endTime = FromEpochSeconds(static_cast<long long>(field->AsNumber()));
    }
    if (const json::Value* field = value.Get("status")) {
        item.status = ProductionQueueStatusFromString(field->AsString());
    }
    return item;
}

} // namespace sos::model
