#include "MonitoringController.h"

#include "../Model/DateTimeUtils.h"
#include "../Model/Order.h"
#include "../Model/ProductionScheduler.h"
#include "../Model/Sample.h"
#include "../Model/StockUtils.h"

namespace sos::controller {

namespace {

// PRD.md 7.4 / 12장 #1: 여유/부족/고갈 판정.
// - stock == 0 이면 수요와 무관하게 "고갈"
// - stock < demand(CONFIRMED+PRODUCING 수량 합) 이면 "부족"
// - 그 외(stock > 0 && stock >= demand) 이면 "여유"
std::string JudgeStockStatus(int stock, int demand) {
    if (stock == 0) {
        return "고갈";
    }
    if (stock < demand) {
        return "부족";
    }
    return "여유";
}

} // namespace

MonitoringController::MonitoringController(sos::model::DataStore& dataStore,
                                             sos::view::ConsoleView& view)
    : dataStore_(dataStore), view_(view) {}

sos::view::OrderStatusCounts MonitoringController::BuildOrderStatusCounts() const {
    sos::view::OrderStatusCounts counts;
    for (const sos::model::Order& order : dataStore_.GetAllOrders()) {
        switch (order.status) {
            case sos::model::OrderStatus::RESERVED:
                ++counts.reservedCount;
                break;
            case sos::model::OrderStatus::CONFIRMED:
                ++counts.confirmedCount;
                break;
            case sos::model::OrderStatus::PRODUCING:
                ++counts.producingCount;
                break;
            case sos::model::OrderStatus::RELEASE:
                ++counts.releaseCount;
                break;
            case sos::model::OrderStatus::REJECTED:
                // PRD.md 4.1: REJECTED is excluded from monitoring
                // aggregation entirely.
                break;
        }
    }
    return counts;
}

std::vector<sos::view::SampleStockRow> MonitoringController::BuildSampleStockRows() const {
    std::vector<sos::view::SampleStockRow> rows;
    const std::vector<sos::model::Order>& allOrders = dataStore_.GetAllOrders();

    for (const sos::model::Sample& sample : dataStore_.GetAllSamples()) {
        int demand = sos::model::ComputeReservedDemand(sample, allOrders);

        sos::view::SampleStockRow row;
        row.sampleId = sample.id;
        row.sampleName = sample.name;
        row.stock = sample.stock;
        row.demand = demand;
        row.stockStatus = JudgeStockStatus(sample.stock, demand);
        rows.push_back(row);
    }
    return rows;
}

void MonitoringController::Run() {
    // Re-sync the production queue first (PRD.md 7.5), so 재고/수요 판정이
    // 화면을 열기 전에 이미 완료된 생산 건을 반영하도록 한다.
    sos::model::AdvanceProductionQueue(dataStore_);

    view_.ClearScreen();
    view_.PrintHeader("4. 모니터링");
    view_.ShowCurrentDateTime(sos::model::FormatLocalTime(sos::model::CurrentLocalTime(), "%Y-%m-%d %H:%M:%S"));

    view_.ShowOrderStatusCounts(BuildOrderStatusCounts());
    view_.ShowSampleStockStatusList(BuildSampleStockRows());

    view_.WaitForEnter();
}

} // namespace sos::controller
