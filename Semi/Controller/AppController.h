#pragma once

// Application entry-point controller (PRD.md 6장). Owns the single
// DataStore instance and the main menu loop. Domain feature agents
// (feat-sample-mgmt 등) should add their own Handle*() methods here (or in
// their own controller files under Controller/) rather than putting
// business logic in View.

#include <string>

#include "../Model/DataStore.h"
#include "../Model/Order.h"
#include "../View/ConsoleView.h"

namespace sos::controller {

class AppController {
public:
    AppController();

    // Runs the main menu loop until the user selects "0. 종료".
    void Run();

private:
    void ShowMainMenuAndSummary();
    void HandleMenuSelection(int choice);
    sos::view::MainMenuSummary BuildMainMenuSummary() const;

    // 3. 주문 승인/거절 (PRD.md 7.3/7.3.1). Loops showing the RESERVED
    // order list until the user backs out (0) or there is nothing left to
    // process.
    void HandleOrderApproval();

    // Computes what approving `order` right now would do (PRD.md 7.3.1),
    // for display on the approval confirmation screen before the user
    // commits to 승인/거절/취소. Read-only; does not mutate dataStore_.
    sos::view::ApprovalPreview BuildApprovalPreview(const sos::model::Order& order) const;

    // Approves a single RESERVED order in place: branches to
    // CONFIRMED/PRODUCING based on available stock (PRD.md 7.3.1) and, if
    // PRODUCING, registers a WAITING production queue item (interface
    // contract shared with feat-production-line, PRD.md 5.5/7.5 — this
    // controller only enqueues; advancing/completing the queue is out of
    // scope here).
    void ApproveOrder(sos::model::Order& order);

    // Formats `orderId` as the full "ORD-YYYYMMDD-####" display string
    // (ui-examples.md 3장) using today's date, matching OrderController's
    // display convention (the date portion is not a stored field — PRD.md
    // 5.2 12장 #3 — so it is always today's date, not the order's original
    // creation date).
    std::string FormatOrderNumber(int orderId) const;

    bool running_ = true;
    std::string dataFilePath_;
    sos::model::DataStore dataStore_;
    sos::view::ConsoleView view_;
};

} // namespace sos::controller
