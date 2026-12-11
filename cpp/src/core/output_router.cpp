#include "osw/ini_config.hpp"
#include <chrono>
#include <fstream>
#include <thread>
#include "osw/output_router.hpp"
#include "osw/net_scanner.hpp"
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
    #include <linux/joystick.h>
#endif

namespace osw {

    MultiProtocolRouter::~MultiProtocolRouter() {
        close_serial();
#ifndef _WIN32
        if (pxn_ctrl_fd_ != INVALID_SERIAL) {
            std::array<uint8_t, 63> off_simhub{};
            off_simhub[0] = 0x01; off_simhub[1] = 0x13; off_simhub[2] = 0x04;
            off_simhub[3] = 0x01; off_simhub[4] = 0x01; off_simhub[5] = 0x01; off_simhub[6] = 0x00;
            ::write(pxn_ctrl_fd_, off_simhub.data(), 63);
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
#endif
        close_pxn_hid();
        close_wheel_hid();
    }

    void MultiProtocolRouter::close_wheel_hid() {
        if (wheel_hid_fd_ != INVALID_SERIAL) {
#ifdef _WIN32
            ::CloseHandle(wheel_hid_fd_);
#else
            ::close(wheel_hid_fd_);
#endif
            wheel_hid_fd_ = INVALID_SERIAL;
        }
        wheel_brand_ = WheelBrand::NONE;
    }

    SerialHandle MultiProtocolRouter::get_wheel_hid_fd() {
        if (wheel_hid_fd_ != INVALID_SERIAL) return wheel_hid_fd_;
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration<double>(now - wheel_last_try_).count() < 3.0) return INVALID_SERIAL;
        wheel_last_try_ = now;
#ifndef _WIN32
        for (int idx = 0; idx < 64; ++idx) {
            std::string hname = "hidraw" + std::to_string(idx);
            std::ifstream uev("/sys/class/hidraw/" + hname + "/device/uevent");
            if (!uev.is_open()) continue;
            std::string txt((std::istreambuf_iterator<char>(uev)), std::istreambuf_iterator<char>());
            std::transform(txt.begin(), txt.end(), txt.begin(), [](unsigned char c){ return std::toupper(c); });

            WheelBrand detected = WheelBrand::NONE;
            const char* brand_name = "";
            if (txt.find("046D") != std::string::npos &&
                (txt.find("C24F") != std::string::npos || txt.find("C260") != std::string::npos ||
                 txt.find("C262") != std::string::npos || txt.find("C266") != std::string::npos ||
                 txt.find("C26E") != std::string::npos || txt.find("C268") != std::string::npos)) {
                detected = WheelBrand::LOGITECH; brand_name = "Logitech G-Series";
            } else if (txt.find("0EB7") != std::string::npos) {
                detected = WheelBrand::FANATEC; brand_name = "Fanatec CSL/ClubSport/Podium";
            } else if (txt.find("346E") != std::string::npos) {
                detected = WheelBrand::MOZA; brand_name = "Moza Racing";
            } else if (txt.find("3670") != std::string::npos ||
                       (txt.find("0483") != std::string::npos && txt.find("SIMAGIC") != std::string::npos)) {
                detected = WheelBrand::SIMAGIC; brand_name = "Simagic";
            }

            if (detected != WheelBrand::NONE) {
                std::string dev_path = "/dev/" + hname;
                int fd = ::open(dev_path.c_str(), O_RDWR | O_NONBLOCK);
                if (fd >= 0) {
                    wheel_hid_fd_ = fd;
                    wheel_brand_ = detected;
                    std::printf("[MULTI-WHEEL HID] %s connesso su %s\n", brand_name, dev_path.c_str());
                    return wheel_hid_fd_;
                }
            }
        }
#endif
        return INVALID_SERIAL;
    }

