#include "OrderController.h"

#include "../Model/DateTimeUtils.h"
#include "../Model/Order.h"
#include "../Model/Sample.h"

namespace sos::controller {

OrderController::OrderController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view)
    : dataStore_(dataStore), view_(view) {}

const sos::model::Sample* OrderController::PromptForExistingSample() {
    while (true) {
        int sampleId = 0;
        if (!view_.ReadInt("시료 ID > ", sampleId)) {
            if (view_.IsInputClosed()) {
                return nullptr; // stdin closed: treat as user cancel.
            }
            view_.ShowError("숫자를 입력해 주세요.");
            continue;
        }
        if (sampleId == 0) {
            return nullptr; // user cancels
        }
        const sos::model::Sample* sample = dataStore_.FindSample(sampleId);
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
