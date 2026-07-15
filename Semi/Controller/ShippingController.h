#pragma once

// Controller for 출고 처리 (PRD.md 7.6). Owns only the CONFIRMED -> RELEASE
// transition: lists CONFIRMED orders, lets the user pick one, deducts the
// order's claimed stock (PRD.md 7.3.1/12장 #4) from Sample::stock, and
// transitions the order to RELEASE. No other status transition (approval,
// production completion) is in scope here (CLAUDE.md 경계).
//
// This controller does not own the DataStore/ConsoleView; it borrows
// references from AppController for the lifetime of a single menu
// interaction, matching OrderController/SampleController's pattern.

#include "../Model/DataStore.h"
#include "../View/ConsoleView.h"

namespace sos::controller {

class ShippingController {
public:
    ShippingController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view);

    // Runs the full "6. 출고 처리" interaction: loops showing the CONFIRMED
    // order list until the user backs out (0) or there is nothing left to
    // ship.
    void Run();

private:
    // Ships a single CONFIRMED order in place: subtracts what it claimed
    // from Sample::stock (via StockUtils::ComputeClaimedQuantity, PRD.md
    // 7.3.1/12장 #4) and transitions it to RELEASE.
    void ShipOrder(sos::model::Order& order);

    sos::model::DataStore& dataStore_;
    sos::view::ConsoleView& view_;
};

} // namespace sos::controller