    void MultiProtocolRouter::send_multi_wheel_leds(const DashState& dash_state) {
        SerialHandle h = get_wheel_hid_fd();
        if (h == INVALID_SERIAL || wheel_brand_ == WheelBrand::NONE) return;

        double pct = (dash_state.led_pct > 0)
            ? (std::clamp(dash_state.led_pct, 0, 100) / 100.0)
            : (dash_state.max_rpm > 0 ? std::clamp(static_cast<double>(dash_state.rpm) / dash_state.max_rpm, 0.0, 1.0) : 0.0);

#ifndef _WIN32
        if (wheel_brand_ == WheelBrand::LOGITECH) {
            // Logitech G29/G920/G923/G Pro HID LED command (5 coppie simmetriche = bitmask 0x01..0x1F)
            int pairs = static_cast<int>(std::round(pct * 5.0));
            uint8_t mask = (pairs > 0) ? static_cast<uint8_t>((1 << pairs) - 1) : 0x00;
            std::array<uint8_t, 8> rep{0x00, 0xF8, 0x12, mask, 0x00, 0x00, 0x00, 0x00};
            if (::write(h, rep.data(), rep.size()) < 0 && errno != EAGAIN) close_wheel_hid();
        } else if (wheel_brand_ == WheelBrand::FANATEC) {
            // Fanatec 9-LED RevStripe + Display 7-segmenti
            int leds_on = static_cast<int>(std::round(pct * 9.0));
            uint16_t led_mask = (leds_on > 0) ? static_cast<uint16_t>((1 << leds_on) - 1) : 0;
            std::array<uint8_t, 8> rep{0x01, 0xF8, 0x09,
                static_cast<uint8_t>(led_mask & 0xFF),
                static_cast<uint8_t>((led_mask >> 8) & 0x01), 0x00, 0x00, 0x00};
            if (::write(h, rep.data(), rep.size()) < 0 && errno != EAGAIN) close_wheel_hid();
        } else if (wheel_brand_ == WheelBrand::MOZA || wheel_brand_ == WheelBrand::SIMAGIC) {
            // Moza / Simagic 10-LED RGB bar
            int leds_on = static_cast<int>(std::round(pct * 10.0));
            uint16_t led_mask = (leds_on > 0) ? static_cast<uint16_t>((1 << leds_on) - 1) : 0;
            std::array<uint8_t, 16> rep{};
            rep[0] = 0x01; rep[1] = 0x10;
            rep[2] = static_cast<uint8_t>(led_mask & 0xFF);
            rep[3] = static_cast<uint8_t>((led_mask >> 8) & 0x03);
            if (::write(h, rep.data(), rep.size()) < 0 && errno != EAGAIN) close_wheel_hid();
        }
#endif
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
        if (enable_usb_hid_) {
            get_pxn_hid_fd();
        }
        if (enable_serial_ && !serial_port_.empty()) {
            get_serial_fd();
        }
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
#ifndef _WIN32
        if (pxn_ctrl_fd_ != INVALID_SERIAL) {
            ::close(pxn_ctrl_fd_);
            pxn_ctrl_fd_ = INVALID_SERIAL;
        }
#endif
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

            std::ifstream rdesc(rdesc_path, std::ios::binary);
            if (!rdesc.is_open()) continue;
            std::string rbytes((std::istreambuf_iterator<char>(rdesc)), std::istreambuf_iterator<char>());
            size_t sz = rbytes.size();

            std::string dev_path = "/dev/" + hname;
            if ((txt.find("/INPUT0") != std::string::npos || sz >= 1000) && fd_main < 0) {
                fd_main = ::open(dev_path.c_str(), O_RDWR | O_NONBLOCK);
                main_path = dev_path;
            } else if ((txt.find("/INPUT2") != std::string::npos || sz == 29) && fd_ctrl < 0) {
                fd_ctrl = ::open(dev_path.c_str(), O_RDWR | O_NONBLOCK);
            }
        }

        if (fd_main < 0) {
            if (fd_ctrl >= 0) ::close(fd_ctrl);
            return INVALID_SERIAL;
        }

        pxn_hid_fd_ = fd_main;

        auto drain_hid = [](int fd) {
            std::array<uint8_t, 64> tmp{};
            while (::read(fd, tmp.data(), tmp.size()) > 0) {}
        };

