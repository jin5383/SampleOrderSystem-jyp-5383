#pragma once

// Application entry-point controller (PRD.md 6장). Owns the single
// DataStore instance and the main menu loop. Domain feature agents
// (feat-sample-mgmt 등) should add their own Handle*() methods here (or in
// their own controller files under Controller/) rather than putting
// business logic in View.

#include <string>

#include "../Model/DataStore.h"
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

    bool running_ = true;
    std::string dataFilePath_;
    sos::model::DataStore dataStore_;
    sos::view::ConsoleView view_;
};

} // namespace sos::controller
