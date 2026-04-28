#include <windows.h>
#include <Tlhelp32.h>
#include <winternl.h>
#include <stdio.h>

#include "../../free_go_dll.h"


int main() {
    typedef unsigned char(*FAdd)(unsigned char a, unsigned char b);
    typedef void(*FOnUnload)();
    
    for (int i = 0; i < 3; i ++) {
        HMODULE h = LoadLibraryA("mylib.dll");
        if (h == NULL) {
            printf("Failed to load DLL\n");
            return 1;
        }
        FAdd add = (FAdd)GetProcAddress(h, "Add");
        unsigned char result = add(1, 2);
        FOnUnload onUnload = (FOnUnload)GetProcAddress(h, "OnUnload");
        onUnload();
        if(!FreeGoDll(h)) {
            printf("Failed to free DLL\n");
            return 1;
        }
        printf("1+2=%d\n", result);
    }
    return 0;
}