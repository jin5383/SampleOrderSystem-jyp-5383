#include "ProductionLineController.h"

#include <algorithm>
#include <chrono>

#include "../Model/ProductionScheduler.h"
#include "../Model/Sample.h"

namespace sos::controller {

ProductionLineController::ProductionLineController(sos::model::DataStore& dataStore,
                                                     sos::view::ConsoleView& view)
    : dataStore_(dataStore), view_(view) {}

void ProductionLineController::Show() {
    // Re-sync the queue to "now" right before drawing the screen (PRD.md
    // 7.5: 재실행/재조회 시점마다 진행률과 완료 여부를 다시 계산).
    sos::model::AdvanceProductionQueue(dataStore_);

    const std::vector<sos::model::ProductionQueueItem>& queue = dataStore_.GetProductionQueue();

    if (queue.empty()) {
        view_.ShowProductionQueueEmpty();
        return;
    }

    const sos::model::ProductionQueueItem& front = queue.front();
    std::vector<sos::model::ProductionQueueItem>::const_iterator waitingBegin = queue.begin();

    if (front.status == sos::model::ProductionQueueStatus::IN_PROGRESS) {
        const sos::model::Sample* sample = dataStore_.FindSample(front.sampleId);

        double progressPercent = 0.0;
        if (front.startTime.has_value() && front.endTime.has_value()) {
            const auto now = std::chrono::system_clock::now();
            const auto total = *front.endTime - *front.startTime;
            const auto elapsed = now - *front.startTime;
            if (total.count() > 0) {
                progressPercent = static_cast<double>(elapsed.count()) /
                                   static_cast<double>(total.count()) * 100.0;
            } else {
                progressPercent = 100.0;
            }
            progressPercent = std::clamp(progressPercent, 0.0, 100.0);
        }

        sos::view::ProductionInProgressInfo info;
        info.orderId = front.orderId;
        info.sampleName = (sample != nullptr) ? sample->name : "(알 수 없는 시료)";
        info.producedQuantity = front.producedQuantity;
        info.progressPercent = progressPercent;
        view_.ShowProductionInProgress(info);

        ++waitingBegin; // the front item itself is not part of the WAITING list.
    }

    std::vector<sos::view::ProductionWaitingRow> waitingRows;
    int nextListNumber = 1;
    for (auto it = waitingBegin; it != queue.end(); ++it) {
        const sos::model::ProductionQueueItem& item = *it;
        const sos::model::Sample* sample = dataStore_.FindSample(item.sampleId);

        sos::view::ProductionWaitingRow row;
        row.listNumber = nextListNumber++;
        row.orderId = item.orderId;
        row.sampleName = (sample != nullptr) ? sample->name : "(알 수 없는 시료)";
        row.producedQuantity = item.producedQuantity;
        waitingRows.push_back(row);
    }
    view_.ShowProductionWaitingList(waitingRows);
}

} // namespace sos::controller
