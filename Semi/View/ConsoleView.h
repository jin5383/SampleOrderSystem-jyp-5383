#pragma once

// Console rendering/input layer (PRD.md 6장, 8장). View must not touch
// DataStore or perform state-transition logic directly (CLAUDE.md 7장);
// it only formats data handed to it by the Controller and reads raw input.

#include <string>
#include <vector>

#include "../Model/Sample.h"

namespace sos::view {

// Summary block shown every time the main menu is (re)displayed
// (PRD.md 6장).
struct MainMenuSummary {
    std::string currentDateTime;  // "YYYY-MM-DD HH:mm:ss"
    int sampleTypeCount = 0;      // registered sample count
    int totalStock = 0;           // sum of Sample.stock across all samples (ea)
    int totalOrderCount = 0;      // cumulative order count
    int producingQueueCount = 0;  // current PRODUCING queue length
};

// Raw form input collected for sample registration (PRD.md 7.1). Basic
// input-format validation (non-empty name, positive time, yield in (0,1])
// happens while reading, matching the field definitions in PRD.md 5.1;
// what to do with the resulting values (e.g. calling DataStore::AddSample)
// remains a Controller responsibility.
struct SampleRegistrationInput {
    std::string name;
    double avgProductionTime = 0.0;
    double yield = 1.0;
};

class ConsoleView {
public:
    // Clears the screen so each new menu starts from a blank screen
    // (PRD.md 8장 "화면 Clear").
    void ClearScreen() const;

    // Prints the "===" header line + menu name, per the common screen rule
    // in PRD.md 8장.
    void PrintHeader(const std::string& menuName) const;

    void ShowMainMenu(const MainMenuSummary& summary) const;

    // Reads a menu choice from stdin. Returns -1 if the input was not a
    // valid integer (caller should show an error and re-prompt).
    int ReadMenuChoice() const;

    void ShowNotImplemented(const std::string& menuName) const;
    void ShowMessage(const std::string& message) const;
    void ShowError(const std::string& message) const;

    // Pauses until the user presses Enter, used before clearing back to
    // the main menu.
    void WaitForEnter() const;

    // ---- Sample management screens (PRD.md 7.1) ----

    // Prints the "1. 시료 관리" sub-menu options (등록/조회/검색/이전 메뉴로).
    // Reuse ReadMenuChoice() to read the selection, same as the main menu.
    void ShowSampleMenu() const;

    // Prompts for name/avgProductionTime/yield and re-prompts per field
    // until each value satisfies the basic input format from PRD.md 5.1
    // (non-empty name, avgProductionTime > 0, 0 < yield <= 1).
    SampleRegistrationInput ReadSampleRegistrationInput() const;

    // Shows a registration confirmation message with the sample's
    // display-format id ("S-XXX", PRD.md 5.1 / 12장 #3).
    void ShowSampleRegistered(const sos::model::Sample& sample) const;

    // Renders the sample list (id formatted as "S-XXX", name,
    // avgProductionTime, yield, current stock in "ea") handed in by the
    // Controller. Shows a placeholder message when the list is empty.
    void ShowSampleList(const std::vector<sos::model::Sample>& samples) const;

    // Prompts for a name search keyword (PRD.md 7.1 시료 검색).
    std::string ReadSearchKeyword() const;
};

} // namespace sos::view
