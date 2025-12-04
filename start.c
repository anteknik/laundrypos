#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

// --- KONFIGURASI GLOBAL ---
int APP_PORT = 5000; // Default

// --- FUNGSI LOAD CONFIG ---
void loadConfig() {
    FILE *file = fopen("config.ini", "r");
    if (file == NULL) {
        printf("Warning: config.ini not found, using defaults.\n");
        return;
    }

    char line[256];
    while (fgets(line, sizeof(line), file)) {
        char *key = strtok(line, "=");
        char *value = strtok(NULL, "\n");

        if (key && value) {
            // Trim whitespace
            while(isspace((unsigned char)*value)) value++;
            
            if (strcmp(key, "APP_PORT") == 0) {
                APP_PORT = atoi(value);
            }
        }
    }
    fclose(file);
}

int main() {
    loadConfig();
    
    // 1. Jalankan SERVER PRINTER (Backend C)
    ShellExecute(NULL, "open", "serverpos.exe", NULL, NULL, SW_HIDE);
    
    // 2. Jalankan WEB SERVER (Python Flask)
    ShellExecute(NULL, "open", "python", "app.py", NULL, SW_HIDE);

    // 3. Tunggu 5 detik
    Sleep(5000);

    // 4. Buka Browser
    char url[100];
    sprintf(url, "http://localhost:%d", APP_PORT);
    ShellExecute(NULL, "open", url, NULL, NULL, SW_SHOWNORMAL);

    return 0;
}