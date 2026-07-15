#include "OrderController.h"

#include <optional>
#include <string>

#include "../Model/DateTimeUtils.h"
#include "../Model/Order.h"
#include "../Model/Sample.h"

namespace sos::controller {

OrderController::OrderController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view)
    : dataStore_(dataStore), view_(view) {}

const sos::model::Sample* OrderController::PromptForExistingSample() {
    while (true) {
        std::string line = view_.ReadNonEmptyLine("시료 ID > ");
        if (line.empty()) {
            return nullptr; // stdin closed (ReadNonEmptyLine EOF guard): treat as user cancel.
        }
        if (line == "0") {
            return nullptr; // user cancels
        }
        // 시료 목록/조회 화면에 표시되는 "S-001" 형식 그대로 입력받는다
        // (ui-examples.md 3장, ConsoleView::FormatSampleDisplayId와 대칭).
        std::optional<int> sampleId = view_.ParseSampleDisplayId(line);
        if (!sampleId.has_value()) {
            view_.ShowError("시료 ID 형식이 올바르지 않습니다. (예: S-001)");
            continue;
        }
        const sos::model::Sample* sample = dataStore_.FindSample(*sampleId);
        if (sample == nullptr) {
            view_.ShowError("존재하지 않는 시료 ID입니다. 다시 입력해 주세요.");
            continue;
        }
        return sample;
    }
}

int OrderController::PromptForQuantity() {
    while (true) {
        int quantity = 0;
        if (!view_.ReadInt("주문 수량 > ", quantity)) {
            if (view_.IsInputClosed()) {
                return 0; // stdin closed: caller treats this as a cancel.
            }
            view_.ShowError("숫자를 입력해 주세요.");
            continue;
        }
        if (quantity <= 0) {
            view_.ShowError("주문 수량은 1 이상이어야 합니다. 다시 입력해 주세요.");
            continue;
        }
        return quantity;
    }
}

void OrderController::CreateOrder() {
    const sos::model::Sample* sample = PromptForExistingSample();
    if (sample == nullptr) {
        view_.ShowOrderCancelled();
        return;
    }
    const int sampleId = sample->id;
    const std::string sampleName = sample->name;

    const std::string customerName = view_.ReadNonEmptyLine("고객명 > ");
    if (customerName.empty()) {
        // stdin closed before a customer name was entered
        // (ConsoleView::ReadNonEmptyLine EOF guard); cancel instead of
        // creating an order with no customer.
        view_.ShowOrderCancelled();
        return;
    }
    const int quantity = PromptForQuantity();
    if (quantity <= 0) {
        // stdin closed before a valid quantity was entered
        // (PromptForQuantity's EOF guard returns 0, which the validation
        // loop otherwise never produces); cancel instead of ordering 0 ea.
        view_.ShowOrderCancelled();
        return;
    }

    sos::view::OrderConfirmationInfo info;
    info.sampleId = sampleId;
    info.sampleName = sampleName;
    info.customerName = customerName;
    info.quantity = quantity;
    view_.ShowOrderIntakeConfirmation(info);

    if (!view_.ReadYesNo("[Y] 예약 접수   [N] 취소\n선택 > ")) {
        view_.ShowOrderCancelled();
        return;
    }

    // AddOrder always initializes status to RESERVED (DataStore contract,
    // PRD.md 7.2). No stock check/deduction happens here; that is
    // feat-order-approval's responsibility at approval time.
    sos::model::Order order = dataStore_.AddOrder(sampleId, customerName, quantity);

    const std::string orderNumber = view_.FormatOrderNumber(
        sos::model::FormatLocalTime(sos::model::CurrentLocalTime(), "%Y%m%d"), order.id);
    view_.ShowOrderCreated(orderNumber);
}

} // namespace sos::controller
