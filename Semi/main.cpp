#include "Controller/AppController.h"

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Source files are UTF-8 (compiled with /utf-8), but the Windows console
    // defaults to the system locale codepage (e.g. CP949) for both input and
    // output, which garbles the Korean text in ConsoleView. Switch both to
    // UTF-8 so std::cout/std::cin round-trip correctly.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    sos::controller::AppController app;
    app.Run();
    return 0;
}
