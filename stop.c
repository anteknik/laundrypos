#include <stdlib.h>
#include <stdio.h>
#include <windows.h>

int main() {
    printf("Sedang mematikan sistem kasir...\n");

    // Matikan Server C
    system("taskkill /F /IM serverpos.exe > nul 2>&1");
    
    // Matikan Python
    // HATI-HATI: Ini akan mematikan semua script python yang berjalan.
    system("taskkill /F /IM python.exe > nul 2>&1");

    MessageBox(NULL, "Sistem Kasir Berhasil Dimatikan.", "Info", MB_OK | MB_ICONINFORMATION);
    
    return 0;
}