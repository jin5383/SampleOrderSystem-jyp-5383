#pragma once

// Console rendering/input layer (PRD.md 6장, 8장). View must not touch
// DataStore or perform state-transition logic directly (CLAUDE.md 7장);
// it only formats data handed to it by the Controller and reads raw input.

#include <string>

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

// Summary of a to-be-created order shown on the confirmation screen before
// the reservation is committed (PRD.md 7.2, ui-examples.md 3장).
struct OrderConfirmationInfo {
    int sampleId = 0;
    std::string sampleName;
    std::string customerName;
    int quantity = 0;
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

    // ---- Generic input helpers (reusable by any feature) ----
    // Prints prompt and reads an integer. Returns false (leaving outValue
    // unchanged) if the input was not a valid integer.
    bool ReadInt(const std::string& prompt, int& outValue) const;
    // Prints prompt and re-prompts until a non-empty line is entered.
    std::string ReadNonEmptyLine(const std::string& prompt) const;
    // Prints prompt and re-prompts until the user answers Y/y or N/n.
    // Returns true for Y, false for N.
    bool ReadYesNo(const std::string& prompt) const;

    // ---- Display-id formatting (view-layer responsibility, PRD.md 5.1/5.2) ----
    // Formats Sample.id as the "S-001" style display id.
    std::string FormatSampleDisplayId(int sampleId) const;
    // Formats Order.id as "ORD-YYYYMMDD-####" given a creation date already
    // formatted as "YYYYMMDD".
    std::string FormatOrderNumber(const std::string& yyyymmdd, int orderId) const;

    // ---- 2. 시료 주문 (order intake, PRD.md 7.2 / ui-examples.md 3장) ----
    void ShowOrderIntakeConfirmation(const OrderConfirmationInfo& info) const;
    void ShowOrderCreated(const std::string& orderNumber) const;
    void ShowOrderCancelled() const;
};

} // namespace sos::view
