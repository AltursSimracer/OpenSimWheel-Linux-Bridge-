#include "osw/output_router.hpp"
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <array>
#include <cstring>

#ifdef _WIN32
    #include <setupapi.h>
    #include <hidsdi.h>
#else
    #include <fcntl.h>
    #include <termios.h>
    #include <unistd.h>
    #include <dirent.h>
    #include <sys/ioctl.h>
    #include <linux/hidraw.h>
#endif

namespace osw {

    MultiProtocolRouter::~MultiProtocolRouter() {
        close_serial();
        close_pxn_hid();
    }

    void MultiProtocolRouter::configure(bool enable_f1, bool enable_json, uint16_t json_port,
                                        const std::string& serial_port, int serial_baud,
                                        bool enable_usb_hid, bool enable_serial) {
        enable_f1_udp_ = enable_f1;
        enable_open_json_udp_ = enable_json;
        open_json_port_ = json_port;
        serial_port_ = serial_port;
        serial_baud_ = serial_baud;
        enable_usb_hid_ = enable_usb_hid;
        enable_serial_ = enable_serial;
    }

    void MultiProtocolRouter::close_serial() {
        if (serial_fd_ != INVALID_SERIAL) {
#ifdef _WIN32
            ::CloseHandle(serial_fd_);
#else
            ::close(serial_fd_);
#endif
            serial_fd_ = INVALID_SERIAL;
        }
    }

    void MultiProtocolRouter::close_pxn_hid() {
        if (pxn_hid_fd_ != INVALID_SERIAL) {
#ifdef _WIN32
            ::CloseHandle(pxn_hid_fd_);
#else
            ::close(pxn_hid_fd_);
#endif
            pxn_hid_fd_ = INVALID_SERIAL;
        }
    }

