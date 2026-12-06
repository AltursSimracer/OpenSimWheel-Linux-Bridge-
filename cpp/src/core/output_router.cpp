#include <thread>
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
            if (::ioctl(fd, HIDIOCGRAWINFO, &info) >= 0 && info.vendor == 0x36E6 && info.product == 0x4003 && ::ioctl(fd, HIDIOCGRDESCSIZE, &desc_size) >= 0 && desc_size >= 1000) {
                ::closedir(dir);
                pxn_hid_fd_ = fd;
                // 0. Commuta la base VD10 in SimHub Mode (interfaccia controllo 29 byte: 01 FD 0B)
                DIR* cdir = ::opendir("/dev");
                if (cdir) {
                    struct dirent* cent = nullptr;
                    while ((cent = ::readdir(cdir)) != nullptr) {
                        if (std::strncmp(cent->d_name, "hidraw", 6) != 0) continue;
                        std::string cpath = std::string("/dev/") + cent->d_name;
                        int cfd = ::open(cpath.c_str(), O_RDWR | O_NONBLOCK);
                        if (cfd < 0) continue;
                        hidraw_devinfo cinfo{}; int csz = 0;
                        if (::ioctl(cfd, HIDIOCGRAWINFO, &cinfo) >= 0 && cinfo.vendor == 0x36E6 && cinfo.product == 0x4003 && ::ioctl(cfd, HIDIOCGRDESCSIZE, &csz) >= 0 && csz == 29) {
                            std::array<uint8_t, 63> mode_pkt{};
                            mode_pkt[0] = 0x01; mode_pkt[1] = 0xFD; mode_pkt[2] = 0x0B;
                            ::write(cfd, mode_pkt.data(), 63);
                            ::close(cfd);
                            std::this_thread::sleep_for(std::chrono::milliseconds(50));
                            break;
                        }
                        ::close(cfd);
                    }
                    ::closedir(cdir);
                }
                // Handshake SimHub-exact per sbloccare la modalita LED esterni sul PXN GT ONE
                std::array<uint8_t, 64> init1{}; init1[0] = 0xD2; init1[1] = 0x01;
                std::array<uint8_t, 64> init2{}; init2[0] = 0xD2; init2[1] = 0x02; init2[2] = 0x01;
                std::array<uint8_t, 64> init3{}; init3[0] = 0xD0; init3[1] = 0x03;
                ::write(pxn_hid_fd_, init1.data(), 64);
                std::this_thread::sleep_for(std::chrono::milliseconds(15));
                ::write(pxn_hid_fd_, init2.data(), 64);
                std::this_thread::sleep_for(std::chrono::milliseconds(15));
                ::write(pxn_hid_fd_, init3.data(), 64);
                std::this_thread::sleep_for(std::chrono::milliseconds(15));
                // Imposta subito i 18 pulsanti in bianco all'avvio del bridge
                std::array<uint8_t, 64> b1{}; b1[0] = 0xD1; b1[1] = 0x00; b1[2] = 0x0C; b1[3] = 0x11;
                std::array<uint8_t, 64> b2{}; b2[0] = 0xD1; b2[1] = 0x0C; b2[2] = 0x06; b2[3] = 0x11;
                for (int i = 0; i < 12; ++i) { b1[4+i*3] = 0xC0; b1[5+i*3] = 0xC0; b1[6+i*3] = 0xC0; }
                for (int i = 0; i < 6; ++i)  { b2[4+i*3] = 0xC0; b2[5+i*3] = 0xC0; b2[6+i*3] = 0xC0; }
                ::write(pxn_hid_fd_, b1.data(), 64);
                ::write(pxn_hid_fd_, b2.data(), 64);
                std::printf("[PXN GT ONE] Connesso e sbloccato su %s\n", path.c_str());
                return pxn_hid_fd_;
            }
            ::close(fd);
        }
        ::closedir(dir);
        return INVALID_SERIAL;
