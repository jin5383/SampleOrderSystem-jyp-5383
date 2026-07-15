#pragma once

// Sample management sub-controller (PRD.md 7.1 / menu 1). Owns the
// register/list/search flow and delegates all business logic (validation,
// DataStore access) here so that ConsoleView stays limited to
// rendering/reading raw input (CLAUDE.md 3장/7장).
//
// Scope boundary: this controller only touches Sample-related DataStore
// CRUD (AddSample/GetAllSamples/FindSamplesByName). It does not participate
// in Order status transitions (feat-order-intake / feat-order-approval 담당).

#include "../Model/DataStore.h"
#include "../View/ConsoleView.h"

namespace sos::controller {

class SampleController {
public:
    SampleController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view);

    // Runs the "1. 시료 관리" sub-menu loop until the user selects
    // "0. 이전 메뉴로".
    void Run();

private:
    void HandleRegister();
    void HandleList();
    void HandleSearch();

    sos::model::DataStore& dataStore_;
    sos::view::ConsoleView& view_;
};

} // namespace sos::controller
