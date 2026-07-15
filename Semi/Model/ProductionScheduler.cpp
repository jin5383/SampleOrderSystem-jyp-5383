#include "ProductionScheduler.h"

#include <chrono>
#include <optional>
#include <ratio>

namespace sos::model {

namespace {

// Adds `minutes` (as a floating-point duration) to `timePoint`, matching
// PRD.md 7.5's "총 생산 시간 = 평균 생산시간 * 실생산량" (both in minutes).
TimePoint AddMinutes(const TimePoint& timePoint, double minutes) {
    using MinutesD = std::chrono::duration<double, std::ratio<60>>;
    return timePoint + std::chrono::duration_cast<TimePoint::duration>(MinutesD(minutes));
}

} // namespace

void AdvanceProductionQueue(DataStore& dataStore) {
    std::vector<ProductionQueueItem>& queue = dataStore.GetProductionQueue();
    const TimePoint now = std::chrono::system_clock::now();

    // When a DONE item's endTime becomes the next item's startTime (PRD.md
    // 7.5 "연쇄적으로 DONE 처리"), that time is carried forward here so the
    // next WAITING->IN_PROGRESS promotion in this same call uses it instead
    // of `now`.
    std::optional<TimePoint> chainedStartTime;

    while (!queue.empty()) {
        ProductionQueueItem& front = queue.front();

        if (front.status == ProductionQueueStatus::WAITING) {
            const Sample* sample = dataStore.FindSample(front.sampleId);
            const double avgProductionTime = (sample != nullptr) ? sample->avgProductionTime : 0.0;
            const double totalProductionMinutes = avgProductionTime * front.producedQuantity;

            const TimePoint startTime = chainedStartTime.value_or(now);
            front.startTime = startTime;
            front.endTime = AddMinutes(startTime, totalProductionMinutes);
            front.status = ProductionQueueStatus::IN_PROGRESS;
            chainedStartTime.reset();
        }

        // front.status is now IN_PROGRESS (either just promoted above or
        // already was from a previous run/call).
        if (!front.endTime.has_value() || now < *front.endTime) {
            // Still genuinely in progress: nothing more to advance right now.
            break;
        }

        // endTime has passed: complete this item (PRD.md 7.5/7.3.1 재고
        // 반영 시점 — DONE되는 순간 한 번에 stock 반영).
        Sample* sample = dataStore.FindSample(front.sampleId);
        if (sample != nullptr) {
            sample->stock += front.producedQuantity;
            dataStore.UpdateSample(*sample);
        }

        Order* order = dataStore.FindOrder(front.orderId);
        if (order != nullptr && order->status == OrderStatus::PRODUCING) {
            order->status = OrderStatus::CONFIRMED;
            dataStore.UpdateOrder(*order);
        }

        chainedStartTime = *front.endTime;
        queue.erase(queue.begin());
    }
}

} // namespace sos::model