        // 1. Commuta la base VD10 in SimHub Mode ufficiale (VDparser::writeSimHubEnabled: 01 13 04 01 01 01 01)
        if (fd_ctrl >= 0) {
            pxn_ctrl_fd_ = fd_ctrl;
            std::array<uint8_t, 63> mode_pkt{};
            mode_pkt[0] = 0x01; mode_pkt[1] = 0x13; mode_pkt[2] = 0x04;
            mode_pkt[3] = 0x01; mode_pkt[4] = 0x01; mode_pkt[5] = 0x01; mode_pkt[6] = 0x01;
            ::write(pxn_ctrl_fd_, mode_pkt.data(), 63);
            std::this_thread::sleep_for(std::chrono::milliseconds(35));
            drain_hid(pxn_ctrl_fd_);

            std::array<uint8_t, 63> ka_pkt{};
            ka_pkt[0] = 0x01; ka_pkt[1] = 0x81; ka_pkt[2] = 0x02;
            ::write(pxn_ctrl_fd_, ka_pkt.data(), 63);
            std::this_thread::sleep_for(std::chrono::milliseconds(35));
            drain_hid(pxn_ctrl_fd_);
        }

        // 2. Sblocca il controller LED del GT ONE (0xD2 0x01 -> 0xD2 0x02 0x01 -> 0xD0 0x03)
        std::array<uint8_t, 64> init1{}; init1[0] = 0xD2; init1[1] = 0x01;
        std::array<uint8_t, 64> init2{}; init2[0] = 0xD2; init2[1] = 0x02; init2[2] = 0x01;
        std::array<uint8_t, 64> init3{}; init3[0] = 0xD0; init3[1] = 0x03;
        ::write(pxn_hid_fd_, init1.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        drain_hid(pxn_hid_fd_);
        ::write(pxn_hid_fd_, init2.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        drain_hid(pxn_hid_fd_);
        ::write(pxn_hid_fd_, init3.data(), 64);
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        drain_hid(pxn_hid_fd_);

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
    
#ifndef _WIN32
    static double read_linux_throttle_pct() {
        static int js_fd = -1;
        static double throttle_pct = 0.0;
        static auto last_scan = std::chrono::steady_clock::now() - std::chrono::seconds(10);
        auto now = std::chrono::steady_clock::now();

        if (js_fd < 0 && std::chrono::duration_cast<std::chrono::seconds>(now - last_scan).count() >= 2) {
            last_scan = now;
            for (int i = 0; i < 8; ++i) {
                std::string name_path = "/sys/class/input/js" + std::to_string(i) + "/device/name";
                std::ifstream nf(name_path);
                std::string dev_name;
                if (nf && std::getline(nf, dev_name)) {
                    if (dev_name.find("Pedal") != std::string::npos || dev_name.find("pedal") != std::string::npos || dev_name.find("Thrustmaster") != std::string::npos) {
                        std::string dev_path = "/dev/input/js" + std::to_string(i);
                        int fd = ::open(dev_path.c_str(), O_RDONLY | O_NONBLOCK);
                        if (fd >= 0) {
                            js_fd = fd;
                            throttle_pct = 0.0;
                            break;
                        }
                    }
                }
            }
        }

        if (js_fd >= 0) {
            struct js_event ev{};
            while (true) {
                ssize_t n = ::read(js_fd, &ev, sizeof(ev));
                if (n == sizeof(ev)) {
                    if ((ev.type & ~JS_EVENT_INIT) == JS_EVENT_AXIS && ev.number == 0) {
                        throttle_pct = std::clamp((static_cast<double>(ev.value) + 32767.0) / 65534.0, 0.0, 1.0);
                    }
                } else {
                    if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
                        ::close(js_fd);
                        js_fd = -1;
                        throttle_pct = 0.0;
                    }
                    break;
                }
            }
        }
        return throttle_pct;
    }
#endif

    void MultiProtocolRouter::send_pxn_gt_one_leds(const DashState& dash_state) {
        static auto last_led_send = std::chrono::steady_clock::now() - std::chrono::milliseconds(100);
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_led_send).count() < 16) return;
        last_led_send = now;

        SerialHandle h = get_pxn_hid_fd();
        if (h == INVALID_SERIAL) return;

#ifndef _WIN32
        static auto last_keepalive = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_keepalive).count() >= 2000) {
            last_keepalive = now;
            if (pxn_ctrl_fd_ != INVALID_SERIAL) {
                std::array<uint8_t, 63> ka_pkt{};
                ka_pkt[0] = 0x01; ka_pkt[1] = 0x81; ka_pkt[2] = 0x02;
                ::write(pxn_ctrl_fd_, ka_pkt.data(), 63);
                std::array<uint8_t, 64> tmp{};
                while (::read(pxn_ctrl_fd_, tmp.data(), tmp.size()) > 0) {}
            }
        }
