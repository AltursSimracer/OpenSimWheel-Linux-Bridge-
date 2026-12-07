#include <chrono>
#include <fstream>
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
        int fd_main = -1;
        int fd_ctrl = -1;
        std::string main_path;

        for (int idx = 0; idx < 64; ++idx) {
            std::string hname = "hidraw" + std::to_string(idx);
            std::string uev_path = "/sys/class/hidraw/" + hname + "/device/uevent";
            std::string rdesc_path = "/sys/class/hidraw/" + hname + "/device/report_descriptor";
            std::ifstream uev(uev_path);
            if (!uev.is_open()) continue;
            std::string txt((std::istreambuf_iterator<char>(uev)), std::istreambuf_iterator<char>());
            std::transform(txt.begin(), txt.end(), txt.begin(), [](unsigned char c){ return std::toupper(c); });
            if (txt.find("36E6") == std::string::npos || txt.find("4003") == std::string::npos) continue;

            std::ifstream rdesc(rdesc_path, std::ios::binary | std::ios::ate);
            if (!rdesc.is_open()) continue;
            std::streamsize sz = rdesc.tellg();

            std::string dev_path = "/dev/" + hname;
            if (sz >= 1000 && fd_main < 0) {
                fd_main = ::open(dev_path.c_str(), O_RDWR | O_NONBLOCK);
                main_path = dev_path;
            } else if (sz == 29 && fd_ctrl < 0) {
                fd_ctrl = ::open(dev_path.c_str(), O_RDWR | O_NONBLOCK);
            }
        }

        if (fd_main < 0) {
            if (fd_ctrl >= 0) ::close(fd_ctrl);
            return INVALID_SERIAL;
        }

        pxn_hid_fd_ = fd_main;

        // 1. Commuta la base VD10 in SimHub Mode (01 FD 0B + 01 81 02 su interfaccia 29 byte) e tienila aperta
        if (fd_ctrl >= 0) {
            pxn_ctrl_fd_ = fd_ctrl;
            std::array<uint8_t, 63> mode_pkt{};
            mode_pkt[0] = 0x01; mode_pkt[1] = 0xFD; mode_pkt[2] = 0x0B;
            ::write(pxn_ctrl_fd_, mode_pkt.data(), 63);
            std::this_thread::sleep_for(std::chrono::milliseconds(25));
            std::array<uint8_t, 63> ka_pkt{};
            ka_pkt[0] = 0x01; ka_pkt[1] = 0x81; ka_pkt[2] = 0x02;
            ::write(pxn_ctrl_fd_, ka_pkt.data(), 63);
            std::this_thread::sleep_for(std::chrono::milliseconds(30));
        }

        // 2. Sblocca il controller LED del GT ONE (0xD2 0x01 -> 0xD2 0x02 0x01 -> 0xD0 0x03)
        std::array<uint8_t, 64> init1{}; init1[0] = 0xD2; init1[1] = 0x01;
        std::array<uint8_t, 64> init2{}; init2[0] = 0xD2; init2[1] = 0x02; init2[2] = 0x01;
        std::array<uint8_t, 64> init3{}; init3[0] = 0xD0; init3[1] = 0x03;
        ::write(pxn_hid_fd_, init1.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        ::write(pxn_hid_fd_, init2.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        ::write(pxn_hid_fd_, init3.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(20));

        // 3. Accende subito i 18 pulsanti in BIANCO all'apertura
        std::array<uint8_t, 64> b1{}; b1[0] = 0xD1; b1[1] = 0x00; b1[2] = 0x0C; b1[3] = 0x11;
        std::array<uint8_t, 64> b2{}; b2[0] = 0xD1; b2[1] = 0x0C; b2[2] = 0x06; b2[3] = 0x11;
        for (int i = 0; i < 12; ++i) { b1[4+i*3] = 0xFF; b1[5+i*3] = 0xFF; b1[6+i*3] = 0xFF; }
        for (int i = 0; i < 6; ++i)  { b2[4+i*3] = 0xFF; b2[5+i*3] = 0xFF; b2[6+i*3] = 0xFF; }
        ::write(pxn_hid_fd_, b1.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        ::write(pxn_hid_fd_, b2.data(), 64);

        std::printf("[PXN GT ONE] Connesso e sbloccato su %s\n", main_path.c_str());
        return pxn_hid_fd_;
#endif
    }
    void MultiProtocolRouter::send_pxn_gt_one_leds(const DashState& dash_state) {
        static int last_leds = -1;
        static int smooth_rpm = 0;
        static int session_max_rpm = 7500;
        static auto last_usb_t = std::chrono::steady_clock::now();
        static auto last_hb_t = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();

        int raw_rpm = dash_state.rpm;
        if (raw_rpm <= 0) {
            smooth_rpm = 0;
            session_max_rpm = 7500;
        } else {
            if (smooth_rpm == 0 || std::abs(raw_rpm - smooth_rpm) < 1800) {
                smooth_rpm = raw_rpm;
            }
            if (dash_state.max_rpm > 4500 && dash_state.max_rpm < 18000) {
                session_max_rpm = std::max(session_max_rpm, dash_state.max_rpm);
            }
        }

        double ratio = (session_max_rpm > 2000 && smooth_rpm > 1200)
            ? (static_cast<double>(smooth_rpm - 1200) / static_cast<double>(session_max_rpm - 1200))
            : 0.0;
        double pct = std::clamp((ratio - 0.35) / 0.62, 0.0, 1.0);
        int active_leds = (smooth_rpm > 1200) ? static_cast<int>(std::round(pct * 15.0)) : 0;
        bool shift_flash = (pct >= 0.97) && ((std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() / 90) % 2 == 0);
        int state_key = shift_flash ? 99 : active_leds;

        bool changed = (state_key != last_leds);
        bool heartbeat = (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_hb_t).count() >= 400);
        if (!changed && !heartbeat) return;
        if (changed && !heartbeat && std::chrono::duration_cast<std::chrono::milliseconds>(now - last_usb_t).count() < 75) return;

        last_leds = state_key;
        last_usb_t = now;
        last_hb_t = now;

        SerialHandle h = get_pxn_hid_fd();
        if (h == INVALID_SERIAL) return;

#ifndef _WIN32
        static auto last_keepalive = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_keepalive).count() >= 1200) {
            last_keepalive = now;
            if (pxn_ctrl_fd_ != INVALID_SERIAL) {
                std::array<uint8_t, 63> ka_pkt{};
                ka_pkt[0] = 0x01; ka_pkt[1] = 0x81; ka_pkt[2] = 0x02;
                ::write(pxn_ctrl_fd_, ka_pkt.data(), 63);
            }
        }
