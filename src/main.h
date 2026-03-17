#include "includes.h"

// #define DEBUG


void AttachConsoleIfDebug();
void FreeConsoleIfDebug();

LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
void HandleInput();
void Main(HINSTANCE hInstance);