#endif
    }
    void MultiProtocolRouter::send_pxn_gt_one_leds(const DashState& dash_state) {
        static auto last_led_send = std::chrono::steady_clock::now() - std::chrono::milliseconds(100);
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_led_send).count() < 50) return;
        last_led_send = now;

        SerialHandle h = get_pxn_hid_fd();
        if (h == INVALID_SERIAL) return;

        double pct = (dash_state.led_pct > 0)
            ? (static_cast<double>(dash_state.led_pct) / 100.0)
            : ((dash_state.max_rpm > 0 && dash_state.rpm > 0) ? ((static_cast<double>(dash_state.rpm) / dash_state.max_rpm - 0.55) / 0.43) : 0.0);
        pct = std::clamp(pct, 0.0, 1.0);

        int active_leds = static_cast<int>(std::round(pct * 15.0));
        bool shift_flash = (pct >= 0.96) && ((frame_ / 3) % 2 == 0);

        // Pacchetto 1: 15 LED RPM (d1 00 0f 01 + 15xRGB dall'offset 4)
        std::array<uint8_t, 64> rep_rpm{};
        rep_rpm[0] = 0xD1; rep_rpm[1] = 0x00; rep_rpm[2] = 0x0F; rep_rpm[3] = 0x01;
        for (int i = 0; i < 15; ++i) {
            const std::size_t off = 4 + static_cast<std::size_t>(i) * 3;
            if (shift_flash) { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0x40; rep_rpm[off+2] = 0xFF; }
            else if (i < active_leds) {
                if (i < 5)       { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0xB0; rep_rpm[off+2] = 0x00; }
                else if (i < 10) { rep_rpm[off] = 0xD0; rep_rpm[off+1] = 0x80; rep_rpm[off+2] = 0x00; }
                else             { rep_rpm[off] = 0xE0; rep_rpm[off+1] = 0x00; rep_rpm[off+2] = 0x00; }
            }
        }

        // Calcolo colore dinamico per i 18 pulsanti frontali (Bandiere FIA, DRS/ERS, Riserva Fuel)
        uint8_t btn_r = 0xC0, btn_g = 0xC0, btn_b = 0xC0; // Base ciano/blu
        const bool blink_fast = ((frame_ / 4) % 2 == 0);
        const bool blink_slow = ((frame_ / 8) % 2 == 0);

        if (dash_state.flag.find("yellow") != std::string::npos) {
            btn_r = blink_fast ? 0xFF : 0x20; btn_g = blink_fast ? 0xB0 : 0x15; btn_b = 0x00;
        } else if (dash_state.flag.find("blue") != std::string::npos) {
            btn_r = 0x00; btn_g = blink_fast ? 0x50 : 0x05; btn_b = blink_fast ? 0xFF : 0x25;
        } else if (dash_state.flag.find("red") != std::string::npos || dash_state.flag.find("black") != std::string::npos) {
            btn_r = blink_fast ? 0xFF : 0x20; btn_g = 0x00; btn_b = 0x00;
        } else if (dash_state.flag.find("green") != std::string::npos) {
            btn_r = 0x00; btn_g = 0xC0; btn_b = 0x20;
        } else if (dash_state.flag.find("white") != std::string::npos) {
            btn_r = 0xC0; btn_g = 0xC0; btn_b = 0xC0;
        } else if (dash_state.drs > 0 || dash_state.ers_active > 0) {
            btn_r = 0x00; btn_g = 0xE0; btn_b = 0x30; // DRS / Boost attivo
        } else if (dash_state.drs_avail > 0) {
            btn_r = 0x00; btn_g = 0x90; btn_b = 0x70; // DRS disponibile
        } else if (dash_state.fuel_laps > 0.05 && dash_state.fuel_laps < 2.0) {
            btn_r = blink_slow ? 0xFF : 0x40; btn_g = blink_slow ? 0x55 : 0x10; btn_b = 0x00; // Riserva carburante (< 2 giri)
        }

        // Pacchetto 2 e 3: 18 LED pulsanti (d1 00 0c 11 + d1 0c 06 11)
        std::array<uint8_t, 64> rep_btn1{};
        rep_btn1[0] = 0xD1; rep_btn1[1] = 0x00; rep_btn1[2] = 0x0C; rep_btn1[3] = 0x11;
        for (int i = 0; i < 12; ++i) {
            const std::size_t off = 4 + static_cast<std::size_t>(i) * 3;
            rep_btn1[off] = btn_r; rep_btn1[off+1] = btn_g; rep_btn1[off+2] = btn_b;
        }

        std::array<uint8_t, 64> rep_btn2{};
        rep_btn2[0] = 0xD1; rep_btn2[1] = 0x0C; rep_btn2[2] = 0x06; rep_btn2[3] = 0x11;
        for (int i = 0; i < 6; ++i) {
            const std::size_t off = 4 + static_cast<std::size_t>(i) * 3;
            rep_btn2[off] = btn_r; rep_btn2[off+1] = btn_g; rep_btn2[off+2] = btn_b;
        }

        static uint8_t prev_r = 0xFF, prev_g = 0xFF, prev_b = 0xFF;
        static int btn_refresh_cnt = 0;
        bool update_btns = (btn_r != prev_r || btn_g != prev_g || btn_b != prev_b || (++btn_refresh_cnt >= 40));
        if (update_btns) {
            prev_r = btn_r; prev_g = btn_g; prev_b = btn_b;
            btn_refresh_cnt = 0;
        }

#ifdef _WIN32
        DWORD written = 0;
        if (!::WriteFile(h, rep_rpm.data(), 64, &written, nullptr) || written != 64) { close_pxn_hid(); return; }
        if (update_btns) {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            ::WriteFile(h, rep_btn1.data(), 64, &written, nullptr);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            ::WriteFile(h, rep_btn2.data(), 64, &written, nullptr);
        }
#else
        if (::write(h, rep_rpm.data(), 64) < 0) { close_pxn_hid(); return; }
        if (update_btns) {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            ::write(h, rep_btn1.data(), 64);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            ::write(h, rep_btn2.data(), 64);
        }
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