    SerialHandle MultiProtocolRouter::get_pxn_hid_fd() {
        if (pxn_hid_fd_ != INVALID_SERIAL) return pxn_hid_fd_;
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration<double>(now - pxn_last_try_).count() < 3.0) return INVALID_SERIAL;
        pxn_last_try_ = now;

#ifdef _WIN32
        GUID hidGuid{};
        ::HidD_GetHidGuid(&hidGuid);
        HDEVINFO devInfo = ::SetupDiGetClassDevsA(&hidGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
        if (devInfo == INVALID_HANDLE_VALUE) return INVALID_SERIAL;

        SP_DEVICE_INTERFACE_DATA ifData{};
        ifData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
        for (DWORD i = 0; ::SetupDiEnumDeviceInterfaces(devInfo, nullptr, &hidGuid, i, &ifData); ++i) {
            DWORD reqSize = 0;
            ::SetupDiGetDeviceInterfaceDetailA(devInfo, &ifData, nullptr, 0, &reqSize, nullptr);
            if (reqSize == 0) continue;

            std::vector<uint8_t> detailBuf(reqSize);
            auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_A*>(detailBuf.data());
            detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);
            if (!::SetupDiGetDeviceInterfaceDetailA(devInfo, &ifData, detail, reqSize, nullptr, nullptr)) continue;

            HANDLE h = ::CreateFileA(detail->DevicePath, GENERIC_WRITE | GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (h == INVALID_HANDLE_VALUE) continue;

            HIDD_ATTRIBUTES attrs{};
            attrs.Size = sizeof(HIDD_ATTRIBUTES);
            bool is_pxn = (::HidD_GetAttributes(h, &attrs) && attrs.VendorID == 0x36E6);
            if (!is_pxn) {
                wchar_t mfg[128]{};
                if (::HidD_GetManufacturerString(h, mfg, sizeof(mfg))) {
                    if (std::wcsstr(mfg, L"PXN") != nullptr || std::wcsstr(mfg, L"pxn") != nullptr) is_pxn = true;
                }
            }
            if (is_pxn) {
                PHIDP_PREPARSED_DATA preparsed = nullptr;
                if (::HidD_GetPreparsedData(h, &preparsed)) {
                    HIDP_CAPS caps{};
                    if (::HidP_GetCaps(preparsed, &caps) == HIDP_STATUS_SUCCESS && caps.OutputReportByteLength >= 64) {
                        ::HidD_FreePreparsedData(preparsed);
                        ::SetupDiDestroyDeviceInfoList(devInfo);
                        pxn_hid_fd_ = h;
                        std::printf("[PXN GT ONE] Connesso su HID: %s\n", detail->DevicePath);
                        return pxn_hid_fd_;
                    }
                    ::HidD_FreePreparsedData(preparsed);
                }
            }
            ::CloseHandle(h);
        }
        ::SetupDiDestroyDeviceInfoList(devInfo);
        return INVALID_SERIAL;
#else
        DIR* dir = ::opendir("/dev");
        if (!dir) return INVALID_SERIAL;
        struct dirent* ent = nullptr;
        while ((ent = ::readdir(dir)) != nullptr) {
            if (std::strncmp(ent->d_name, "hidraw", 6) != 0) continue;
            std::string path = std::string("/dev/") + ent->d_name;
            int fd = ::open(path.c_str(), O_RDWR | O_NONBLOCK);
            if (fd < 0) continue;
            hidraw_devinfo info{};
            int desc_size = 0;
            if (::ioctl(fd, HIDIOCGRAWINFO, &info) >= 0 && info.vendor == 0x36E6 && info.product == 0x4003 && ::ioctl(fd, HIDIOCGRDESCSIZE, &desc_size) >= 0 && desc_size > 0 && desc_size < 512) {
                hidraw_report_descriptor rdesc{};
                rdesc.size = static_cast<uint32_t>(desc_size);
                bool has_d1 = false;
                if (::ioctl(fd, HIDIOCGRDESC, &rdesc) >= 0) {
                    for (uint32_t j = 0; j + 1 < rdesc.size; ++j) {
                        if (rdesc.value[j] == 0x85 && rdesc.value[j + 1] == 0xD1) { has_d1 = true; break; }
                    }
                }
                if (!has_d1 && desc_size > 120) { ::close(fd); continue; }
                ::closedir(dir);
                pxn_hid_fd_ = fd;
                return pxn_hid_fd_;
            }
            ::close(fd);
        }
        ::closedir(dir);
        return INVALID_SERIAL;
#endif
    }
    void MultiProtocolRouter::send_pxn_gt_one_leds(const DashState& dash_state) {
        SerialHandle h = get_pxn_hid_fd();
        if (h == INVALID_SERIAL) return;

        double pct = (dash_state.led_pct > 0)
            ? (static_cast<double>(dash_state.led_pct) / 100.0)
            : ((dash_state.max_rpm > 0 && dash_state.rpm > 0) ? ((static_cast<double>(dash_state.rpm) / dash_state.max_rpm - 0.55) / 0.43) : 0.0);
        pct = std::clamp(pct, 0.0, 1.0);

        int active_leds = static_cast<int>(std::round(pct * 15.0));
        bool shift_flash = (pct >= 0.96) && ((frame_ / 3) % 2 == 0);

        std::array<uint8_t, 64> report{};
        report[0] = 0xD1; report[1] = 0x00; report[2] = 0x0F; report[3] = 0x01; report[4] = 0x00;

        for (int i = 0; i < 15; ++i) {
            const std::size_t off = 5 + static_cast<std::size_t>(i) * 3;
            if (shift_flash) { report[off] = 0x00; report[off+1] = 0x20; report[off+2] = 0xB0; }
            else if (i < active_leds) {
                if (i < 5)       { report[off] = 0x00; report[off+1] = 0x75; report[off+2] = 0x00; }
                else if (i < 10) { report[off] = 0x90; report[off+1] = 0x55; report[off+2] = 0x00; }
                else             { report[off] = 0xA0; report[off+1] = 0x00; report[off+2] = 0x00; }
            }
        }
#ifdef _WIN32
        DWORD written = 0;
        if (!::WriteFile(h, report.data(), 64, &written, nullptr) || written != 64) close_pxn_hid();
#else
        if (::write(h, report.data(), 64) < 0) close_pxn_hid();
#endif
    }

