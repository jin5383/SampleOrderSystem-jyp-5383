#pragma once

// Monitoring sub-controller (PRD.md 7.4 / menu 4). Read-only: aggregates
// order counts by status (RESERVED/CONFIRMED/PRODUCING/RELEASE, REJECTED
// excluded per PRD.md 4.1) and per-sample stock status (여유/부족/고갈,
// PRD.md 7.4 / 12장 #1) directly from DataStore each time the screen is
// shown, so figures always reflect the latest data (no cached state).
//
// Scope boundary: this controller never mutates Sample/Order data. It only
// reads via DataStore::GetAllOrders()/GetAllSamples() and reuses the shared
// derivation helper sos::model::ComputeReservedDemand (Model/StockUtils.h).

#include <vector>

#include "../Model/DataStore.h"
#include "../View/ConsoleView.h"

namespace sos::controller {

class MonitoringController {
public:
    MonitoringController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view);

    // Runs the full "4. 모니터링" screen once: shows the 상태별 주문 건수
    // table and the 시료별 재고 현황 table, then waits for Enter before
    // returning to the main menu.
    void Run();

private:
    sos::view::OrderStatusCounts BuildOrderStatusCounts() const;
    std::vector<sos::view::SampleStockRow> BuildSampleStockRows() const;

    sos::model::DataStore& dataStore_;
    sos::view::ConsoleView& view_;
};

} // namespace sos::controller
