#include <memory>
#include <Windows.h>
#include <cstdint>


struct HookCtx {
	void* target; // function to hook
	void* detour; // our function
	void* trampoline; // stolen bytes + jump back to target
	size_t hookSize; // hook size in bytes
	bool hookEnabled{ false };
};

namespace hook64 {
    const uint8_t TRAMPOLINE_SHELL_CODE[] = {
		0xFF, 0x25, 0x00, 0x00, 0x00, 0x00, // jmp qword ptr [rip + 0]; (jump at address following this instruction)
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 // placeholder for jump back address
    };
    const size_t TRAMPOLINE_ADDR_OFFSET = 6;

	const uint8_t HOOK_SHELL_CODE[] = {
		0xE9, 0x00, 0x00, 0x00, 0x00, // jmp relative_addr;
	};
	const size_t HOOK_ADDR_OFFSET = 1;
    // const size_t MIN_HOOK_SIZE = sizeof(HOOK_SHELL_CODE);
    const size_t MIN_HOOK_SIZE = sizeof(TRAMPOLINE_SHELL_CODE);

	// create trampoline for trampoline hook (TrampolineHook() to enable the hook)
	bool TrampolineInit(void* target, void* detour, size_t hookSize, HookCtx* outCtx);

    // wrapper around normal TrampolineInit but finds module handle and export name
    bool TrampolineInit(const char* modName, const char* exportName, void* detour, size_t hookSize, HookCtx* outCtx);

	// unhook target and free trampoline
	void TrampolineUnhookAndFree(HookCtx* ctx);

	// hook function, target function -> detour -> trampoline -> target function jump back
	void TrampolineHook(HookCtx* ctx);

	// reset target function original prologue
	void TrampolineUnhook(HookCtx* ctx);
}
