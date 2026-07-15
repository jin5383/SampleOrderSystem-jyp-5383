#include "AppController.h"

#include <string>
#include <vector>

#include "../Model/DateTimeUtils.h"
#include "../Model/Order.h"
#include "../Model/ProductionQueueItem.h"
#include "../Model/ProductionScheduler.h"
#include "../Model/Sample.h"
#include "../Model/StockUtils.h"
#include "MonitoringController.h"
#include "OrderController.h"
#include "ProductionLineController.h"
#include "SampleController.h"
#include "ShippingController.h"

namespace sos::controller {

AppController::AppController() : dataFilePath_(sos::model::kDefaultDataFilePath) {
    dataStore_.Load(dataFilePath_);
    // Catch up the FIFO production queue for time elapsed while the program
    // was not running (PRD.md 7.5 재실행 규칙).
    sos::model::AdvanceProductionQueue(dataStore_);
}

sos::view::MainMenuSummary AppController::BuildMainMenuSummary() const {
    sos::view::MainMenuSummary summary;
    summary.currentDateTime =
        sos::model::FormatLocalTime(sos::model::CurrentLocalTime(), "%Y-%m-%d %H:%M:%S");

    const auto& samples = dataStore_.GetAllSamples();
    summary.sampleTypeCount = static_cast<int>(samples.size());
    for (const auto& sample : samples) {
        summary.totalStock += sample.stock;
    }

    const auto& orders = dataStore_.GetAllOrders();
    summary.totalOrderCount = static_cast<int>(orders.size());

    for (const auto& order : orders) {
        if (order.status == sos::model::OrderStatus::PRODUCING) {
            ++summary.producingQueueCount;
        }
    }

    return summary;
}

void AppController::ShowMainMenuAndSummary() {
    // Re-sync the FIFO production queue to "now" before computing the
    // summary (same catch-up rule as PRD.md 7.5), so "생산라인 N건 대기" and
    // the CONFIRMED/PRODUCING split reflect completions that finished while
    // the user was on another screen, not just at process start.
    sos::model::AdvanceProductionQueue(dataStore_);
    view_.ClearScreen();
    view_.ShowMainMenu(BuildMainMenuSummary());
}

void AppController::HandleMenuSelection(int choice) {
    switch (choice) {
        case 1: {
            SampleController sampleController(dataStore_, view_);
            sampleController.Run();
            break;
        }
        case 2: {
            view_.ClearScreen();
            view_.PrintHeader("2. 시료 주문");
            OrderController orderController(dataStore_, view_);
            orderController.CreateOrder();
            view_.WaitForEnter();
            break;
        }
        case 3:
            HandleOrderApproval();
            break;
        case 4: {
            MonitoringController monitoringController(dataStore_, view_);
            monitoringController.Run();
            break;
        }
        case 5: {
            view_.ClearScreen();
            view_.PrintHeader("5. 생산라인 조회");
            ProductionLineController productionLineController(dataStore_, view_);
            productionLineController.Show();
            view_.WaitForEnter();
            break;
        }
        case 6: {
            ShippingController shippingController(dataStore_, view_);
            shippingController.Run();
            break;
        }
        case 0:
            dataStore_.Save(dataFilePath_);
            running_ = false;
            break;
        default:
            view_.ShowError("정의되지 않은 메뉴 번호입니다. 다시 입력해 주세요.");
            view_.WaitForEnter();
            break;
    }
}

void AppController::HandleOrderApproval() {
    while (true) {
        // Re-sync the production queue first (PRD.md 7.5), so the 가용 재고
        // used below to decide CONFIRMED vs. PRODUCING (PRD.md 7.3.1) always
        // reflects stock already returned by completed production, not a
        // stale Sample::stock left over from before this screen was opened.
        sos::model::AdvanceProductionQueue(dataStore_);

        view_.ClearScreen();
        view_.PrintHeader("3. 주문 승인/거절");

        std::vector<sos::view::ReservedOrderRow> rows;
        int nextListNumber = 1;
        for (const sos::model::Order& order : dataStore_.GetAllOrders()) {
            if (order.status != sos::model::OrderStatus::RESERVED) {
                continue;
            }
            const sos::model::Sample* sample = dataStore_.FindSample(order.sampleId);

            sos::view::ReservedOrderRow row;
            row.listNumber = nextListNumber++;
            row.orderId = order.id;
            row.orderNumber = FormatOrderNumber(order.id);
            row.sampleName = (sample != nullptr) ? sample->name : "(알 수 없는 시료)";
            row.sampleStock = (sample != nullptr) ? sample->stock : 0;
            row.customerName = order.customerName;
            row.quantity = order.quantity;
            rows.push_back(row);
        }

        if (rows.empty()) {
            view_.ShowNoReservedOrders();
            view_.WaitForEnter();
            return;
        }

        view_.ShowReservedOrderList(rows);
        int selection = view_.ReadChoice("처리할 주문 번호를 선택하세요 (0: 이전 메뉴로): ");
        if (selection == -1 && view_.IsInputClosed()) {
            // stdin closed: stop re-prompting and let the caller unwind back
            // to Run(), which will save and shut down.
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

        const sos::view::ReservedOrderRow& selectedRow = rows[selection - 1];
        sos::model::Order* order = dataStore_.FindOrder(selectedRow.orderId);
        if (order == nullptr || order->status != sos::model::OrderStatus::RESERVED) {
            // Should not normally happen within a single console session
            // (PRD.md 10장 #2: 단일 세션 전제), but guards against a stale
            // row if this ever changes.
            view_.ShowError("이미 처리된 주문입니다.");
            view_.WaitForEnter();
            continue;
        }

        view_.ShowApprovalMenu(selectedRow, BuildApprovalPreview(*order));
        int actionChoice = view_.ReadChoice("선택 (1: 승인, 2: 거절, 0: 취소): ");

        if (actionChoice == -1 && view_.IsInputClosed()) {
            return;
        }
        if (actionChoice == 0) {
            continue;
        }
        if (actionChoice == 1) {
            ApproveOrder(*order);
        } else if (actionChoice == 2) {
            order->status = sos::model::OrderStatus::REJECTED;
            dataStore_.UpdateOrder(*order);
            view_.ShowRejectionResult(FormatOrderNumber(order->id));
        } else {
            view_.ShowError("올바른 번호를 입력해 주세요.");
        }
        view_.WaitForEnter();
    }
}

sos::view::ApprovalPreview AppController::BuildApprovalPreview(const sos::model::Order& order) const {
    sos::view::ApprovalPreview preview;
    const sos::model::Sample* sample = dataStore_.FindSample(order.sampleId);
    if (sample == nullptr) {
        return preview;
    }

    // PRD.md 7.3.1: use "가용 재고" (physical stock minus what other
    // CONFIRMED/PRODUCING orders for this sample already claim), not
    // Sample::stock directly, to decide CONFIRMED vs. PRODUCING.
    int availableStock = sos::model::ComputeAvailableStock(*sample, dataStore_.GetAllOrders());
    if (availableStock >= order.quantity) {
        return preview; // stockSufficient stays true (default).
    }

    preview.stockSufficient = false;
    preview.shortage = order.quantity - availableStock;
    preview.producedQuantity = sos::model::ComputeProducedQuantity(preview.shortage, sample->yield);
    preview.estimatedProductionMinutes = sample->avgProductionTime * preview.producedQuantity;
    return preview;
}

void AppController::ApproveOrder(sos::model::Order& order) {
    sos::model::Sample* sample = dataStore_.FindSample(order.sampleId);
    if (sample == nullptr) {
        view_.ShowError("주문에 연결된 시료를 찾을 수 없습니다.");
        return;
    }

    // PRD.md 7.3.1: use "가용 재고" (physical stock minus what other
    // CONFIRMED/PRODUCING orders for this sample already claim), not
    // Sample::stock directly, to decide CONFIRMED vs. PRODUCING.
    int availableStock = sos::model::ComputeAvailableStock(*sample, dataStore_.GetAllOrders());

    if (availableStock >= order.quantity) {
        order.status = sos::model::OrderStatus::CONFIRMED;
        dataStore_.UpdateOrder(order);
        view_.ShowApprovalResultConfirmed(FormatOrderNumber(order.id));
        return;
    }

    int shortage = order.quantity - availableStock;
    int producedQuantity = sos::model::ComputeProducedQuantity(shortage, sample->yield);

    order.status = sos::model::OrderStatus::PRODUCING;
    dataStore_.UpdateOrder(order);

    // Interface contract with feat-production-line (PRD.md 5.5/7.5): this
    // controller only appends a WAITING queue item with orderId/sampleId/
    // producedQuantity filled in; it does not set startTime/endTime or
    // advance status to IN_PROGRESS/DONE, nor does it transition the order
    // back to CONFIRMED on completion. That FIFO progression is entirely
    // feat-production-line's responsibility.
    sos::model::ProductionQueueItem queueItem;
    queueItem.orderId = order.id;
    queueItem.sampleId = sample->id;
    queueItem.producedQuantity = producedQuantity;
    queueItem.status = sos::model::ProductionQueueStatus::WAITING;
    dataStore_.AddProductionQueueItem(queueItem);

    view_.ShowApprovalResultProducing(FormatOrderNumber(order.id), shortage, producedQuantity);
}

std::string AppController::FormatOrderNumber(int orderId) const {
    return view_.FormatOrderNumber(sos::model::FormatLocalTime(sos::model::CurrentLocalTime(), "%Y%m%d"),
                                    orderId);
}

void AppController::Run() {
    while (running_) {
        ShowMainMenuAndSummary();
        int choice = view_.ReadMenuChoice();
        if (choice == -1) {
            if (view_.IsInputClosed()) {
                // stdin closed (e.g. piped input exhausted): stop re-prompting
                // forever and shut down the same way "0. 종료" would.
                dataStore_.Save(dataFilePath_);
                running_ = false;
                break;
            }
            view_.ShowError("숫자를 입력해 주세요.");
            view_.WaitForEnter();
            continue;
        }
        HandleMenuSelection(choice);
    }
}

} // namespace sos::controller
