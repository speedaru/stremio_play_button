#include <windows.h>
#include <iostream>

int main() {
    STARTUPINFOA si = { sizeof(si) };
    PROCESS_INFORMATION pi;

    // Path to your Stremio executable
    const char* stremioPath = R"(C:\Users\speedaru\AppData\Local\Programs\Stremio\stremio-shell-ng.exe)";

    if (CreateProcessA(
        stremioPath, 
        NULL,           // Command line
        NULL,           // Process handle not inheritable
        NULL,           // Thread handle not inheritable
        FALSE,          // Set handle inheritance to FALSE
        CREATE_SUSPENDED, // <--- THE MAGIC FLAG
        NULL,           // Use parent's environment block
        NULL,           // Use parent's starting directory 
        &si,            // Pointer to STARTUPINFO structure
        &pi)            // Pointer to PROCESS_INFORMATION structure
    ) {
        std::cout << "Stremio created in suspended state!" << std::endl;
        std::cout << "PID: " << pi.dwProcessId << std::endl;
        std::cout << "Attach your debugger/injector now." << std::endl;
        std::cout << "Press Enter to resume Stremio..." << std::endl;

        std::cin.get();

        // Resume the main thread
        ResumeThread(pi.hThread);

        // Cleanup
        CloseHandle(pi.hProcess);
        CloseHandle(pi.hThread);
    } else {
        std::cerr << "Failed to create process. Error: " << GetLastError() << std::endl;
    }

    return 0;
}
