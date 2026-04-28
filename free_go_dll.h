#include <windows.h>
#include <Tlhelp32.h>
#include <winternl.h>

// FreeGoDll gives a host process a safer way to unload a Go-built DLL.
// Go DLLs cannot fully stop the Go runtime on their own, so calling FreeLibrary
// directly can leave Go-created threads executing code from, or accessing data in,
// memory that has already been unmapped with the DLL.
//
// First ask the DLL to run its own shutdown logic. Then call FreeGoDll to find
// and terminate remaining threads in the current process whose start address
// belongs to hGoDll, and finally unload the hGoDll with FreeLibrary.
static BOOL FreeGoDll(HMODULE hGoDll) {
    #define ThreadQuerySetWin32StartAddress 9

    typedef LONG NTSTATUS;
    typedef NTSTATUS (NTAPI *NtQueryInformationThreadFn)(HANDLE, ULONG, PVOID, ULONG, PULONG);


    DWORD currentProcessId = GetCurrentProcessId();
    DWORD currentThreadId = GetCurrentThreadId();
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    NtQueryInformationThreadFn ntQueryInformationThread;

    if (ntdll == NULL) {
        return FALSE;
    }
    ntQueryInformationThread = (NtQueryInformationThreadFn)GetProcAddress(ntdll, "NtQueryInformationThread");
    if (ntQueryInformationThread == NULL) {
        return FALSE;
    }

    for (;;) {
        HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
        THREADENTRY32 threadEntry;
        BOOL found = FALSE;

        if (snapshot == INVALID_HANDLE_VALUE) {
            return FALSE;
        }

        threadEntry.dwSize = sizeof(threadEntry);
        if (!Thread32First(snapshot, &threadEntry)) {
            CloseHandle(snapshot);
            return FALSE;
        }

        do {
            HANDLE threadHandle;
            ULONG_PTR startAddress = 0;
            HMODULE threadModule = NULL;

            // Only inspect threads owned by this process.
            if (threadEntry.th32OwnerProcessID != currentProcessId) {
                continue;
            }

            threadHandle = OpenThread(THREAD_QUERY_INFORMATION | THREAD_TERMINATE, FALSE, threadEntry.th32ThreadID);
            if (threadHandle == NULL) {
                continue;
            }

            // Use the Win32 start address to identify which module created the thread.
            if(!NT_SUCCESS(ntQueryInformationThread(
                    threadHandle,
                    ThreadQuerySetWin32StartAddress,
                    &startAddress,
                    (ULONG)sizeof(startAddress),
                    NULL))) {
                CloseHandle(threadHandle);
                return FALSE;
            }
            if (!GetModuleHandleExA(
                    GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                    (LPCSTR)startAddress,
                    &threadModule)) {
                CloseHandle(threadHandle);
                continue;
            }

            // Once the thread is confirmed to start in hGoDll, terminate it before unloading.
            if(threadModule == hGoDll) {
                found = TRUE;
                if(!TerminateThread(threadHandle, 0)) {
                    CloseHandle(threadHandle);
                    return FALSE;
                }
            }
            CloseHandle(threadHandle);
        } while (Thread32Next(snapshot, &threadEntry));

        CloseHandle(snapshot);

        if (!found) {
            break;
        }
    }

    return FreeLibrary(hGoDll);
}