    SerialHandle MultiProtocolRouter::get_serial_fd() {
        if (serial_port_.empty()) return INVALID_SERIAL;
        if (serial_fd_ != INVALID_SERIAL) return serial_fd_;
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration<double>(now - ser_last_try_).count() < 3.0) return INVALID_SERIAL;
        ser_last_try_ = now;
#ifdef _WIN32
        std::string port_path = (serial_port_.rfind("\\\\.\\", 0) == 0) ? serial_port_ : ("\\\\.\\" + serial_port_);
        HANDLE h = ::CreateFileA(port_path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return INVALID_SERIAL;
        DCB dcb{}; dcb.DCBlength = sizeof(DCB);
        if (!::GetCommState(h, &dcb)) { ::CloseHandle(h); return INVALID_SERIAL; }
        dcb.BaudRate = static_cast<DWORD>(serial_baud_); dcb.ByteSize = 8; dcb.Parity = NOPARITY; dcb.StopBits = ONESTOPBIT;
        if (!::SetCommState(h, &dcb)) { ::CloseHandle(h); return INVALID_SERIAL; }
        COMMTIMEOUTS timeouts{}; timeouts.WriteTotalTimeoutConstant = 10; ::SetCommTimeouts(h, &timeouts);
        serial_fd_ = h;
        return serial_fd_;
#else
        int fd = ::open(serial_port_.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd < 0) return INVALID_SERIAL;
        serial_fd_ = fd;
        return serial_fd_;
#endif
    }

    void MultiProtocolRouter::send_frame(const UdpSocket& out_sock, const std::string& ip_display, uint16_t porta_display,
                                         const DashState& dash_state, const std::vector<std::vector<uint8_t>>& f1_packets) {
        frame_ = (frame_ + 1) & 0xFFFFFFFF;
        if (enable_usb_hid_) send_pxn_gt_one_leds(dash_state);
        if (enable_f1_udp_ && !ip_display.empty() && !f1_packets.empty()) {
            for (const auto& pkt : f1_packets) out_sock.send_to(pkt, ip_display, porta_display);
        }
        if (enable_open_json_udp_ && !ip_display.empty() && (frame_ % 2 == 0)) {
            char json_buf[512];
            int len = std::snprintf(json_buf, sizeof(json_buf),
                "{\"protocol\":\"OSW_OPEN_TELEMETRY_V1\",\"gear\":\"%s\",\"speed\":%d,\"rpm\":%d,\"max_rpm\":%d}",
                dash_state.gear.c_str(), dash_state.speed, dash_state.rpm, dash_state.max_rpm);
            if (len > 0 && len < static_cast<int>(sizeof(json_buf))) out_sock.send_to(json_buf, static_cast<size_t>(len), ip_display, open_json_port_);
        }
        SerialHandle sfd = enable_serial_ ? get_serial_fd() : INVALID_SERIAL;
        if (sfd != INVALID_SERIAL && (frame_ % 2 == 0)) {
            McuSerialFrame mcu{};
            mcu.rpm = static_cast<uint16_t>(std::clamp(dash_state.rpm, 0, 65535));
            mcu.max_rpm = static_cast<uint16_t>(std::clamp(dash_state.max_rpm, 1, 65535));
            mcu.speed = static_cast<uint16_t>(std::clamp(dash_state.speed, 0, 65535));
#ifdef _WIN32
            DWORD written = 0;
            if (!::WriteFile(sfd, &mcu, sizeof(mcu), &written, nullptr) || written != sizeof(mcu)) close_serial();
#else
            if (::write(sfd, &mcu, sizeof(mcu)) < 0) close_serial();
#endif
        }
    }
} // namespace osw

