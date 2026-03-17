#include "includes.h"
#include "main.h"

#include "play_button_hook.h"

#ifdef DEBUG
static FILE* s_conOut = nullptr;
static FILE* s_conErr = nullptr;
#endif

static HHOOK hKeyboardHook = NULL;


BOOL WINAPI DllMain(HINSTANCE hInstance, DWORD dwReason, LPVOID lpReserved) {
    switch (dwReason) {
    case DLL_PROCESS_ATTACH:
        AttachConsoleIfDebug();
        CreateThread(nullptr, NULL, (LPTHREAD_START_ROUTINE)Main, hInstance, NULL, nullptr);
        break;
    case DLL_PROCESS_DETACH:
        printf("dll detach\n");
        FreeConsoleIfDebug();
        break;
    }

    return TRUE;
}

extern "C" __declspec(dllexport) void InitializeHook() {
    // This doesn't even need to do anything. 
    // Its mere existence creates the Export Table.
}


void AttachConsoleIfDebug() {
#ifdef DEBUG
    AllocConsole();
    freopen_s(&s_conOut, "CONOUT$", "w", stdout);
    freopen_s(&s_conErr, "CONERR$", "w", stderr);
#endif
}

void FreeConsoleIfDebug() {
#ifdef DEBUG
        fclose(s_conErr);
        fclose(s_conOut);
        FreeConsole();
#endif
}

LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode == HC_ACTION) {
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            KBDLLHOOKSTRUCT* pKey = (KBDLLHOOKSTRUCT*)lParam;
            
            // LOG_D("pressed %d\n", pKey->vkCode);
            // // exit dll
            // if (pKey->vkCode == VK_DELETE) {
            //     exitDll = true;
            //     LOG_D("seted exit dll to true\n");
            // }

            if (pKey->vkCode == VK_PAUSE || pKey->vkCode == VK_PLAY || pKey->vkCode == VK_MEDIA_PLAY_PAUSE) {
                LOG_D("Media Play/Pause detected!\n");
                SendPlay();
                return 1; // swallow key so other apps don't react
            }
        }
    }
    return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

void HandleInput() {
    // standard windows hook dispatch
    MSG msg;
    if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

void Main(HINSTANCE hInstance) {
    // logging::LoggerInit("dll_logs.txt");

    // create windows keyboard hook
    hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, hInstance, 0);

    LOG_D("loaded\n");
    HookLibMpv();

    // main loop
    while (true) {
        HandleInput();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    printf("unhooking\n");
    if (hKeyboardHook) {
        UnhookWindowsHookEx(hKeyboardHook);
        hKeyboardHook = nullptr;
    }

    UnhookLibMpv();
    // logging::LoggerShutdown();
    FreeLibraryAndExitThread(hInstance, 0);
}