#endif

        std::array<uint8_t, 64> rep_rpm{};
        rep_rpm[0] = 0xD1; rep_rpm[1] = 0x00; rep_rpm[2] = 0x0F; rep_rpm[3] = 0x01;
        for (int i = 0; i < 15; ++i) {
            const std::size_t off = 4 + static_cast<std::size_t>(i) * 3;
            if (shift_flash) {
                rep_rpm[off] = 0x00; rep_rpm[off+1] = 0x40; rep_rpm[off+2] = 0xFF;
            } else if (i < active_leds) {
                if (i < 5)       { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0xC0; rep_rpm[off+2] = 0x00; }
                else if (i < 10) { rep_rpm[off] = 0xE0; rep_rpm[off+1] = 0x00; rep_rpm[off+2] = 0x00; }
                else             { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0x50; rep_rpm[off+2] = 0xFF; }
            }
        }
#ifdef _WIN32
        DWORD w = 0; ::WriteFile(h, rep_rpm.data(), 64, &w, nullptr);
#else
        if (::write(h, rep_rpm.data(), 64) < 0) { close_pxn_hid(); return; }
#endif
        // Mantiene i 18 tasti fissi in BIANCO ad ogni heartbeat (impedisce il ritorno ad arancione)
        if (heartbeat) {
            std::array<uint8_t, 64> b1{}; b1[0] = 0xD1; b1[1] = 0x00; b1[2] = 0x0C; b1[3] = 0x11;
            std::array<uint8_t, 64> b2{}; b2[0] = 0xD1; b2[1] = 0x0C; b2[2] = 0x06; b2[3] = 0x11;
            for (int i = 0; i < 12; ++i) { b1[4+i*3] = 0xFF; b1[5+i*3] = 0xFF; b1[6+i*3] = 0xFF; }
            for (int i = 0; i < 6; ++i)  { b2[4+i*3] = 0xFF; b2[5+i*3] = 0xFF; b2[6+i*3] = 0xFF; }
#ifdef _WIN32
            ::WriteFile(h, b1.data(), 64, &w, nullptr);
            ::WriteFile(h, b2.data(), 64, &w, nullptr);
#else
            ::write(h, b1.data(), 64);
            ::write(h, b2.data(), 64);
#endif
        }
    }

    void MultiProtocolRouter::send_frame(const UdpSocket& out_sock, const std::string& ip_display, uint16_t porta_display,
                                         const DashState& dash_state, const std::vector<std::vector<uint8_t>>& f1_packets) {
        static auto last_send = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_send).count() < 50) return;
        last_send = now;
        frame_ = (frame_ + 1) & 0xFFFFFFFF;
        if (enable_usb_hid_) send_pxn_gt_one_leds(dash_state);
        if (enable_f1_udp_ && !ip_display.empty() && !f1_packets.empty()) {
            for (const auto& pkt : f1_packets) out_sock.send_to(pkt, ip_display, porta_display);
        }
        static auto last_uno_t = std::chrono::steady_clock::now(); auto now_uno = std::chrono::steady_clock::now(); if (enable_open_json_udp_ && !ip_display.empty() && std::chrono::duration_cast<std::chrono::milliseconds>(now_uno - last_uno_t).count() >= 100) { last_uno_t = now_uno;
            char json_buf[512];
            int len = std::snprintf(json_buf, sizeof(json_buf),
                "{\"protocol\":\"OSW_OPEN_TELEMETRY_V1\",\"gear\":\"%s\",\"speed\":%d,\"rpm\":%d,\"max_rpm\":%d,\"fuel\":%.1f,\"fuel_laps\":%.0f,\"flag\":\"%s\",\"drs\":%d,\"abs\":%d,\"tc\":%d,\"bias\":%.1f,\"cur_lap\":%.3f,\"last_lap\":%.3f,\"best_lap\":%.3f,\"s1\":%.3f,\"s2\":%.3f,\"pos\":%d,\"lap\":%d,\"tfl\":%.0f,\"tfr\":%.0f,\"trl\":%.0f,\"trr\":%.0f,\"pfl\":%.1f,\"pfr\":%.1f,\"prl\":%.1f,\"prr\":%.1f}",
                dash_state.gear.c_str(), dash_state.speed, dash_state.rpm, dash_state.max_rpm,
                dash_state.fuel, dash_state.fuel_laps, dash_state.flag.c_str(),
                dash_state.drs, dash_state.abs, dash_state.tc, dash_state.bias,
                dash_state.cur_lap, dash_state.last_lap, dash_state.best_lap, dash_state.s1, dash_state.s2,
                dash_state.pos, dash_state.lap,
                dash_state.tyre_fl, dash_state.tyre_fr, dash_state.tyre_rl, dash_state.tyre_rr,
                dash_state.tyre_press[0], dash_state.tyre_press[1], dash_state.tyre_press[2], dash_state.tyre_press[3]);
            if (len > 0 && len < static_cast<int>(sizeof(json_buf))) out_sock.send_to(json_buf, static_cast<size_t>(len), ip_display, open_json_port_);
        }
        SerialHandle sfd = enable_serial_ ? get_serial_fd() : INVALID_SERIAL;
        if (sfd != INVALID_SERIAL && (frame_ % 3 == 0) && std::chrono::steady_clock::now() >= ser_ready_after_) {
            McuSerialFrame mcu{};
            mcu.rpm = static_cast<uint16_t>(std::clamp(dash_state.rpm, 0, 65535));
            mcu.max_rpm = static_cast<uint16_t>(std::clamp(dash_state.max_rpm, 1, 65535));
            mcu.speed = static_cast<uint16_t>(std::clamp(dash_state.speed, 0, 65535));
            if (dash_state.gear == "R" || dash_state.gear == "-1") mcu.gear = 255;
            else if (dash_state.gear == "N" || dash_state.gear.empty()) mcu.gear = 0;
            else {
                try { mcu.gear = static_cast<uint8_t>(std::clamp(std::stoi(dash_state.gear), 0, 254)); }
                catch (...) { mcu.gear = 0; }
            }
            mcu.ers_pct = static_cast<uint8_t>(std::clamp(static_cast<int>(std::round(dash_state.ers)), 0, 100));
            mcu.ers_flags = static_cast<uint8_t>((dash_state.ers_active > 0 ? 1 : 0) | (dash_state.ers_charging > 0 ? 2 : 0) | (dash_state.drs > 0 ? 4 : 0));
#ifdef _WIN32
            DWORD written = 0;
            if (!::WriteFile(sfd, &mcu, sizeof(mcu), &written, nullptr) || written != sizeof(mcu)) close_serial();
#else
            if (::write(sfd, &mcu, sizeof(mcu)) < 0) close_serial();
#endif
        }
    }
} // namespace osw

