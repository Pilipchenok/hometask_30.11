#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iostream>

size_t rloop(int& e, SOCKET sock, char* b, size_t k)
{
    size_t r = 0;
    while (r < k) {
        e = recv(sock, b + r, k - r, 0);
        if (e <= 0) break;
        r += e;
    }
    return r;
}

int main(int argc, char** argv)
{
    WSADATA wsaData;
    int iResult;

    iResult = WSAStartup(MAKEWORD(2,2), &wsaData);
    if (iResult != 0) {
        printf("WSAStartup failed: %d\n", iResult);
        return 1;
    }

    SOCKET serverSock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    bind(serverSock, (sockaddr*)&addr, sizeof(addr));
    listen(serverSock, SOMAXCONN);
    SOCKET clientSock = accept(serverSock, nullptr, nullptr);

    int err = 0;
    char name[64] = {};
    size_t got = rloop(err, clientSock, name, 63);
    if (got != 63 || name[0] == '\0')
    {
        printf("Reading name failed: %d\n", err);
        closesocket(serverSock);
        closesocket(clientSock);
        WSACleanup();
        return 1;
    }

    HANDLE hFile = CreateFileA(
        name,
        GENERIC_WRITE,
        0,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        printf("CreateFileA failed, error: %lu\n", GetLastError());
        closesocket(clientSock);
        closesocket(serverSock);
        WSACleanup();
        return 1;
    }

    char buf[65536] = {};
    bool ok = true;

    while (ok)
    {
        int n = recv(clientSock, buf, sizeof(buf), 0);
        if (n > 0)
        {
            DWORD totalWritten = 0;
            while (totalWritten < static_cast<DWORD>(n))
            {
                DWORD written = 0;
                BOOL res = WriteFile(
                    hFile,
                    buf + totalWritten,
                    static_cast<DWORD>(n) - totalWritten,
                    &written,
                    nullptr
                );

                if (!res || written == 0)
                {
                    printf("WriteFile error: %lu\n", GetLastError());
                    ok = false;
                    break;
                }
                totalWritten += written;
            }
        }
        else if (n == 0)
        {
            break;
        }
        else
        {
            printf("Read info error: %d\n", WSAGetLastError());
            ok = false;
            break;
        }
    }

    CloseHandle(hFile);
    closesocket(clientSock);
    closesocket(serverSock);
    WSACleanup();
    return ok ? 0 : 1;
}
