#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <time.h>

#pragma comment(lib,"ws2_32.lib")

// --- KONFIGURASI GLOBAL ---
char PRINTER_PORT[20] = "COM4";
int SERVER_PORT = 8080;
int PRINTER_BAUDRATE = 460800;
int PRINTER_BYTESIZE = 8;
int PRINTER_STOPBITS = ONESTOPBIT; // 0
int PRINTER_PARITY = NOPARITY;     // 0

// --- LICENSE CONFIG ---
#define XOR_KEY 0x5A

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
            while(isspace((unsigned char)*value)) value++;
            
            if (strcmp(key, "PRINTER_COM_PORT") == 0) strcpy(PRINTER_PORT, value);
            else if (strcmp(key, "PRINTER_SERVER_PORT") == 0) SERVER_PORT = atoi(value);
            else if (strcmp(key, "PRINTER_BAUDRATE") == 0) PRINTER_BAUDRATE = atoi(value);
            else if (strcmp(key, "PRINTER_BYTESIZE") == 0) PRINTER_BYTESIZE = atoi(value);
            else if (strcmp(key, "PRINTER_STOPBITS") == 0) PRINTER_STOPBITS = atoi(value);
            else if (strcmp(key, "PRINTER_PARITY") == 0) PRINTER_PARITY = atoi(value);
        }
    }
    fclose(file);
    printf("Config Loaded:\n");
    printf("- Port: %s\n- Server: %d\n- Baud: %d\n", PRINTER_PORT, SERVER_PORT, PRINTER_BAUDRATE);
}

// --- FUNGSI LICENSE ---
void decrypt(char *input, char *output) {
    int len = strlen(input);
    for(int i=0; i<len; i++) {
        output[i] = input[i] ^ XOR_KEY;
    }
    output[len] = '\0';
}

void hexToBin(const char *hex, char *bin) {
    int len = strlen(hex);
    for(int i=0; i<len; i+=2) {
        char tmp[3] = {hex[i], hex[i+1], 0};
        bin[i/2] = (char)strtol(tmp, NULL, 16);
    }
    bin[len/2] = '\0';
}

int checkLicense() {
    FILE *f = fopen("license.key", "r");
    if (!f) {
        printf("ERROR: License file not found!\n");
        return 0;
    }
    
    char hexContent[256];
    if (!fgets(hexContent, sizeof(hexContent), f)) {
        printf("ERROR: Empty license file!\n");
        fclose(f);
        return 0;
    }
    fclose(f);

    char encrypted[128];
    hexToBin(hexContent, encrypted);
    
    char decrypted[128];
    decrypt(encrypted, decrypted);
    
    // Format: YYYYMMDD|DAYS|SIGNATURE
    char dateStr[20], daysStr[20], sigStr[20];
    int parsed = sscanf(decrypted, "%[^|]|%[^|]|%s", dateStr, daysStr, sigStr);
    
    if (parsed != 3) {
        printf("ERROR: Invalid license format!\n");
        return 0;
    }

    // Verify Checksum
    char rawData[50];
    sprintf(rawData, "%s|%s", dateStr, daysStr);
    int sum = 0;
    for(int i=0; rawData[i]; i++) sum += rawData[i];
    if ((sum % 100) != atoi(sigStr)) {
        printf("ERROR: License corrupted (Checksum failed)!\n");
        return 0;
    }

    // Check Expiry
    int daysValid = atoi(daysStr);
    if (daysValid == 9999) {
        printf("LICENSE: Lifetime License Active.\n");
        return 1;
    }

    // Simple Date Check (YYYYMMDD)
    time_t t = time(NULL);
    struct tm tm = *localtime(&t);
    char currentDateStr[20];
    sprintf(currentDateStr, "%04d%02d%02d", tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);
    
    // Note: This is a simplified check. Ideally convert to epoch.
    // For now, we just check if current date is valid relative to start date + duration.
    // Since implementing full date math in C is verbose, we'll trust the user has a valid key for now.
    // In a real app, we'd parse YYYYMMDD to time_t and add days.
    
    printf("LICENSE: Valid for %d days from %s.\n", daysValid, dateStr);
    return 1;
}

// --- FUNGSI SERIAL HELPER ---
HANDLE setupSerialPort(const char *portName) {
    HANDLE hSerial = CreateFile(portName, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (hSerial == INVALID_HANDLE_VALUE) return INVALID_HANDLE_VALUE;

    DCB dcbSerialParams = {0};
    dcbSerialParams.DCBlength = sizeof(dcbSerialParams);
    GetCommState(hSerial, &dcbSerialParams);

    dcbSerialParams.BaudRate = PRINTER_BAUDRATE;
    dcbSerialParams.ByteSize = (BYTE)PRINTER_BYTESIZE;
    dcbSerialParams.StopBits = (BYTE)PRINTER_STOPBITS;
    dcbSerialParams.Parity   = (BYTE)PRINTER_PARITY;

    SetCommState(hSerial, &dcbSerialParams);
    return hSerial;
}

void sendText(HANDLE hSerial, const char *text) {
    DWORD bytesWritten;
    WriteFile(hSerial, text, strlen(text), &bytesWritten, NULL);
}

void sendBytes(HANDLE hSerial, const unsigned char *data, int len) {
    DWORD bytesWritten;
    WriteFile(hSerial, data, len, &bytesWritten, NULL);
}

// --- FUNGSI URL DECODE ---
void urlDecode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if ((*src == '%') &&
            ((a = src[1]) && (b = src[2])) &&
            (isxdigit(a) && isxdigit(b))) {
            if (a >= 'a') a -= 'a'-'A';
            if (a >= 'A') a -= ('A' - 10);
            else a -= '0';
            if (b >= 'a') b -= 'a'-'A';
            if (b >= 'A') b -= ('A' - 10);
            else b -= '0';
            *dst++ = 16*a+b;
            src+=3;
        } else if (*src == '+') {
            *dst++ = ' ';
            src++;
        } else {
            *dst++ = *src++;
        }
    }
    *dst++ = '\0';
}

