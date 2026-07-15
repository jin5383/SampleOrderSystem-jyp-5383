#include "ConsoleView.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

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

bool ConsoleView::ReadInt(const std::string& prompt, int& outValue) const {
    std::cout << prompt;
    int value = 0;
    if (!(std::cin >> value)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return false;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    outValue = value;
    return true;
}

std::string ConsoleView::ReadNonEmptyLine(const std::string& prompt) const {
    std::string line;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, line);
        if (!line.empty()) {
            return line;
        }
        ShowError("빈 값은 입력할 수 없습니다. 다시 입력해 주세요.");
    }
}

bool ConsoleView::ReadYesNo(const std::string& prompt) const {
    std::string line;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, line);
        if (!line.empty() && (line[0] == 'Y' || line[0] == 'y')) {
            return true;
        }
        if (!line.empty() && (line[0] == 'N' || line[0] == 'n')) {
            return false;
        }
        ShowError("Y 또는 N을 입력해 주세요.");
    }
}

std::string ConsoleView::FormatSampleDisplayId(int sampleId) const {
    std::ostringstream stream;
    stream << "S-" << std::setw(3) << std::setfill('0') << sampleId;
    return stream.str();
}

std::string ConsoleView::FormatOrderNumber(const std::string& yyyymmdd, int orderId) const {
    std::ostringstream stream;
    stream << "ORD-" << yyyymmdd << "-" << std::setw(4) << std::setfill('0') << orderId;
    return stream.str();
}

void ConsoleView::ShowOrderIntakeConfirmation(const OrderConfirmationInfo& info) const {
    std::cout << "----------------------------------------\n";
    std::cout << "입력 내용 확인\n";
    std::cout << "시료    " << info.sampleName << "  (" << FormatSampleDisplayId(info.sampleId) << ")\n";
    std::cout << "고객    " << info.customerName << "\n";
    std::cout << "수량    " << info.quantity << " ea\n\n";
}

void ConsoleView::ShowOrderCreated(const std::string& orderNumber) const {
    std::cout << "----------------------------------------\n";
    std::cout << "예약 접수 완료.\n\n";
    std::cout << "주문번호   " << orderNumber << "\n";
    std::cout << "현재 상태  RESERVED\n\n";
    std::cout << "※ 재고 확인은 [3] 승인 메뉴에서 직접 진행하세요.\n";
}

void ConsoleView::ShowOrderCancelled() const {
    std::cout << "예약 접수를 취소했습니다.\n";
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
