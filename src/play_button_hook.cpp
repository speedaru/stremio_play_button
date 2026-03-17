#include "includes.h"
#include "play_button_hook.h"


bool HookLibMpv() {
    LOG_D("getting libmpv-2.dll handle\n");
    
    // HMODULE hMpv = GetModuleHandleA("libmpv-2.dll");
    // while (!hMpv) {
    //     LOG_D("failed to get libmpv-2.dll, trying again\n");
    //     hMpv = GetModuleHandleA("libmpv-2.dll");
    //     std::this_thread::sleep_for(std::chrono::milliseconds(1));
    // }
    //
    // g_mpv_command_string = reinterpret_cast<mpv_command_string_t>(GetProcAddress(hMpv, "mpv_command_string"));
    // if (!g_mpv_command_string) {
    //     LOG_E("failed to find mpv_command_string\n");
    //     return false;
    // }

    // if (!hook64::TrampolineInit("libmpv-2.dll", "mpv_create", (void*)HookedMpvCreate, 6, &g_mpv_create_hook)) {
    //     LOG_E("failed to hook libmpv-2.dll\n");
    //     return false;
    // }
    if (!hook64::TrampolineInit("libmpv-2.dll", "mpv_command_string", (void*)HookedMpvCommandString, 17, &g_mpv_command_string_hook)) {
        LOG_E("failed to hook libmpv-2.dll\n");
        return false;
    }

    // hook64::TrampolineHook(&g_mpv_create_hook);
    hook64::TrampolineHook(&g_mpv_command_string_hook);

    LOG_D("hooked libmpv-2.dll\n");
    return true;
}

void UnhookLibMpv() {
    // hook64::TrampolineUnhookAndFree(&g_mpv_create_hook);
    hook64::TrampolineUnhookAndFree(&g_mpv_command_string_hook);
}

void SendPlay() {
    // mpv_command_string_t mpv_command_string = reinterpret_cast<mpv_command_string_t>(g_mpv_command_string);
    mpv_command_string_t mpv_command_string = reinterpret_cast<mpv_command_string_t>(g_mpv_command_string_hook.trampoline);
    if (g_mpv_context != 0 && mpv_command_string != 0) {
        mpv_command_string(g_mpv_context, "cycle pause");
        LOG_D("sent mpv command !\n");
    }
}

// int64_t HookedMpvCreate() {
//     LOG_D("in hooked function, trampoline: 0x%p\n", g_mpv_create_hook.trampoline);
//     mpv_create_t original_mpv_create = reinterpret_cast<mpv_create_t>(g_mpv_create_hook.trampoline);
//     int64_t context = original_mpv_create();
//     LOG_D("context: 0x%p\n", context);
//     g_mpv_context = context;
//
//     LOG_D("intercepted mpv create !! mpv context: 0x%llX\n", context);
//
//     return context;
// }

int64_t __fastcall HookedMpvCommandString(int64_t context, const char* command) {
    g_mpv_context = context;
    LOG_D("intercepted mpv_command_string, context: 0x%llX\n", g_mpv_context);

    mpv_command_string_t original_mpv_command_string = reinterpret_cast<mpv_command_string_t>(g_mpv_command_string_hook.trampoline);
    return original_mpv_command_string(context, command);
}
