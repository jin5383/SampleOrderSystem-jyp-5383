#pragma once

// Controller for 시료 주문(예약) (PRD.md 7.2 / ui-examples.md 3장). Owns only
// the order-intake flow (sample id / customer name / quantity input ->
// confirmation -> RESERVED order creation). Approval/rejection and any
// later state transition (CONFIRMED/PRODUCING/REJECTED) are out of scope
// here and belong to feat-order-approval (CLAUDE.md 경계).
//
// This controller does not own the DataStore/ConsoleView; it borrows
// references from AppController for the lifetime of a single menu
// interaction.

#include "../Model/DataStore.h"
#include "../View/ConsoleView.h"

namespace sos::controller {

class OrderController {
public:
    OrderController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view);

    // Runs the full "2. 시료 주문" interaction: prompts for sample id,
    // customer name, quantity, shows a confirmation step, and on
    // confirmation creates a new Order via DataStore::AddOrder (which
    // always initializes status to RESERVED). Entering sample id 0 or
    // answering "N" at the confirmation step cancels without creating an
    // order.
    void CreateOrder();

private:
    // Prompts for a sample id, re-prompting on non-integer input or on an
    // id that does not exist in dataStore_ (PRD.md 7.2). Returns nullptr if
    // the user cancels by entering 0.
    const sos::model::Sample* PromptForExistingSample();

    // Prompts for a positive order quantity, re-prompting until valid.
    int PromptForQuantity();

    sos::model::DataStore& dataStore_;
    sos::view::ConsoleView& view_;
};

} // namespace sos::controller
