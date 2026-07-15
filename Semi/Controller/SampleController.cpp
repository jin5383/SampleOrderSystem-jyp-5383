#include "SampleController.h"

#include <string>
#include <vector>

namespace sos::controller {

SampleController::SampleController(sos::model::DataStore& dataStore, sos::view::ConsoleView& view)
    : dataStore_(dataStore), view_(view) {}

void SampleController::Run() {
    bool inSampleMenu = true;
    while (inSampleMenu) {
        view_.ClearScreen();
        view_.PrintHeader("1. 시료 관리");
        view_.ShowSampleMenu();
        int choice = view_.ReadMenuChoice();

        switch (choice) {
            case 1:
                HandleRegister();
                break;
            case 2:
                HandleList();
                break;
            case 3:
                HandleSearch();
                break;
            case 0:
                inSampleMenu = false;
                break;
            default:
                view_.ShowError("정의되지 않은 메뉴 번호입니다. 다시 입력해 주세요.");
                view_.WaitForEnter();
                break;
        }
    }
}

void SampleController::HandleRegister() {
    view_.ClearScreen();
    view_.PrintHeader("1-1. 시료 등록");

    sos::view::SampleRegistrationInput input = view_.ReadSampleRegistrationInput();
    if (input.name.empty()) {
        // Input stream closed/failed before a valid name was entered
        // (see ConsoleView::ReadSampleRegistrationInput EOF guard); abort
        // registration instead of adding a nameless sample.
        view_.ShowError("시료 등록이 취소되었습니다.");
        view_.WaitForEnter();
        return;
    }

    sos::model::Sample sample = dataStore_.AddSample(input.name, input.avgProductionTime, input.yield);

    view_.ShowSampleRegistered(sample);
    view_.WaitForEnter();
}

void SampleController::HandleList() {
    view_.ClearScreen();
    view_.PrintHeader("1-2. 시료 조회");

    view_.ShowSampleList(dataStore_.GetAllSamples());
    view_.WaitForEnter();
}

void SampleController::HandleSearch() {
    view_.ClearScreen();
    view_.PrintHeader("1-3. 시료 검색");

    std::string keyword = view_.ReadSearchKeyword();
    std::vector<sos::model::Sample> results = dataStore_.FindSamplesByName(keyword);

    view_.ShowSampleList(results);
    view_.WaitForEnter();
}

} // namespace sos::controller
