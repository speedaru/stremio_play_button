#include "includes.h"
#include "hook.h"


typedef int64_t (*mpv_create_t)();
typedef int64_t (__fastcall* mpv_command_string_t)(int64_t context, const char *command);

// globals
// inline mpv_command_string_t g_mpv_command_string = nullptr;
// inline HookCtx g_mpv_create_hook{};
inline HookCtx g_mpv_command_string_hook{};
inline int64_t g_mpv_context{};


bool HookLibMpv();
void UnhookLibMpv();

void SendPlay();

// int64_t HookedMpvCreate();
int64_t __fastcall HookedMpvCommandString(int64_t context, const char* command);
