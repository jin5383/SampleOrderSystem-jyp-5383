#pragma once

// Production-line screen controller (PRD.md 7.5 / menu 5). Owns the
// "5. 생산라인 조회" flow: it re-syncs the FIFO queue to the current time via
// sos::model::AdvanceProductionQueue() and then renders the currently
// IN_PROGRESS item (with progress %) plus the FIFO-ordered WAITING list.
//
// Scope boundary: this controller only reads the already-advanced queue to
// build view rows; the WAITING->IN_PROGRESS/DONE state machine itself lives
// in Model/ProductionScheduler.h (shared with the AppController-constructor
// startup catch-up call).

#include "../Model/DataStore.h"
#include "../View/ConsoleView.h"

namespace sos::controller {

class ProductionLineController {
public:
    ProductionLineController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view);

    // Advances the queue to "now" and shows the production-line screen once.
    void Show();

private:
    sos::model::DataStore& dataStore_;
    sos::view::ConsoleView& view_;
};

} // namespace sos::controller
