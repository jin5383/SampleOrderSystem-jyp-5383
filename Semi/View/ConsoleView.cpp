#include "ConsoleView.h"

#include <iostream>
#include <limits>

#ifdef _WIN32
#include <cstdlib>
#endif

namespace sos::view {

void ConsoleView::ClearScreen() const {
#ifdef _WIN32
    std::system("cls");
#else
    std::system("clear");
#endif
}

void ConsoleView::PrintHeader(const std::string& menuName) const {
    std::cout << "========================================\n";
    std::cout << menuName << "\n";
    std::cout << "========================================\n";
}

void ConsoleView::ShowMainMenu(const MainMenuSummary& summary) const {
    PrintHeader("SampleOrderSystem - 메인 메뉴");
    std::cout << "현재 일시   : " << summary.currentDateTime << "\n";
    std::cout << "등록 시료   : " << summary.sampleTypeCount << " 종\n";
    std::cout << "총 재고     : " << summary.totalStock << " ea\n";
    std::cout << "전체 주문   : " << summary.totalOrderCount << " 건\n";
    std::cout << "생산라인    : " << summary.producingQueueCount << " 건 대기\n";
    std::cout << "----------------------------------------\n";
    std::cout << "1. 시료 관리\n";
    std::cout << "2. 시료 주문\n";
    std::cout << "3. 주문 승인/거절\n";
    std::cout << "4. 모니터링\n";
    std::cout << "5. 생산라인 조회\n";
    std::cout << "6. 출고 처리\n";
    std::cout << "0. 종료\n";
    std::cout << "----------------------------------------\n";
    std::cout << "메뉴 번호를 입력하세요: ";
}

int ConsoleView::ReadMenuChoice() const {
    int choice = 0;
    if (!(std::cin >> choice)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return -1;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return choice;
}

int ConsoleView::ReadChoice(const std::string& prompt) const {
    std::cout << prompt;
    return ReadMenuChoice();
}

void ConsoleView::ShowNotImplemented(const std::string& menuName) const {
    std::cout << "[" << menuName << "] 기능은 아직 구현 예정입니다.\n";
}

void ConsoleView::ShowMessage(const std::string& message) const {
    std::cout << message << "\n";
}

void ConsoleView::ShowError(const std::string& message) const {
    std::cout << "[오류] " << message << "\n";
}

void ConsoleView::WaitForEnter() const {
    std::cout << "\n계속하려면 Enter 키를 누르세요...";
    std::cin.get();
}

void ConsoleView::ShowReservedOrderList(const std::vector<ReservedOrderRow>& rows) const {
    std::cout << "[접수된 주문 목록] (RESERVED, 수량 단위: ea)\n";
    std::cout << "----------------------------------------\n";
    for (const ReservedOrderRow& row : rows) {
        std::cout << row.listNumber << ". 주문ID " << row.orderId
                   << " | 시료: " << row.sampleName << " (재고 " << row.sampleStock << " ea)"
                   << " | 고객: " << row.customerName
                   << " | 주문수량: " << row.quantity << " ea\n";
    }
    std::cout << "----------------------------------------\n";
}

void ConsoleView::ShowNoReservedOrders() const {
    std::cout << "접수된 주문(RESERVED)이 없습니다.\n";
}

void ConsoleView::ShowApprovalMenu(const ReservedOrderRow& row) const {
    std::cout << "----------------------------------------\n";
    std::cout << "주문ID " << row.orderId << " | 시료: " << row.sampleName
               << " | 고객: " << row.customerName
               << " | 주문수량: " << row.quantity << " ea\n";
    std::cout << "1. 승인\n";
    std::cout << "2. 거절\n";
    std::cout << "0. 취소\n";
}

void ConsoleView::ShowApprovalResultConfirmed(int orderId) const {
    std::cout << "주문ID " << orderId << " 승인 완료: 재고가 충분하여 즉시 CONFIRMED로 전환되었습니다.\n";
}

void ConsoleView::ShowApprovalResultProducing(int orderId, int shortage, int producedQuantity) const {
    std::cout << "주문ID " << orderId << " 승인 완료: 가용 재고가 부족하여 PRODUCING으로 전환되었습니다.\n";
    std::cout << "  부족분: " << shortage << " ea, 생산 큐 등록 실생산량: " << producedQuantity << " ea\n";
}

void ConsoleView::ShowRejectionResult(int orderId) const {
    std::cout << "주문ID " << orderId << " 거절 완료: REJECTED로 전환되었습니다.\n";
}

} // namespace sos::view
