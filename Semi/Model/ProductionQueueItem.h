#pragma once

// Production queue item (PRD.md 5.5). Newly defined in Phase 2 since no PoC
// has a queue/time concept. The FIFO progress/advance logic itself belongs
// to feat-production-line; this header only fixes the data shape and its
// JSON (de)serialization so DataStore can persist/load it now.
//
// Absolute times (startTime/endTime) are stored in JSON as integer epoch
// seconds (UTC, via std::chrono::system_clock). A queue item that has not
// started yet has no startTime/endTime; this is represented by
// std::nullopt in memory and JSON null on disk.

#include <chrono>
#include <optional>

#include "Json.h"

namespace sos::model {

enum class ProductionQueueStatus {
    WAITING,
    IN_PROGRESS,
    DONE
};

std::string ToString(ProductionQueueStatus status);
ProductionQueueStatus ProductionQueueStatusFromString(const std::string& text);

using TimePoint = std::chrono::system_clock::time_point;

// Converts an absolute time point to/from integer epoch seconds, the
// canonical on-disk representation used by ProductionQueueItem::ToJson /
// FromJson (and reusable by feat-production-line for progress calculations).
long long ToEpochSeconds(const TimePoint& timePoint);
TimePoint FromEpochSeconds(long long epochSeconds);

struct ProductionQueueItem {
    int orderId = 0;
    int sampleId = 0;
    int producedQuantity = 0;
    std::optional<TimePoint> startTime;
    std::optional<TimePoint> endTime;
    ProductionQueueStatus status = ProductionQueueStatus::WAITING;

    json::Value ToJson() const;
    static ProductionQueueItem FromJson(const json::Value& value);
};

} // namespace sos::model