#endif

        double pct = 0.0;
#ifndef _WIN32
        double pedal_pct = read_linux_throttle_pct();
#else
        double pedal_pct = 0.0;
#endif
        if (dash_state.led_pct > 0 || dash_state.rpm > 0) {
            pct = (dash_state.led_pct > 0)
                ? (static_cast<double>(dash_state.led_pct) / 100.0)
                : ((static_cast<double>(dash_state.rpm) / std::max(1000, dash_state.max_rpm) - 0.28) / 0.49);
        } else if (pedal_pct > 0.01) {
            pct = pedal_pct;
        } else if (false) {
            pct = (static_cast<double>(dash_state.rpm) / dash_state.max_rpm - 0.28) / 0.49;
        }
        pct = std::clamp(pct, 0.0, 1.0);

        static int shift_pct_cfg = []() {
            osw::IniConfig c;
            if (c.load("config.ini")) return std::clamp(c.get_int("NETWORK", "SHIFT_PCT", 94), 85, 99);
            return 94;
        }();
        double shift_ratio = shift_pct_cfg / 94.0;
        double adj_pct = std::clamp(pct / shift_ratio, 0.0, 1.0);
        int active_leds = static_cast<int>(std::round(adj_pct * 15.0));
        auto ms_now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        bool shift_flash = (adj_pct >= 0.985) && ((ms_now / 90) % 2 == 0);

        const bool flag_yellow = (dash_state.flag.find("yellow") != std::string::npos);
        const bool flag_blue   = (dash_state.flag.find("blue") != std::string::npos);
        const bool flag_red    = (dash_state.flag.find("red") != std::string::npos || dash_state.flag.find("black") != std::string::npos);
        const bool edge_flag_blink = ((frame_ / 4) % 2 == 0);

        // Pacchetto 1: 15 LED RPM (d1 00 0f 01 + 15xRGB dall'offset 4)
        std::array<uint8_t, 64> rep_rpm{};
        rep_rpm[0] = 0xD1; rep_rpm[1] = 0x00; rep_rpm[2] = 0x0F; rep_rpm[3] = 0x01;
        for (int i = 0; i < 15; ++i) {
            const std::size_t off = 4 + static_cast<std::size_t>(i) * 3;
            if ((i == 0 || i == 14) && (flag_yellow || flag_blue || flag_red)) {
                if (edge_flag_blink) {
                    if (flag_yellow)    { rep_rpm[off] = 0xFF; rep_rpm[off+1] = 0xB0; rep_rpm[off+2] = 0x00; }
                    else if (flag_blue) { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0x50; rep_rpm[off+2] = 0xFF; }
                    else                { rep_rpm[off] = 0xFF; rep_rpm[off+1] = 0x00; rep_rpm[off+2] = 0x00; }
                }
            } else if (shift_flash) { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0x40; rep_rpm[off+2] = 0xFF; }
            else if (i < active_leds) {
                if (i < 5)       { rep_rpm[off] = 0x00; rep_rpm[off+1] = 0xB0; rep_rpm[off+2] = 0x00; }
                else if (i < 10) { rep_rpm[off] = 0xE0; rep_rpm[off+1] = 0x00; rep_rpm[off+2] = 0x00; }
                else             { rep_rpm[off] = 0x10; rep_rpm[off+1] = 0x40; rep_rpm[off+2] = 0xFF; }
            }
        }

        // Calcolo colore dinamico per i 18 pulsanti frontali (Bandiere FIA, DRS/ERS, Riserva Fuel)
        uint8_t btn_r = 0xFF, btn_g = 0xFF, btn_b = 0xFF; // Bianco puro di base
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

        static uint8_t prev_r = 0x00, prev_g = 0x00, prev_b = 0x00;
        static int btn_refresh_cnt = 0;
        bool update_btns = (btn_r != prev_r || btn_g != prev_g || btn_b != prev_b || (++btn_refresh_cnt >= 120));
        if (update_btns) {
            prev_r = btn_r; prev_g = btn_g; prev_b = btn_b;
            btn_refresh_cnt = 0;
        }

