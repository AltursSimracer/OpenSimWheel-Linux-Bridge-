#pragma once
#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#endif

namespace osw {

    #ifdef _WIN32
    using SocketHandle = SOCKET;
    constexpr SocketHandle INVALID_SOCK = INVALID_SOCKET;
    #else
    using SocketHandle = int;
    constexpr SocketHandle INVALID_SOCK = -1;
    #endif

    class UdpSocket {
    public:
        UdpSocket();
        ~UdpSocket();

        UdpSocket(const UdpSocket&) = delete;
        UdpSocket& operator=(const UdpSocket&) = delete;

        bool bind(const std::string& ip, uint16_t port);
        void set_non_blocking(bool non_blocking);
        bool send_to(const void* data, size_t size, const std::string& ip, uint16_t port) const;
        bool send_to(const std::vector<uint8_t>& buffer, const std::string& ip, uint16_t port) const;
        int recv_from(void* buffer, size_t max_size, std::string* sender_ip = nullptr, uint16_t* sender_port = nullptr) const;
        void close();

    private:
        SocketHandle fd_{INVALID_SOCK};
    };

} // namespace osw

