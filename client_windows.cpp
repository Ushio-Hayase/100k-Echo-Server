#include <WinSock2.h>

#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>
#include <vector>

#pragma comment(lib, "ws2_32.lib")

constexpr int BUF_SIZE = 1024;
constexpr int THREAD_COUNT = 16;
constexpr int MAX_CONNECT = 12000;

std::atomic<int> connection_count = 0;
HANDLE h_iocp;
sockaddr_in server_addr;

void worker()
{
    std::string str = "Hello, world!";
    char send_buf[BUF_SIZE];
    std::fill(send_buf, send_buf + BUF_SIZE, 0);
    strncpy(send_buf, str.c_str(), str.length());

    for (int i = 0; i < MAX_CONNECT / THREAD_COUNT; ++i)
    {
        SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock == INVALID_SOCKET)
        {
            std::cerr << "socket creating error : " << WSAGetLastError()
                      << std::endl;

            continue;
        }

        if (connect(sock, (sockaddr*)&server_addr, sizeof(sockaddr)) != 0)
        {
            std::cerr << "connecting error : " << WSAGetLastError()
                      << std::endl;
            closesocket(sock);
            continue;
        }
        if (send(sock, send_buf, BUF_SIZE, 0) == SOCKET_ERROR)
        {
            std::cerr << "sending error : " << WSAGetLastError() << std::endl;
            closesocket(sock);
            continue;
        }

        if (CreateIoCompletionPort(reinterpret_cast<HANDLE>(sock), h_iocp, 0,
                                   0) == nullptr)
        {
            std::cerr << "socket register IOCP error : " << WSAGetLastError()
                      << std::endl;
            closesocket(sock);
            continue;
        }
    }

    while (true)
    {
    }
}

int main()
{
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) return 1;

    h_iocp = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
    if (h_iocp == nullptr)
    {
        std::cerr << "creating h_iocp error : " << GetLastError() << std::endl;
        return 1;
    }

    std::vector<std::thread> thread_pool;

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(8888);
    server_addr.sin_addr.S_un.S_addr = htonl(INADDR_ANY);

    for (int i = 0; i < THREAD_COUNT; ++i) thread_pool.emplace_back(worker);

    auto start = std::chrono::system_clock::now();

    while (true)
    {
        auto end = std::chrono::system_clock::now();
        if ((end - start) > std::chrono::seconds(1))
        {
            std::cerr << connection_count << std::endl;
            start = std::chrono::system_clock::time_point(
                (end - start - std::chrono::seconds(1)));
        }
    }
}