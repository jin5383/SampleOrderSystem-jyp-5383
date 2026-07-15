#pragma once

// Console rendering/input layer (PRD.md 6장, 8장). View must not touch
// DataStore or perform state-transition logic directly (CLAUDE.md 7장);
// it only formats data handed to it by the Controller and reads raw input.

#include <string>
#include <vector>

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

// One row of the "접수된 주문 목록" (RESERVED orders) list shown by
// 3. 주문 승인/거절 (PRD.md 7.3). `listNumber` is the 1-based selection
// number shown to the user; `orderId` is the underlying Order::id used to
// look the order back up in DataStore once selected.
struct ReservedOrderRow {
    int listNumber = 0;
    int orderId = 0;
    std::string sampleName;
    int sampleStock = 0;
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

    // Prints `prompt` (no trailing newline) then reads an integer choice the
    // same way ReadMenuChoice() does. Returns -1 if the input was not a
    // valid integer.
    int ReadChoice(const std::string& prompt) const;

    void ShowNotImplemented(const std::string& menuName) const;
    void ShowMessage(const std::string& message) const;
    void ShowError(const std::string& message) const;

    // Pauses until the user presses Enter, used before clearing back to
    // the main menu.
    void WaitForEnter() const;

    // ---- 3. 주문 승인/거절 (PRD.md 7.3) ----

    // Shows the RESERVED-only order list (already filtered/numbered by the
    // controller).
    void ShowReservedOrderList(const std::vector<ReservedOrderRow>& rows) const;

    // Shown when there are currently no RESERVED orders to process.
    void ShowNoReservedOrders() const;

    // Shows the detail of the order about to be approved/rejected, before
    // asking for the approve/reject/cancel choice.
    void ShowApprovalMenu(const ReservedOrderRow& row) const;

    void ShowApprovalResultConfirmed(int orderId) const;
    void ShowApprovalResultProducing(int orderId, int shortage, int producedQuantity) const;
    void ShowRejectionResult(int orderId) const;
};

} // namespace sos::view