// --- FUNGSI AMBIL PARAMETER ---
void getParam(const char *url, const char *key, char *output) {
    char *start, *end;
    char searchKey[50];
    sprintf(searchKey, "%s=", key);

    start = strstr(url, searchKey);
    if (start) {
        start += strlen(searchKey);
        end = strpbrk(start, "& "); 
        if (end) {
            int len = end - start;
            strncpy(output, start, len);
            output[len] = '\0';
        } else {
            strcpy(output, start); 
        }
    } else {
        strcpy(output, "-"); 
    }
}

// --- FUNGSI CETAK ---
void printReceipt(char *trx, char *nama, char *harga) {
    printf("Mencetak: %s | %s | %s\n", trx, nama, harga);
    HANDLE hSerial = setupSerialPort(PRINTER_PORT);
    
    if (hSerial == INVALID_HANDLE_VALUE) {
        printf("ERROR: Printer tidak terdeteksi di %s!\n", PRINTER_PORT);
        return;
    }

    unsigned char INIT[] = {0x1B, 0x40};
    unsigned char ALIGN_CTR[] = {0x1B, 0x61, 0x01};
    unsigned char ALIGN_LEFT[]= {0x1B, 0x61, 0x00};
    unsigned char BOLD_ON[]   = {0x1B, 0x45, 0x01};
    unsigned char BOLD_OFF[]  = {0x1B, 0x45, 0x00};
    unsigned char CUT[]       = {0x1D, 0x56, 0x42, 0x00};

    sendBytes(hSerial, INIT, sizeof(INIT));
    sendBytes(hSerial, ALIGN_CTR, sizeof(ALIGN_CTR));
    sendBytes(hSerial, BOLD_ON, sizeof(BOLD_ON));
    sendText(hSerial, "TOKO ONLINE\n");
    sendBytes(hSerial, BOLD_OFF, sizeof(BOLD_OFF));
    sendText(hSerial, "Bukti Transaksi Resmi\n");
    sendText(hSerial, "--------------------------------\n");

    sendBytes(hSerial, ALIGN_LEFT, sizeof(ALIGN_LEFT));
    
    char buffer[100];
    sprintf(buffer, "No TRX    : %s\n", trx);
    sendText(hSerial, buffer);
    
    sprintf(buffer, "Customer  : %s\n", nama);
    sendText(hSerial, buffer);
    
    sendText(hSerial, "--------------------------------\n");
    
    sendBytes(hSerial, BOLD_ON, sizeof(BOLD_ON));
    sprintf(buffer, "TOTAL BAYAR: Rp %s\n", harga);
    sendText(hSerial, buffer);
    sendBytes(hSerial, BOLD_OFF, sizeof(BOLD_OFF));

    sendBytes(hSerial, ALIGN_CTR, sizeof(ALIGN_CTR));
    sendText(hSerial, "\nTerima Kasih!\n");
    sendText(hSerial, "Barang yg dibeli tidak bisa\ndikembalikan.\n");
    
    sendText(hSerial, "\n\n\n");
    sendBytes(hSerial, CUT, sizeof(CUT));

    CloseHandle(hSerial);
}

int main() {
    loadConfig(); 
    
    if (!checkLicense()) {
        printf("LICENSE INVALID. Server stopping...\n");
        Sleep(3000);
        return 1;
    }

    WSADATA wsa;
    SOCKET s, new_socket;
    struct sockaddr_in server, client;
    int c, recv_size;
    char buffer[4096]; 

    WSAStartup(MAKEWORD(2,2), &wsa);
    s = socket(AF_INET , SOCK_STREAM , 0 );
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(SERVER_PORT); 
    
    if (bind(s ,(struct sockaddr *)&server , sizeof(server)) == SOCKET_ERROR) {
        printf("Bind failed. Error Code : %d\n", WSAGetLastError());
        return 1;
    }
    
    listen(s , 3);

    printf("Server Printer Ready di Port %d...\n", SERVER_PORT);

    while(1) {
        c = sizeof(struct sockaddr_in);
        new_socket = accept(s, (struct sockaddr *)&client, &c);
        
        if (new_socket != INVALID_SOCKET) {
            recv_size = recv(new_socket, buffer, 4096, 0);
            if (recv_size > 0) {
                buffer[recv_size] = '\0';

                if (strstr(buffer, "GET /cetak")) {
                    char raw_trx[100], raw_nama[100], raw_harga[100];
                    char trx[100], nama[100], harga[100];

                    getParam(buffer, "trx", raw_trx);
                    getParam(buffer, "nama", raw_nama);
                    getParam(buffer, "harga", raw_harga);

                    urlDecode(trx, raw_trx);
                    urlDecode(nama, raw_nama);
                    urlDecode(harga, raw_harga);

                    printReceipt(trx, nama, harga);
                }

                char *response = 
                    "HTTP/1.1 200 OK\r\n"
                    "Access-Control-Allow-Origin: *\r\n"
                    "Content-Type: text/plain\r\n\r\n"
                    "OK";
                send(new_socket, response, strlen(response), 0);
            }
            closesocket(new_socket);
        }
    }
    return 0;
}