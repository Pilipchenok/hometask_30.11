#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <windows.h>
#include <iostream>
#include <cstring>
#include <cstdio>

size_t wloop(int& e, SOCKET sock, const char* b, size_t k)
{
    size_t r = 0;
    while (r < k) {
        e = send(sock, b + r, k - r, 0);
        if (e <= 0) break;
        r += e;
    }
    return r;
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        printf("Invalid arguments amount, 3 needed\n");
        return 1;
    }
    if (argv[1][0] == '\0')
    {
        printf("Sending name failed");
        WSACleanup();
        return 1;
    }

    WSADATA wsaData;
    int iResult;
    int err = 0;

    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed: %d\n", iResult);
        return 1;
    }

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    HANDLE hFile = CreateFileA(
        argv[2],
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN,
        nullptr
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        printf("CreateFileA failed, error: %lu\n", GetLastError());
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR)
    {
        printf("Connection to server failed: %d\n", err);
        closesocket(sock);
        CloseHandle(hFile);
        WSACleanup();
        return 1;
    }

    char name[64] = {};
    strncpy(name, argv[1], 63);
    size_t got = wloop(err, sock, name, 63);
    if (got != 63)
    {
        printf("Sending name failed: %d\n", WSAGetLastError());
        closesocket(sock);
        CloseHandle(hFile);
        WSACleanup();
        return 1;
    }

    BOOL ok = TransmitFile(sock, hFile, 0, 0, nullptr, nullptr, 0);
    if (!ok)
    {
        printf("TransmitFile failed, error: %d\n", WSAGetLastError());
        closesocket(sock);
        CloseHandle(hFile);
        WSACleanup();
        return 1;
    }

    CloseHandle(hFile);
    closesocket(sock);
    WSACleanup();
}
