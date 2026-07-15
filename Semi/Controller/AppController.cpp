#include "AppController.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "../Model/Order.h"
#include "OrderController.h"

namespace sos::controller {

namespace {

std::string FormatCurrentDateTime() {
    std::time_t now = std::time(nullptr);
    std::tm localTime{};
#ifdef _WIN32
    localtime_s(&localTime, &now);
#else
    localtime_r(&now, &localTime);
#endif
    std::ostringstream stream;
    stream << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");
    return stream.str();
}

} // namespace

AppController::AppController() : dataFilePath_(sos::model::kDefaultDataFilePath) {
    dataStore_.Load(dataFilePath_);
}

sos::view::MainMenuSummary AppController::BuildMainMenuSummary() const {
    sos::view::MainMenuSummary summary;
    summary.currentDateTime = FormatCurrentDateTime();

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
    view_.ClearScreen();
    view_.ShowMainMenu(BuildMainMenuSummary());
}

void AppController::HandleMenuSelection(int choice) {
    switch (choice) {
        case 1:
            view_.ClearScreen();
            view_.PrintHeader("1. 시료 관리");
            view_.ShowNotImplemented("시료 관리");
            view_.WaitForEnter();
            break;
        case 2: {
            view_.ClearScreen();
            view_.PrintHeader("2. 시료 주문");
            OrderController orderController(dataStore_, view_);
            orderController.CreateOrder();
            view_.WaitForEnter();
            break;
        }
        case 3:
            view_.ClearScreen();
            view_.PrintHeader("3. 주문 승인/거절");
            view_.ShowNotImplemented("주문 승인/거절");
            view_.WaitForEnter();
            break;
        case 4:
            view_.ClearScreen();
            view_.PrintHeader("4. 모니터링");
            view_.ShowNotImplemented("모니터링");
            view_.WaitForEnter();
            break;
        case 5:
            view_.ClearScreen();
            view_.PrintHeader("5. 생산라인 조회");
            view_.ShowNotImplemented("생산라인 조회");
            view_.WaitForEnter();
            break;
        case 6:
            view_.ClearScreen();
            view_.PrintHeader("6. 출고 처리");
            view_.ShowNotImplemented("출고 처리");
            view_.WaitForEnter();
            break;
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

void AppController::Run() {
    while (running_) {
        ShowMainMenuAndSummary();
        int choice = view_.ReadMenuChoice();
        if (choice == -1) {
            view_.ShowError("숫자를 입력해 주세요.");
            view_.WaitForEnter();
            continue;
        }
        HandleMenuSelection(choice);
    }
}

} // namespace sos::controller