#ifdef _WIN32
        DWORD written = 0;
        if (!::WriteFile(h, rep_rpm.data(), 64, &written, nullptr) || written != 64) { close_pxn_hid(); return; }
        if (update_btns) {
            std::this_thread::sleep_for(std::chrono::milliseconds(12));
            ::WriteFile(h, rep_btn1.data(), 64, &written, nullptr);
            std::this_thread::sleep_for(std::chrono::milliseconds(12));
            ::WriteFile(h, rep_btn2.data(), 64, &written, nullptr);
        }
#else
        auto drain_hid = [](int fd) {
            std::array<uint8_t, 64> tmp{};
            while (::read(fd, tmp.data(), tmp.size()) > 0) {}
        };
        if (::write(h, rep_rpm.data(), 64) < 0) { close_pxn_hid(); return; }
        drain_hid(h);
        if (update_btns) {
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
            ::write(h, rep_btn1.data(), 64);
            drain_hid(h);
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
            ::write(h, rep_btn2.data(), 64);
            drain_hid(h);
        }
#endif
    }

    void MultiProtocolRouter::clear_pxn_gt_one_leds() {
        SerialHandle h = pxn_hid_fd_;
        if (h != INVALID_SERIAL) {
            std::array<uint8_t, 64> off_rpm{};
            off_rpm[0] = 0xD1; off_rpm[1] = 0x00; off_rpm[2] = 0x0F; off_rpm[3] = 0x01;
            std::array<uint8_t, 64> off_b1{};
            off_b1[0] = 0xD1; off_b1[1] = 0x00; off_b1[2] = 0x0C; off_b1[3] = 0x11;
            std::array<uint8_t, 64> off_b2{};
            off_b2[0] = 0xD1; off_b2[1] = 0x0C; off_b2[2] = 0x06; off_b2[3] = 0x11;
#ifdef _WIN32
            DWORD written = 0;
            ::WriteFile(h, off_rpm.data(), 64, &written, nullptr);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ::WriteFile(h, off_b1.data(), 64, &written, nullptr);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ::WriteFile(h, off_b2.data(), 64, &written, nullptr);
#else
            ::write(h, off_rpm.data(), 64);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ::write(h, off_b1.data(), 64);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            ::write(h, off_b2.data(), 64);
#endif
        }
        close_pxn_hid();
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
        std::string target_dev = serial_port_;
        if (target_dev == "auto" || target_dev == "AUTO") {
            const std::array<const char*, 4> candidates{"/dev/ttyACM0", "/dev/ttyACM1", "/dev/ttyUSB0", "/dev/ttyUSB1"};
            target_dev.clear();
            for (const char* cand : candidates) {
                if (::access(cand, F_OK) == 0) { target_dev = cand; break; }
            }
            if (target_dev.empty()) return INVALID_SERIAL;
        }
        int fd = ::open(target_dev.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK);
        if (fd < 0) return INVALID_SERIAL;
        struct termios tty{};
        if (::tcgetattr(fd, &tty) == 0) {
            ::cfmakeraw(&tty);
            ::cfsetispeed(&tty, B115200);
            ::cfsetospeed(&tty, B115200);
            tty.c_cflag |= (CLOCAL | CREAD | CS8);
            tty.c_cflag &= ~(PARENB | CSTOPB | CRTSCTS);
            ::tcsetattr(fd, TCSANOW, &tty);
        }
        int modem_bits = TIOCM_DTR | TIOCM_RTS;
        ::ioctl(fd, TIOCMBIS, &modem_bits);
        ::tcflush(fd, TCIOFLUSH);
        ser_ready_after_ = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
        serial_fd_ = fd;
        std::printf("[ARDUINO DISPLAY] Connesso su %s @ %d baud\n", target_dev.c_str(), serial_baud_);
        return serial_fd_;
#endif
    }

    void MultiProtocolRouter::send_frame(const UdpSocket& out_sock, const std::string& ip_display, uint16_t porta_display,
                                         const DashState& dash_state, const std::vector<std::vector<uint8_t>>& f1_packets) {
        static auto last_send = std::chrono::steady_clock::now();
        auto now = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last_send).count() < 35) return;
        last_send = now;
        frame_ = (frame_ + 1) & 0xFFFFFFFF;
        if (enable_usb_hid_) {
            send_pxn_gt_one_leds(dash_state);
            send_multi_wheel_leds(dash_state);
        }
        std::string target_ip = ip_display;
        if (target_ip.empty()) {
            std::string local_ip = rileva_ip_pc();
            size_t dot = local_ip.rfind('.');
            if (local_ip != "127.0.0.1" && dot != std::string::npos) {
                target_ip = local_ip.substr(0, dot) + ".255";
            }
        }
        if (enable_f1_udp_ && !f1_packets.empty()) {
            for (const auto& pkt : f1_packets) {
                out_sock.send_to(pkt, "127.0.0.1", porta_display);
                if (!target_ip.empty() && target_ip != "127.0.0.1") {
                    out_sock.send_to(pkt, target_ip, porta_display);
                }
            }
        }
        static auto last_uno_t = std::chrono::steady_clock::now(); auto now_uno = std::chrono::steady_clock::now(); if (enable_open_json_udp_ && std::chrono::duration_cast<std::chrono::milliseconds>(now_uno - last_uno_t).count() >= 35) { last_uno_t = now_uno;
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
            if (len > 0 && len < static_cast<int>(sizeof(json_buf))) {
                out_sock.send_to(json_buf, static_cast<size_t>(len), "127.0.0.1", open_json_port_);
                if (!target_ip.empty() && target_ip != "127.0.0.1") {
                    out_sock.send_to(json_buf, static_cast<size_t>(len), target_ip, open_json_port_);
                }
            }
        }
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
        int n_leds = std::clamp(static_cast<int>(std::round((std::clamp(dash_state.led_pct, 0, 100) / 100.0) * 15.0)), 0, 15);
        mcu.led_bits = (n_leds > 0) ? static_cast<uint16_t>((1 << n_leds) - 1) : 0;
        if (dash_state.flag.find("green") != std::string::npos) mcu.flag_code = 1;
        else if (dash_state.flag.find("yellow") != std::string::npos) mcu.flag_code = 2;
        else if (dash_state.flag.find("blue") != std::string::npos) mcu.flag_code = 3;
        else if (dash_state.flag.find("red") != std::string::npos || dash_state.flag.find("black") != std::string::npos) mcu.flag_code = 4;
        mcu.spotter = static_cast<uint8_t>((dash_state.spotter_left & 0x03) | ((dash_state.spotter_right & 0x03) << 2));
        mcu.fuel_x10 = static_cast<uint16_t>(std::clamp(static_cast<int>(std::round(dash_state.fuel * 10.0)), 0, 65535));
        mcu.tc_abs = static_cast<uint8_t>(((dash_state.tc & 0x0F) << 4) | (dash_state.abs & 0x0F));
        const auto* raw = reinterpret_cast<const uint8_t*>(&mcu);
        uint8_t xsum = 0;
        for (size_t i = 0; i < sizeof(McuSerialFrame) - 1; ++i) xsum ^= raw[i];
        mcu.checksum = xsum;

        if (enable_open_json_udp_ && (frame_ % 2 == 0)) {
            out_sock.send_to(raw, sizeof(McuSerialFrame), "127.0.0.1", 20779);
            if (!target_ip.empty() && target_ip != "127.0.0.1") {
                out_sock.send_to(raw, sizeof(McuSerialFrame), target_ip, 20779);
            }
        }

        SerialHandle sfd = enable_serial_ ? get_serial_fd() : INVALID_SERIAL;
        if (sfd != INVALID_SERIAL && (frame_ % 2 == 0) && std::chrono::steady_clock::now() >= ser_ready_after_) {
#ifdef _WIN32
            DWORD written = 0;
            if (!::WriteFile(sfd, &mcu, sizeof(mcu), &written, nullptr) || written != sizeof(mcu)) close_serial();
#else
            if (::write(sfd, &mcu, sizeof(mcu)) < 0) close_serial();
#endif
        }
    }
} // namespace osw
