#pragma once

// Console rendering/input layer (PRD.md 6장, 8장). View must not touch
// DataStore or perform state-transition logic directly (CLAUDE.md 7장);
// it only formats data handed to it by the Controller and reads raw input.

#include <optional>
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

// Summary of a to-be-created order shown on the confirmation screen before
// the reservation is committed (PRD.md 7.2, ui-examples.md 3장).
struct OrderConfirmationInfo {
    int sampleId = 0;
    std::string sampleName;
    std::string customerName;
    int quantity = 0;
};

// One row of the "접수된 주문 목록" (RESERVED orders) list shown by
// 3. 주문 승인/거절 (PRD.md 7.3). `listNumber` is the 1-based selection
// number shown to the user; `orderId` is the underlying Order::id used to
// look the order back up in DataStore once selected; `orderNumber` is the
// full "ORD-YYYYMMDD-####" display string (ui-examples.md 3장) shown to the
// user instead of the raw id.
struct ReservedOrderRow {
    int listNumber = 0;
    int orderId = 0;
    std::string orderNumber;
    std::string sampleName;
    int sampleStock = 0;
    std::string customerName;
    int quantity = 0;
};

// Preview of what approving a RESERVED order would do (PRD.md 7.3/7.3.1),
// shown alongside the approve/reject/cancel choice so the user can see the
// PRODUCING cost (추가 필요 수량, 예상 생산 시간) before committing, not only
// after. `stockSufficient == true` means the order would be confirmed
// immediately; the remaining fields are only meaningful when it's false.
struct ApprovalPreview {
    bool stockSufficient = true;
    int shortage = 0;
    int producedQuantity = 0;
    double estimatedProductionMinutes = 0.0;
};

// One row of the "CONFIRMED 주문 목록" (출고 대기) list shown by
// 6. 출고 처리 (PRD.md 7.6). `listNumber` is the 1-based selection number
// shown to the user; `orderId` is the underlying Order::id used to look the
// order back up in DataStore once selected.
struct ConfirmedOrderRow {
    int listNumber = 0;
    int orderId = 0;
    std::string sampleName;
    int sampleStock = 0;
    std::string customerName;
    int quantity = 0;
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

// ---- 4. 모니터링 (PRD.md 7.4) ----

// One row of the "상태별 주문 건수" table. REJECTED is intentionally not a
// field here since it is excluded from monitoring aggregation (PRD.md 4.1).
struct OrderStatusCounts {
    int reservedCount = 0;
    int confirmedCount = 0;
    int producingCount = 0;
    int releaseCount = 0;
};

// One row of the "시료별 재고 현황" table (PRD.md 7.4 / 7.3.1). `demand` is
// the sum of CONFIRMED+PRODUCING order quantities for this sample
// (sos::model::ComputeReservedDemand); `stockStatus` is the already-decided
// 여유/부족/고갈 label so the View stays free of judgement logic.
struct SampleStockRow {
    int sampleId = 0;
    std::string sampleName;
    int stock = 0;
    int demand = 0;
    std::string stockStatus;
};

// Currently IN_PROGRESS queue item shown by "5. 생산라인 조회" (PRD.md 7.5).
// `progressPercent` is already clamped to [0, 100] by the controller.
struct ProductionInProgressInfo {
    int orderId = 0;
    std::string sampleName;
    int producedQuantity = 0;
    double progressPercent = 0.0;
};

// One row of the FIFO-ordered WAITING queue shown by "5. 생산라인 조회".
struct ProductionWaitingRow {
    int listNumber = 0;
    int orderId = 0;
    std::string sampleName;
    int producedQuantity = 0;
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

    // Returns true once stdin has reached end-of-file. Callers that
    // re-prompt in a loop after ReadMenuChoice()/ReadChoice() returns -1
    // must check this first and exit gracefully instead of re-prompting
    // forever against a stream that can no longer produce input.
    bool IsInputClosed() const;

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

