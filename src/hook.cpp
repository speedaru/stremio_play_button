#include "hook.h"
#include "logging.h"


static void WriteProtectedMemory(void* dst, void* src, size_t size) {
    DWORD oldProtect;
    VirtualProtect(dst, size, PAGE_EXECUTE_READWRITE, &oldProtect);

    memcpy(dst, src, size);

    DWORD _;
    VirtualProtect(dst, size, oldProtect, &_);
}

static void WriteProtectedMemory(void* dst, int fill, size_t size) {
    DWORD oldProtect;
    VirtualProtect(dst, size, PAGE_EXECUTE_READWRITE, &oldProtect);

    memset(dst, fill, size);

    DWORD _;
    VirtualProtect(dst, size, oldProtect, &_);
}


bool hook64::TrampolineInit(void* target, void* detour, size_t hookSize, HookCtx* outCtx) {

	if (hookSize < MIN_HOOK_SIZE) {
		fprintf(stderr, "hookSize %llu too small for trampoline hook, must be at least %llu\n", hookSize, MIN_HOOK_SIZE);
		return false;
	}

	size_t trampolineSize = hookSize + sizeof(TRAMPOLINE_SHELL_CODE); // stolen bytes + jmp instructions

	// allocate trampoline
	void* trampoline = malloc(trampolineSize);
	if (!trampoline) {
		fprintf(stderr, "failed to allocate %llu bytes for trampoline hook\n", trampolineSize);
		return false;
	}

    // make trampoline executable
    DWORD oldProtect;
    VirtualProtect(trampoline, trampolineSize, PAGE_EXECUTE_READWRITE, &oldProtect);
	
	// iterator to write data
	uint8_t* buff = (uint8_t*)trampoline;

	// copy stolen bytes
	memcpy(buff, target, hookSize);
	buff += hookSize;

	// copy shell code into allocated memory after stolen bytes
	memcpy(buff, TRAMPOLINE_SHELL_CODE, sizeof(TRAMPOLINE_SHELL_CODE));

	// write jump address in trampoline
	uintptr_t targetJumpBack = (uintptr_t)target + hookSize;
	memcpy(buff + TRAMPOLINE_ADDR_OFFSET, &targetJumpBack, sizeof(targetJumpBack));

	printf("created trampoline hook for target 0x%p. trampoline: 0x%p\n", target, trampoline);

	*outCtx = HookCtx{
		.target = target,
		.detour = detour,
		.trampoline = trampoline,
		.hookSize = hookSize,
	};
	return true;
}

bool hook64::TrampolineInit(const char* modName, const char* exportName, void* detour, size_t hookSize, HookCtx* outCtx) {
    HMODULE hMod = GetModuleHandleA(modName);
    if (!hMod) {
        return false;
    }

    void* exportAddr = (void*)GetProcAddress(hMod, exportName);
    if (!exportAddr) {
        return false;
    }

    return TrampolineInit(exportAddr, detour, hookSize, outCtx);
}

void hook64::TrampolineUnhookAndFree(HookCtx* ctx) {
	if (!ctx || !ctx->trampoline) {
		return;
	}

	if (ctx->hookEnabled) {
		TrampolineUnhook(ctx);
	}

	// free trampoline
    free(ctx->trampoline);
	ctx->trampoline = nullptr;
}

void hook64::TrampolineHook(HookCtx* ctx) {
	if (!ctx || !ctx->trampoline) {
		return;
	}

    // int32_t relativeJumpBack = (uintptr_t)ctx->detour - (uintptr_t)ctx->target - sizeof(HOOK_SHELL_CODE);
    uintptr_t targetJump = (uintptr_t)ctx->detour;

	// hook target function
	WriteProtectedMemory(ctx->target, (void*)TRAMPOLINE_SHELL_CODE, sizeof(TRAMPOLINE_SHELL_CODE)); // copy shell code into target prologue
	WriteProtectedMemory((BYTE*)ctx->target + TRAMPOLINE_ADDR_OFFSET, &targetJump, sizeof(targetJump)); // write jmp address
	if (ctx->hookSize > sizeof(TRAMPOLINE_SHELL_CODE)) {
		// bytes left in hook size after jmp shell code
		BYTE* rest = (BYTE*)ctx->target + sizeof(TRAMPOLINE_SHELL_CODE);
		size_t restSize = ctx->hookSize - sizeof(TRAMPOLINE_SHELL_CODE);
		WriteProtectedMemory(rest, 0x90, restSize); // NOP rest
	}

	ctx->hookEnabled = true;

	printf("enabled hook target 0x%p. detour: 0x%p\n", ctx->trampoline, ctx->detour);
}

void hook64::TrampolineUnhook(HookCtx* ctx) {
	if (!ctx || !ctx->trampoline) {
		fprintf(stderr, "trying to unhook but no trampoline\n");
		return;
	}

	// copy back stolen bytes
	WriteProtectedMemory(ctx->target, ctx->trampoline, ctx->hookSize); // trampoline contains stolen bytes

	ctx->hookEnabled = false;
}
