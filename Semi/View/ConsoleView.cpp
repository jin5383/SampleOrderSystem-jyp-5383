#include "ConsoleView.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

#ifdef _WIN32
#include <cstdlib>
#endif

namespace sos::view {

namespace {

// Approximates the terminal display width of `text` (UTF-8), treating each
// Hangul/CJK codepoint (encoded as 3+ bytes in UTF-8) as occupying 2 terminal
// columns and everything else as 1. std::setw() counts *bytes*, not display
// columns, so it misaligns as soon as a column mixes Korean and ASCII/numeric
// text of different lengths (e.g. sample/customer names next to "ID", "재고").
size_t DisplayWidth(const std::string& text) {
    size_t width = 0;
    for (size_t i = 0; i < text.size();) {
        const unsigned char first = static_cast<unsigned char>(text[i]);
        size_t charBytes = 1;
        if ((first & 0x80) == 0x00) {
            charBytes = 1;
        } else if ((first & 0xE0) == 0xC0) {
            charBytes = 2;
        } else if ((first & 0xF0) == 0xE0) {
            charBytes = 3;
        } else if ((first & 0xF8) == 0xF0) {
            charBytes = 4;
        }
        width += (charBytes >= 3) ? 2 : 1;
        i += charBytes;
    }
    return width;
}

// Right-pads `text` with spaces so its display width (see DisplayWidth)
// reaches `targetWidth`, always leaving at least one separating space. Used
// instead of std::setw() for any column that can contain Korean text, so a
// long sample/customer name doesn't collapse the gap before the next column.
std::string PadToDisplayWidth(const std::string& text, size_t targetWidth) {
    const size_t width = DisplayWidth(text);
    std::string result = text;
    result.append(width < targetWidth ? targetWidth - width : 1, ' ');
    return result;
}

} // namespace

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
    // Reject trailing non-whitespace garbage after the number (e.g. "5abc"),
    // matching ReadInt's rule (PRD.md 6장 "숫자가 아닌 값" 재입력 규칙). EOF
    // right after the digits is still a valid terminator, not garbage.
    const int next = std::cin.peek();
    if (next != EOF && next != '\n' && !std::isspace(next)) {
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

bool ConsoleView::IsInputClosed() const {
    return std::cin.eof();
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
    // Reject trailing non-whitespace garbage after the number (e.g. "5abc")
    // instead of silently truncating it, per PRD.md 6장 "숫자가 아닌 값" 재입력
    // 규칙. EOF right after the digits (no trailing newline) is still a
    // valid terminator, not garbage.
    const int next = std::cin.peek();
    if (next != EOF && next != '\n' && !std::isspace(next)) {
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
        if (!std::getline(std::cin, line)) {
            // stdin closed: stop retrying forever and hand back whatever
            // (possibly empty) line we have; the caller is expected to
            // treat an empty result the same as an explicit cancel.
            return line;
        }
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
        if (!std::getline(std::cin, line)) {
            // stdin closed: default to "N" (cancel) instead of retrying
            // forever.
            return false;
        }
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

std::optional<int> ConsoleView::ParseSampleDisplayId(const std::string& input) const {
    size_t begin = input.find_first_not_of(" \t");
    if (begin == std::string::npos) {
        return std::nullopt;
    }
    size_t end = input.find_last_not_of(" \t");
    std::string trimmed = input.substr(begin, end - begin + 1);

    if (trimmed.size() < 3 || (trimmed[0] != 'S' && trimmed[0] != 's') || trimmed[1] != '-') {
        return std::nullopt;
    }
    const std::string digits = trimmed.substr(2);
    if (digits.empty() ||
        !std::all_of(digits.begin(), digits.end(), [](unsigned char c) { return std::isdigit(c); })) {
        return std::nullopt;
    }
    try {
        return std::stoi(digits);
    } catch (const std::exception&) {
        return std::nullopt;
    }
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
        std::cout << row.listNumber << ". 주문번호 " << row.orderNumber
                   << " | 시료: " << row.sampleName << " (재고 " << row.sampleStock << " ea)"
                   << " | 고객: " << row.customerName
                   << " | 주문수량: " << row.quantity << " ea\n";
    }
    std::cout << "----------------------------------------\n";
}

void ConsoleView::ShowNoReservedOrders() const {
    std::cout << "접수된 주문(RESERVED)이 없습니다.\n";
}

void ConsoleView::ShowApprovalMenu(const ReservedOrderRow& row, const ApprovalPreview& preview) const {
    std::cout << "----------------------------------------\n";
    std::cout << "주문번호 " << row.orderNumber << " | 시료: " << row.sampleName
               << " | 고객: " << row.customerName
               << " | 주문수량: " << row.quantity << " ea\n";
    if (preview.stockSufficient) {
        std::cout << "  가용 재고 충분: 승인 시 즉시 CONFIRMED로 전환됩니다.\n";
    } else {
        std::cout << "  가용 재고 부족: 추가 생산 필요 " << preview.shortage << " ea"
                   << " (생산 큐 등록 실생산량 " << preview.producedQuantity << " ea)"
                   << ", 예상 생산시간 " << std::fixed << std::setprecision(1)
                   << preview.estimatedProductionMinutes << "분\n";
        std::cout.unsetf(std::ios::fixed);
        std::cout << "  승인 시 PRODUCING으로 전환되며 생산 완료 후 자동으로 CONFIRMED로 전환됩니다.\n";
    }
    std::cout << "1. 승인\n";
    std::cout << "2. 거절\n";
    std::cout << "0. 취소\n";
}

void ConsoleView::ShowApprovalResultConfirmed(const std::string& orderNumber) const {
    std::cout << "주문번호 " << orderNumber << " 승인 완료: 재고가 충분하여 즉시 CONFIRMED로 전환되었습니다.\n";
}

void ConsoleView::ShowApprovalResultProducing(const std::string& orderNumber, int shortage,
                                               int producedQuantity) const {
    std::cout << "주문번호 " << orderNumber << " 승인 완료: 가용 재고가 부족하여 PRODUCING으로 전환되었습니다.\n";
    std::cout << "  부족분: " << shortage << " ea, 생산 큐 등록 실생산량: " << producedQuantity << " ea\n";
}

void ConsoleView::ShowRejectionResult(const std::string& orderNumber) const {
    std::cout << "주문번호 " << orderNumber << " 거절 완료: REJECTED로 전환되었습니다.\n";
}

void ConsoleView::ShowSampleMenu() const {
    std::cout << "1. 시료 등록\n";
    std::cout << "2. 시료 조회\n";
    std::cout << "3. 시료 검색\n";
    std::cout << "0. 이전 메뉴로\n";
    std::cout << "----------------------------------------\n";
    std::cout << "메뉴 번호를 입력하세요: ";
}

SampleRegistrationInput ConsoleView::ReadSampleRegistrationInput() const {
    SampleRegistrationInput input;

    while (true) {
        std::cout << "시료 이름: ";
        if (!std::getline(std::cin, input.name)) {
            // stdin closed/failed (e.g. EOF): stop retrying instead of
            // looping forever, and return whatever defaults we have.
            return input;
        }
        if (!input.name.empty()) {
            break;
        }
        ShowError("시료 이름은 비워둘 수 없습니다. 다시 입력해 주세요.");
    }

    while (true) {
        std::cout << "평균 생산시간(분/ea): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return input;
        }
        std::istringstream stream(line);
        double value = 0.0;
        std::string trailing;
        if ((stream >> value) && value > 0.0 && !(stream >> trailing)) {
            input.avgProductionTime = value;
            break;
        }
        ShowError("평균 생산시간은 0보다 큰 숫자여야 합니다. 다시 입력해 주세요.");
    }

    while (true) {
        std::cout << "수율(0~1, 예: 0.9): ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return input;
        }
        std::istringstream stream(line);
        double value = 0.0;
        std::string trailing;
        if ((stream >> value) && value > 0.0 && value <= 1.0 && !(stream >> trailing)) {
            input.yield = value;
            break;
        }
        ShowError("수율은 0보다 크고 1 이하의 숫자여야 합니다. 다시 입력해 주세요.");
    }

    return input;
}

void ConsoleView::ShowSampleRegistered(const sos::model::Sample& sample) const {
    ShowMessage("시료가 등록되었습니다. (ID: " + FormatSampleDisplayId(sample.id) + ")");
}

void ConsoleView::ShowSampleList(const std::vector<sos::model::Sample>& samples) const {
    if (samples.empty()) {
        ShowMessage("등록된 시료가 없습니다.");
        return;
    }

    // 이름 컬럼 폭은 목록에 있는 가장 긴 이름 기준으로 동적으로 맞춘다(최소
    // 20칸): 고정 폭이면 짧은 이름은 낭비, 긴 이름은 다음 컬럼과 붙어버려
    // 줄 간격이 어긋난다.
    size_t nameColumnWidth = 20;
    for (const sos::model::Sample& sample : samples) {
        nameColumnWidth = std::max(nameColumnWidth, DisplayWidth(sample.name));
    }

    std::cout << "----------------------------------------\n";
    std::cout << "번호  ID       " << PadToDisplayWidth("이름", nameColumnWidth)
               << "평균생산시간      수율    재고\n";
    std::cout << "----------------------------------------\n";
    int index = 1;
    for (const sos::model::Sample& sample : samples) {
        std::ostringstream avgTimeStream;
        avgTimeStream << sample.avgProductionTime << " min/ea";

        std::cout << std::left << std::setw(6) << index
                   << std::setw(9) << FormatSampleDisplayId(sample.id)
                   << PadToDisplayWidth(sample.name, nameColumnWidth)
                   << std::setw(15) << avgTimeStream.str()
                   << std::setw(8) << sample.yield
                   << sample.stock << " ea\n";
        ++index;
    }
    std::cout << "----------------------------------------\n";
}

std::string ConsoleView::ReadSearchKeyword() const {
    std::cout << "검색할 시료 이름을 입력하세요: ";
    std::string keyword;
    std::getline(std::cin, keyword);
    return keyword;
}

void ConsoleView::ShowCurrentDateTime(const std::string& currentDateTime) const {
    std::cout << "현재 일시   : " << currentDateTime << "\n\n";
}

void ConsoleView::ShowOrderStatusCounts(const OrderStatusCounts& counts) const {
    const int totalCount = counts.reservedCount + counts.confirmedCount +
                            counts.producingCount + counts.releaseCount;

    std::cout << "[상태별 주문 건수] (REJECTED는 집계에서 제외)\n";
    std::cout << "----------------------------------------\n";
    std::cout << std::left << std::setw(14) << "RESERVED" << counts.reservedCount << " 건\n";
    std::cout << std::left << std::setw(14) << "CONFIRMED" << counts.confirmedCount << " 건\n";
    std::cout << std::left << std::setw(14) << "PRODUCING" << counts.producingCount << " 건\n";
    std::cout << std::left << std::setw(14) << "RELEASE" << counts.releaseCount << " 건\n";
    std::cout << "----------------------------------------\n";
    std::cout << std::left << std::setw(14) << "합계" << totalCount << " 건\n";
    std::cout << "----------------------------------------\n";
}

void ConsoleView::ShowSampleStockStatusList(const std::vector<SampleStockRow>& rows) const {
    std::cout << "\n[시료별 재고 현황] (수량 단위: ea)\n";
    if (rows.empty()) {
        ShowMessage("등록된 시료가 없습니다.");
        return;
    }

    // ShowSampleList와 동일하게, 이름 컬럼 폭을 가장 긴 이름 기준으로 맞춘다.
    size_t nameColumnWidth = 20;
    for (const SampleStockRow& row : rows) {
        nameColumnWidth = std::max(nameColumnWidth, DisplayWidth(row.sampleName));
    }

    std::cout << "----------------------------------------\n";
    std::cout << std::left << std::setw(9) << "ID" << PadToDisplayWidth("이름", nameColumnWidth)
               << std::right << std::setw(8) << "재고" << std::setw(10) << "수요"
               << "   상태\n";
    std::cout << "----------------------------------------\n";
    for (const SampleStockRow& row : rows) {
        std::cout << std::left << std::setw(9) << FormatSampleDisplayId(row.sampleId)
                   << PadToDisplayWidth(row.sampleName, nameColumnWidth)
                   << std::right << std::setw(8) << row.stock << std::setw(10) << row.demand
                   << "   " << row.stockStatus << "\n";
    }
    std::cout << "----------------------------------------\n";
}

void ConsoleView::ShowConfirmedOrderList(const std::vector<ConfirmedOrderRow>& rows) const {
    std::cout << "[출고 대기 주문 목록] (CONFIRMED, 수량 단위: ea)\n";
    std::cout << "----------------------------------------\n";
    for (const ConfirmedOrderRow& row : rows) {
        std::cout << row.listNumber << ". 주문ID " << row.orderId
                   << " | 시료: " << row.sampleName << " (재고 " << row.sampleStock << " ea)"
                   << " | 고객: " << row.customerName
                   << " | 주문수량: " << row.quantity << " ea\n";
    }
    std::cout << "----------------------------------------\n";
}

void ConsoleView::ShowNoConfirmedOrders() const {
    std::cout << "출고 대기 중인 주문(CONFIRMED)이 없습니다.\n";
}

void ConsoleView::ShowShippingConfirmation(const ConfirmedOrderRow& row) const {
    std::cout << "----------------------------------------\n";
    std::cout << "주문ID " << row.orderId << " | 시료: " << row.sampleName
               << " | 고객: " << row.customerName
               << " | 주문수량: " << row.quantity << " ea\n";
    std::cout << "1. 출고 처리\n";
    std::cout << "0. 취소\n";
}

void ConsoleView::ShowShippingResult(int orderId, int claimedQuantity) const {
    std::cout << "주문ID " << orderId << " 출고 완료: RELEASE로 전환되었습니다.\n";
    std::cout << "  재고 차감: " << claimedQuantity << " ea\n";
}

void ConsoleView::ShowShippingCancelled() const {
    std::cout << "출고 처리를 취소했습니다.\n";
}

void ConsoleView::ShowProductionInProgress(const ProductionInProgressInfo& info) const {
    std::cout << "[현재 생산 중]\n";
    std::cout << "----------------------------------------\n";
    std::cout << "주문ID " << info.orderId << " | 시료: " << info.sampleName
               << " | 실생산량: " << info.producedQuantity << " ea\n";

    const int barWidth = 20;
    const int filled = static_cast<int>(info.progressPercent / 100.0 * barWidth + 0.5);
    std::cout << "진행률: [";
    for (int i = 0; i < barWidth; ++i) {
        std::cout << (i < filled ? '#' : '-');
    }
    std::cout << "] " << std::fixed << std::setprecision(1) << info.progressPercent << " %\n";
    std::cout.unsetf(std::ios::fixed);
    std::cout << "----------------------------------------\n";
}

void ConsoleView::ShowProductionQueueEmpty() const {
    ShowMessage("생산 대기 중인 항목이 없습니다.");
}

void ConsoleView::ShowProductionWaitingList(const std::vector<ProductionWaitingRow>& rows) const {
    std::cout << "[대기 중인 주문 목록] (FIFO 순서)\n";
    std::cout << "----------------------------------------\n";
    if (rows.empty()) {
        std::cout << "대기 중인 주문이 없습니다.\n";
    } else {
        for (const ProductionWaitingRow& row : rows) {
            std::cout << row.listNumber << ". 주문ID " << row.orderId
                       << " | 시료: " << row.sampleName
                       << " | 실생산량: " << row.producedQuantity << " ea\n";
        }
    }
    std::cout << "----------------------------------------\n";
}

} // namespace sos::view
