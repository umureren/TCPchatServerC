#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT 5000
#define MAX_CLIENTS 10

SOCKET clients[MAX_CLIENTS];
char clientNames[MAX_CLIENTS][50];
int clientCount = 0;


DWORD WINAPI HandleClient(LPVOID lpParam);
DWORD WINAPI ServerInputThread(LPVOID lpParam);

void BroadcastMessage(char *message, SOCKET sender) { 
    for (int i = 0; i < clientCount; i++) {
        if (clients[i] != sender) {
            send(clients[i], message, strlen(message), 0);
        }
    }
}

int main() {
    WSADATA wsa;
    SOCKET serverSocket, newSocket;
    struct sockaddr_in server, client;
    int c = sizeof(struct sockaddr_in);
	
    // Winsock baþlat
    if (WSAStartup(MAKEWORD(2,2), &wsa) != 0) {
        printf("Winsock baslatilamadi. Hata kodu: %d\n", WSAGetLastError());
        return 1;
    }

    // Sunucu soketi oluþtur
    if ((serverSocket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Socket olusturulamadi: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    // Sunucu ayarlarý
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    // Baðla
    if (bind(serverSocket, (struct sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bind hatasý: %d\n", WSAGetLastError());
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }

    // Dinlemeye baþla
    listen(serverSocket, 3);
    printf("Sunucu baslatildi. Baglanti bekleniyor...\n");

    // ?? Sunucu konsolunu dinleyen thread baþlat
    CreateThread(NULL, 0, ServerInputThread, NULL, 0, NULL);

    while (1) {
        newSocket = accept(serverSocket, (struct sockaddr*)&client, &c);
        if (newSocket == INVALID_SOCKET) {
            printf("Baglanti kabul hatasi: %d\n", WSAGetLastError());
            continue;
        }

        // Kullanýcý adýný al
        char name[50];
        int nameLen = recv(newSocket, name, sizeof(name) - 1, 0);
        if (nameLen <= 0) {
            closesocket(newSocket);
            continue;
        }
        name[nameLen] = '\0';

        // Kaydet
        clients[clientCount] = newSocket;
        strcpy(clientNames[clientCount], name);
        clientCount++;

        printf("%s baglandi.\n", name);

        // Diðerlerine bildir
        char joinMsg[100];
        sprintf(joinMsg, "%s sohbete katildi.", name);
        BroadcastMessage(joinMsg, newSocket);

        // Ýstemciyi thread ile dinle
        CreateThread(NULL, 0, HandleClient, (LPVOID)(intptr_t)newSocket, 0, NULL);
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}

// ?? Her istemci için ayrý thread
DWORD WINAPI HandleClient(LPVOID lpParam) {
    SOCKET clientSocket = (SOCKET)(intptr_t)lpParam;
    char buffer[1024];
    char message[1100];
    int recv_size;

    int index = -1;
    for (int i = 0; i < clientCount; i++) {
        if (clients[i] == clientSocket) {
            index = i;
            break;
        }
    }
			
			
			
			
    char *clientName = clientNames[index];

    while ((recv_size = recv(clientSocket, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[recv_size] = '\0';
        sprintf(message, "%s: %s", clientName, buffer);
        printf("%s\n", message);
        BroadcastMessage(message, clientSocket);
    }

    printf("%s ayrildi.\n", clientName);
    closesocket(clientSocket);
    return 0;
}

// ?? Sunucu konsolundan mesaj gönderen thread
DWORD WINAPI ServerInputThread(LPVOID lpParam) {
    char message[1024];
    while (1) {
        fgets(message, sizeof(message), stdin);
        message[strcspn(message, "\n")] = '\0'; // newline kaldýr
        if (strlen(message) > 0) {
            char formatted[1100];
            sprintf(formatted, "Sunucu: %s", message);
            BroadcastMessage(formatted, INVALID_SOCKET);
            printf("Sunucu (siz): %s\n", message);
        }
    }
    return 0;
}

