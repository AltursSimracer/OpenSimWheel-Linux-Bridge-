#include "osw/udp_socket.hpp"
#include <cstring>

#ifdef _WIN32
#include <mutex>
namespace {
    void ensure_winsock() {
        static std::once_flag flag;
        std::call_once(flag, []() {
            WSADATA wsa{};
            ::WSAStartup(MAKEWORD(2, 2), &wsa);
        });
    }
}
#endif

namespace osw {

    UdpSocket::UdpSocket() {
        #ifdef _WIN32
        ensure_winsock();
        #endif
        fd_ = ::socket(AF_INET, SOCK_DGRAM, 0);
        if (fd_ != INVALID_SOCK) {
            int reuse = 1;
            ::setsockopt(fd_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));
            int broadcast = 1;
            ::setsockopt(fd_, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<const char*>(&broadcast), sizeof(broadcast));
        }
    }

    UdpSocket::~UdpSocket() {
        close();
    }

    void UdpSocket::close() {
        if (fd_ != INVALID_SOCK) {
            #ifdef _WIN32
            ::closesocket(fd_);
            #else
            ::close(fd_);
            #endif
            fd_ = INVALID_SOCK;
        }
    }

    bool UdpSocket::bind(const std::string& ip, uint16_t port) {
        if (fd_ == INVALID_SOCK) return false;
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(port);
        if (ip.empty() || ip == "0.0.0.0") {
            addr.sin_addr.s_addr = INADDR_ANY;
        } else {
            if (::inet_pton(AF_INET, ip.c_str(), &addr.sin_addr) <= 0) return false;
        }
        if (::bind(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) return false;
        ip_mreq mreq{};
        if (::inet_pton(AF_INET, "224.0.0.1", &mreq.imr_multiaddr) == 1) {
            mreq.imr_interface.s_addr = INADDR_ANY;
            ::setsockopt(fd_, IPPROTO_IP, IP_ADD_MEMBERSHIP, reinterpret_cast<const char*>(&mreq), sizeof(mreq));
        }
        return true;
    }

    void UdpSocket::set_non_blocking(bool non_blocking) {
        if (fd_ == INVALID_SOCK) return;
        #ifdef _WIN32
        u_long mode = non_blocking ? 1 : 0;
        ::ioctlsocket(fd_, FIONBIO, &mode);
        #else
        int flags = ::fcntl(fd_, F_GETFL, 0);
        if (flags < 0) return;
        if (non_blocking) flags |= O_NONBLOCK;
        else flags &= ~O_NONBLOCK;
        ::fcntl(fd_, F_SETFL, flags);
        #endif
    }

    bool UdpSocket::send_to(const void* data, size_t size, const std::string& ip, uint16_t port) const {
        if (fd_ == INVALID_SOCK || !data || size == 0) return false;
        sockaddr_in dest{};
        dest.sin_family = AF_INET;
        dest.sin_port = htons(port);
        if (::inet_pton(AF_INET, ip.c_str(), &dest.sin_addr) <= 0) return false;

        auto sent = ::sendto(fd_, static_cast<const char*>(data), static_cast<int>(size), 0,
                             reinterpret_cast<const sockaddr*>(&dest), sizeof(dest));
        return sent == static_cast<decltype(sent)>(size);
    }

    bool UdpSocket::send_to(const std::vector<uint8_t>& buffer, const std::string& ip, uint16_t port) const {
        return send_to(buffer.data(), buffer.size(), ip, port);
    }

    int UdpSocket::recv_from(void* buffer, size_t max_size, std::string* sender_ip, uint16_t* sender_port) const {
        if (fd_ == INVALID_SOCK || !buffer || max_size == 0) return -1;
        sockaddr_in src{};
        socklen_t src_len = sizeof(src);
        auto n = ::recvfrom(fd_, static_cast<char*>(buffer), static_cast<int>(max_size), 0,
                            reinterpret_cast<sockaddr*>(&src), &src_len);
        if (n > 0) {
            if (sender_ip) {
                char ip_str[INET_ADDRSTRLEN]{};
                ::inet_ntop(AF_INET, &src.sin_addr, ip_str, sizeof(ip_str));
                *sender_ip = ip_str;
            }
            if (sender_port) {
                *sender_port = ntohs(src.sin_port);
            }
        }
        return static_cast<int>(n);
    }

} // namespace osw