    // Parses a "S-001" style display id (as shown by FormatSampleDisplayId
    // and used as the 시료 ID input in ui-examples.md 3장) back into the
    // underlying Sample::id. Case-insensitive on the "S" prefix, tolerant of
    // leading/trailing whitespace, and accepts any number of digits (not
    // just the 3-digit zero-padded default). Returns std::nullopt if `input`
    // does not match the "S-<digits>" shape at all.
    std::optional<int> ParseSampleDisplayId(const std::string& input) const;
    // Formats Order.id as "ORD-YYYYMMDD-####" given a creation date already
    // formatted as "YYYYMMDD".
    std::string FormatOrderNumber(const std::string& yyyymmdd, int orderId) const;

    // ---- 2. 시료 주문 (order intake, PRD.md 7.2 / ui-examples.md 3장) ----
    void ShowOrderIntakeConfirmation(const OrderConfirmationInfo& info) const;
    void ShowOrderCreated(const std::string& orderNumber) const;
    void ShowOrderCancelled() const;

    // ---- 3. 주문 승인/거절 (PRD.md 7.3) ----

    // Shows the RESERVED-only order list (already filtered/numbered by the
    // controller).
    void ShowReservedOrderList(const std::vector<ReservedOrderRow>& rows) const;

    // Shown when there are currently no RESERVED orders to process.
    void ShowNoReservedOrders() const;

    // Shows the detail of the order about to be approved/rejected, along
    // with `preview` of what approving it right now would do (PRD.md
    // 7.3/7.3.1 — 재고 부족 시 추가 필요 수량과 예상 생산 시간), before asking
    // for the approve/reject/cancel choice.
    void ShowApprovalMenu(const ReservedOrderRow& row, const ApprovalPreview& preview) const;

    void ShowApprovalResultConfirmed(const std::string& orderNumber) const;
    void ShowApprovalResultProducing(const std::string& orderNumber, int shortage, int producedQuantity) const;
    void ShowRejectionResult(const std::string& orderNumber) const;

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

    // ---- 4. 모니터링 (PRD.md 7.4) ----

    // Shows the current date/time ("YYYY-MM-DD HH:mm:ss") at the top of the
    // 모니터링 screen, so the user can see how fresh the figures below are.
    void ShowCurrentDateTime(const std::string& currentDateTime) const;

    // Shows the 상태별 주문 건수 table (RESERVED/CONFIRMED/PRODUCING/RELEASE;
    // REJECTED is excluded from aggregation per PRD.md 4.1).
    void ShowOrderStatusCounts(const OrderStatusCounts& counts) const;

    // Shows the 시료별 재고 현황 table (stock + 여유/부족/고갈 status per
    // sample). Shows a placeholder message when there are no samples.
    void ShowSampleStockStatusList(const std::vector<SampleStockRow>& rows) const;

    // ---- 5. 생산라인 조회 (PRD.md 7.5) ----

    // Shows the currently IN_PROGRESS queue item (order/sample/실생산량/
    // progress %), if any.
    void ShowProductionInProgress(const ProductionInProgressInfo& info) const;

    // Shown when the queue is entirely empty (no IN_PROGRESS and no WAITING
    // items).
    void ShowProductionQueueEmpty() const;

    // Shows the FIFO-ordered WAITING queue rows. Shows a placeholder message
    // when there are none.
    void ShowProductionWaitingList(const std::vector<ProductionWaitingRow>& rows) const;

    // ---- 6. 출고 처리 (PRD.md 7.6) ----

    // Shows the CONFIRMED-only order list (already filtered/numbered by the
    // controller).
    void ShowConfirmedOrderList(const std::vector<ConfirmedOrderRow>& rows) const;

    // Shown when there are currently no CONFIRMED orders to ship.
    void ShowNoConfirmedOrders() const;

    // Shows the detail of the order about to be shipped, before asking for
    // the ship/cancel confirmation.
    void ShowShippingConfirmation(const ConfirmedOrderRow& row) const;

    // Shows the result after RELEASE-transitioning an order and deducting
    // `claimedQuantity` from the sample's physical stock (PRD.md 7.6, 12장
    // #4).
    void ShowShippingResult(int orderId, int claimedQuantity) const;

    void ShowShippingCancelled() const;
};

} // namespace sos::view
