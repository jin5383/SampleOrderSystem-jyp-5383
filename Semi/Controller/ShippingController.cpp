#include "ShippingController.h"

#include <vector>

#include "../Model/Order.h"
#include "../Model/ProductionScheduler.h"
#include "../Model/Sample.h"
#include "../Model/StockUtils.h"

namespace sos::controller {

ShippingController::ShippingController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view)
    : dataStore_(dataStore), view_(view) {}

void ShippingController::Run() {
    while (true) {
        // Re-sync the production queue first (PRD.md 7.5), so the 재고
        // shown/claimed here reflects any production completed while the
        // user was on another screen.
        sos::model::AdvanceProductionQueue(dataStore_);

        view_.ClearScreen();
        view_.PrintHeader("6. 출고 처리");

        std::vector<sos::view::ConfirmedOrderRow> rows;
        int nextListNumber = 1;
        for (const sos::model::Order& order : dataStore_.GetAllOrders()) {
            if (order.status != sos::model::OrderStatus::CONFIRMED) {
                continue;
            }
            const sos::model::Sample* sample = dataStore_.FindSample(order.sampleId);

            sos::view::ConfirmedOrderRow row;
            row.listNumber = nextListNumber++;
            row.orderId = order.id;
            row.sampleName = (sample != nullptr) ? sample->name : "(알 수 없는 시료)";
            row.sampleStock = (sample != nullptr) ? sample->stock : 0;
            row.customerName = order.customerName;
            row.quantity = order.quantity;
            rows.push_back(row);
        }

        if (rows.empty()) {
            view_.ShowNoConfirmedOrders();
            view_.WaitForEnter();
            return;
        }

        view_.ShowConfirmedOrderList(rows);
        int selection = view_.ReadChoice("출고 처리할 주문 번호를 선택하세요 (0: 이전 메뉴로): ");
        if (selection == -1 && view_.IsInputClosed()) {
            // stdin closed: stop re-prompting and unwind back to Run()'s
            // caller instead of looping forever.
            return;
        }
        if (selection == 0) {
            return;
        }
        if (selection < 1 || selection > static_cast<int>(rows.size())) {
            view_.ShowError("올바른 번호를 입력해 주세요.");
            view_.WaitForEnter();
            continue;
        }

        const sos::view::ConfirmedOrderRow& selectedRow = rows[selection - 1];
        sos::model::Order* order = dataStore_.FindOrder(selectedRow.orderId);
        if (order == nullptr || order->status != sos::model::OrderStatus::CONFIRMED) {
            // Should not normally happen within a single console session
            // (PRD.md 10장 #2: 단일 세션 전제), but guards against a stale
            // row if this ever changes.
            view_.ShowError("이미 처리된 주문입니다.");
            view_.WaitForEnter();
            continue;
        }

        view_.ShowShippingConfirmation(selectedRow);
        int actionChoice = view_.ReadChoice("선택 (1: 출고 처리, 0: 취소): ");

        if (actionChoice == -1 && view_.IsInputClosed()) {
            return;
        }
        if (actionChoice == 1) {
            ShipOrder(*order);
        } else if (actionChoice == 0) {
            view_.ShowShippingCancelled();
        } else {
            view_.ShowError("올바른 번호를 입력해 주세요.");
        }
        view_.WaitForEnter();
    }
}

void ShippingController::ShipOrder(sos::model::Order& order) {
    sos::model::Sample* sample = dataStore_.FindSample(order.sampleId);
    if (sample == nullptr) {
        view_.ShowError("주문에 연결된 시료를 찾을 수 없습니다.");
        return;
    }

    // PRD.md 7.6/12장 #4: physical stock is only decremented at RELEASE
    // time, by exactly what this order claimed in the same reservation
    // simulation used at approval time (PRD.md 7.3.1) — not the full order
    // quantity.
    int claimedQuantity = sos::model::ComputeClaimedQuantity(*sample, dataStore_.GetAllOrders(), order.id);

    sample->stock -= claimedQuantity;
    dataStore_.UpdateSample(*sample);

    order.status = sos::model::OrderStatus::RELEASE;
    dataStore_.UpdateOrder(order);

    view_.ShowShippingResult(order.id, claimedQuantity);
}

} // namespace sos::controller
