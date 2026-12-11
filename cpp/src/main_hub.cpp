#include "osw/racing_gui.hpp"
#include "osw/ini_config.hpp"
#include "osw/udp_socket.hpp"
#include "osw/dash_state.hpp"
#include "osw/output_router.hpp"
#include "osw/net_scanner.hpp"
#include "osw/web_server.hpp"
#include "osw/f1_udp_protocol.hpp"
#include "osw/lmu_bridge.hpp"
#include "osw/ac_ace_bridge.hpp"
#include "osw/acc_bridge.hpp"
#include "osw/pmr_bridge.hpp"
#include "osw/rrre_bridge.hpp"
#include "osw/rf2_bridge.hpp"

#include <iostream>
#include <fstream>
#include <filesystem>
#include <thread>
#include <mutex>
#include <atomic>
#include <csignal>
#include <cstdlib>
#include <chrono>
#include <vector>
#include <string>
#include <array>
#include <algorithm>
#include <cctype>

#ifndef _WIN32
#include <glob.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <linux/joystick.h>
#endif

namespace fs = std::filesystem;

namespace {
    std::atomic<bool> g_running{true};

    void signal_handler(int) {
        g_running.store(false, std::memory_order_release);
    }

#ifndef _WIN32
    std::vector<std::string> expand_glob(const std::string& pattern) {
        std::vector<std::string> results;
        glob_t glob_result{};
        if (::glob(pattern.c_str(), GLOB_TILDE, nullptr, &glob_result) == 0) {
            for (size_t i = 0; i < glob_result.gl_pathc; ++i) {
                results.emplace_back(glob_result.gl_pathv[i]);
            }
        }
        ::globfree(&glob_result);
        return results;
    }

    std::string detect_running_sim() {
        std::error_code ec;
        for (const auto& entry : fs::directory_iterator("/proc", ec)) {
            if (!entry.is_directory(ec)) continue;
            std::string pid_str = entry.path().filename().string();
            if (pid_str.empty() || !std::all_of(pid_str.begin(), pid_str.end(), ::isdigit)) continue;
            std::string cmd;
            {
                std::ifstream fa(entry.path() / "cmdline", std::ios::binary);
                std::string a((std::istreambuf_iterator<char>(fa)), std::istreambuf_iterator<char>());
                for (char& ch : a) if (ch == static_cast<char>(0)) ch = ' ';
                cmd = a;
            }
            if (cmd.empty()) continue;
            std::string low = cmd;
            std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return std::tolower(c); });

            // Filtra solo i processi reali dei giochi (.exe o proton waitforexitandrun)
            if (low.find(".exe") == std::string::npos && low.find("waitforexitandrun") == std::string::npos) continue;

            if (low.find("le mans ultimate") != std::string::npos || low.find("2399420") != std::string::npos) return "LMU";
            if (low.find("ac2-win64-shipping") != std::string::npos || low.find("acc.exe") != std::string::npos || low.find("805550") != std::string::npos) return "ACC";
            if (low.find("assettocorsaevo") != std::string::npos || low.find("3058630") != std::string::npos) return "ACE";
            if (low.find("acs.exe") != std::string::npos || low.find("assettocorsa.exe") != std::string::npos || low.find("244210") != std::string::npos) return "AC";
            if (low.find("rrre64.exe") != std::string::npos || low.find("rrre.exe") != std::string::npos || low.find("211500") != std::string::npos) return "RRRE";
            if (low.find("rfactor2.exe") != std::string::npos || low.find("365960") != std::string::npos) return "RF2";
            if (low.find("projectmotorracinggame") != std::string::npos || low.find("project motor racing") != std::string::npos || low.find("pmr.exe") != std::string::npos || low.find("projectmotorracing") != std::string::npos || low.find("299970") != std::string::npos) return "PMR";
        }
        return "";
    }

    void set_proton_stop_flag(bool stop) {
        const std::vector<std::string> patterns = {
            "/run/media/*/*/SteamLibrary/steamapps/compatdata/*/pfx/drive_c/osw_shm",
            "/run/media/*/*/steamapps/compatdata/*/pfx/drive_c/osw_shm",
            "/mnt/*/SteamLibrary/steamapps/compatdata/*/pfx/drive_c/osw_shm",
            "/mnt/*/steamapps/compatdata/*/pfx/drive_c/osw_shm",
            "~/.local/share/Steam/steamapps/compatdata/*/pfx/drive_c/osw_shm",
            "~/.steam/root/steamapps/compatdata/*/pfx/drive_c/osw_shm"
        };
        for (const auto& pat : patterns) {
            for (const auto& dir : expand_glob(pat)) {
                fs::path flag = fs::path(dir) / "stop.flag";
                std::error_code ec;
                if (stop) {
                    std::ofstream f(flag);
                    if (f.is_open()) f << "1";
                } else if (fs::exists(flag, ec)) {
                    fs::remove(flag, ec);
                }
            }
        }
    }

    bool avvia_sender_proton(const std::string& appid, const std::string& script_name) {
        const std::vector<std::string> patterns = {
            "~/.local/share/Steam/steamapps/compatdata/" + appid + "/pfx/drive_c/osw_shm/" + script_name,
            "~/.steam/root/steamapps/compatdata/" + appid + "/pfx/drive_c/osw_shm/" + script_name,
            "/run/media/*/*/steamapps/compatdata/" + appid + "/pfx/drive_c/osw_shm/" + script_name,
            "/run/media/*/*/SteamLibrary/steamapps/compatdata/" + appid + "/pfx/drive_c/osw_shm/" + script_name,
            "/mnt/*/steamapps/compatdata/" + appid + "/pfx/drive_c/osw_shm/" + script_name,
            "/mnt/*/SteamLibrary/steamapps/compatdata/" + appid + "/pfx/drive_c/osw_shm/" + script_name
        };
        for (const auto& pat : patterns) {
            for (const auto& match : expand_glob(pat)) {
                std::error_code ec;
                if (fs::exists(match, ec)) {
                    std::string cmd = "nohup bash \"" + match + "\" >/dev/null 2>&1 &";
                    int rc = std::system(cmd.c_str());
                    (void)rc;
                    std::cout << "[OSW] Sender Proton avviato: " << match << std::endl;
                    return true;
                }
            }
        }
        std::cerr << "[OSW] ATTENZIONE: Sender Proton non trovato per AppID " << appid << " (" << script_name << ")" << std::endl;
        return false;
    }
#else
    void set_proton_stop_flag(bool) {}
    bool avvia_sender_proton(const std::string&, const std::string&) { return false; }
#endif
} // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2 && std::string(argv[1]) == "--installer-ui") {
        std::string lang_arg = (argc >= 3) ? argv[2] : "it";
        std::string root_arg = (argc >= 4) ? argv[3] : ".";
        return osw::run_installer_wizard(lang_arg, root_arg) ? 0 : 1;
    }
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    set_proton_stop_flag(false);

    fs::path exe_dir = fs::weakly_canonical(argv[0]).parent_path();
    fs::path ini_path = fs::exists("config.ini") ? fs::path("config.ini") : (exe_dir / "config.ini");
    fs::path bridge_ini_path = fs::exists("osw_bridge.ini") ? fs::path("osw_bridge.ini") : (exe_dir / "osw_bridge.ini");
    fs::path web_dir = fs::exists("web") ? fs::path("web") : (exe_dir / "web");

    osw::IniConfig cfg;
    cfg.load(ini_path.string());

    osw::IniConfig bridge_cfg;
    bridge_cfg.load(bridge_ini_path.string());

    std::string lingua = cfg.get("SETTINGS", "language", "auto");
    if (lingua.empty() || lingua == "auto") {
        std::string sys_lang = "en";
        const char* env_l = std::getenv("LANG");
        if (!env_l || !*env_l) env_l = std::getenv("LC_ALL");
        if (env_l && env_l[0] && env_l[1]) {
            std::string code{
                static_cast<char>(std::tolower(static_cast<unsigned char>(env_l[0]))),
                static_cast<char>(std::tolower(static_cast<unsigned char>(env_l[1])))
            };
            if (code == "it" || code == "de" || code == "fr" || code == "es" || code == "en") {
                sys_lang = code;
            }
        }
        lingua = sys_lang;
    }

    std::string ip_nic = cfg.get("HARDWARE", "nic_ip", "127.0.0.1");
    std::string ip_display = cfg.get("HARDWARE", "volante_ip", "");
    uint16_t porta_gioco = static_cast<uint16_t>(cfg.get_int("SIMULATORE", "ascolto_porta_udp", 0));
    uint16_t porta_disp = static_cast<uint16_t>(cfg.get_int("HARDWARE", "volante_porta_udp", 20777));

    {
        std::string auto_nic = osw::rileva_ip_pc();
        if (auto_nic != "127.0.0.1") ip_nic = auto_nic;
        else if (ip_nic.empty()) ip_nic = "127.0.0.1";
    }
    if (ip_display == "127.0.0.1" || ip_display == "0.0.0.0" || ip_display == "192.168.1.100") {
        ip_display.clear();
    }

    const std::vector<std::string> elenco_sim = {
        "AUTO (Auto-Detect Tutti i Sim)",
        "LMU (Le Mans Ultimate)",
        "ACC (Assetto Corsa Competizione)",
        "AC (Assetto Corsa)",
        "ACE (Assetto Corsa EVO)",
        "RRRE (RaceRoom)",
        "rF2 (rFactor 2)",
        "PMR (Project Motor Racing)"
    };

    std::string sim_selezionato = cfg.get("SIMULATORE", "ultimo_simulatore", elenco_sim.front());

    std::map<std::string, std::string> mappa_lingue;
    for (const auto& sec : cfg.sections()) {
        if (cfg.has_option(sec, "lang_name")) {
            std::string k = sec;
            std::transform(k.begin(), k.end(), k.begin(), [](unsigned char c) { return std::tolower(c); });
            mappa_lingue[k] = cfg.get(sec, "lang_name");
        }
    }
    if (mappa_lingue.empty()) {
        mappa_lingue = {{"it", "IT - Italiano"}, {"en", "EN - English"}};
    }

    // Aggancio immediato volante (pulsanti bianchi + barra RPM spenta) e LiveDash all'apertura del bridge
    osw::DashState dash_state{};
    std::mutex dash_mtx;

    osw::MultiProtocolRouter router;
    router.configure(
        cfg.get_bool("PROTOCOLLI", "f1_udp", true),
        cfg.get_bool("PROTOCOLLI", "open_json_udp", true),
        static_cast<uint16_t>(cfg.get_int("PROTOCOLLI", "open_json_port", 20778)),
        cfg.get("PROTOCOLLI", "serial_port", cfg.get("HARDWARE", "serial_port", "auto")),
        cfg.get_int("PROTOCOLLI", "serial_baud", cfg.get_int("HARDWARE", "serial_baud", 115200)),
        true,
        true
    );
    router.send_pxn_gt_one_leds(dash_state);

    uint16_t web_port = static_cast<uint16_t>(bridge_cfg.get_int("HUB_SETTINGS", "porta_web_dashboard", 8080));
    osw::LiveDashServer web_server(dash_state, dash_mtx, web_dir.string());
    if (web_server.start(web_port)) {
        std::cout << "[OSW] Web Live Dash attiva su http://127.0.0.1:" << web_port << std::endl;
    }

    std::atomic<bool> launcher_open{true};
    std::jthread launcher_led_thread([&](std::stop_token st) {
        while (!st.stop_requested() && launcher_open.load(std::memory_order_acquire) && g_running.load(std::memory_order_acquire)) {
            router.send_pxn_gt_one_leds(dash_state);
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
        }
    });

    std::string output_mode = "Auto / Tutti (UDP + USB + Web)";
    std::map<std::string, std::string> testi;
    osw::LauncherConfig lcfg{lingua, ip_nic, ip_display, porta_disp, porta_gioco, output_mode, sim_selezionato};
    bool launched = osw::show_racing_launcher(cfg, ini_path.string(), mappa_lingue, elenco_sim, lcfg, testi);
    launcher_open.store(false, std::memory_order_release);
    launcher_led_thread.request_stop();
    launcher_led_thread.join();

    if (!launched) {
        router.clear_pxn_gt_one_leds();
        web_server.stop();
        return 0;
    }

    if (bridge_cfg.get_int("HUB_SETTINGS", "auto_apri_livedash", 0) != 0 &&
        lcfg.output_mode.find("Solo UDP") == std::string::npos &&
        lcfg.output_mode.find("Solo USB") == std::string::npos &&
        lcfg.output_mode.find("UDP Only") == std::string::npos &&
        lcfg.output_mode.find("USB Only") == std::string::npos) {
        std::string dash_url = "http://127.0.0.1:" + std::to_string(web_port) + "/";
        std::thread([dash_url]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(400));
#ifdef _WIN32
            std::string cmd = "start \"\" \"" + dash_url + "\"";
            (void)std::system(cmd.c_str());
#else
            std::string cmd = "(gio open \"" + dash_url + "\" || /usr/bin/firefox --new-window \"" + dash_url + "\" || xdg-open \"" + dash_url + "\") >/dev/null 2>&1 &";
            (void)std::system(cmd.c_str());
#endif
        }).detach();
    }

    lingua = lcfg.lingua;
    ip_nic = lcfg.ip_nic;
    ip_display = lcfg.ip_display;
    std::mutex auto_disp_mtx;
    if (ip_display.empty() && ip_nic != "127.0.0.1") {
        std::thread([&, nic_copy = ip_nic]() {
            std::string found = osw::cerca_display_in_rete(nic_copy);
            if (!found.empty()) {
                std::lock_guard<std::mutex> lk(auto_disp_mtx);
                if (ip_display.empty()) {
                    ip_display = found;
                    std::cout << "[OSW] Auto-Discovery Dash/Display trovato su: " << found << std::endl;
                }
            }
        }).detach();
    }
    porta_disp = lcfg.porta_disp;
    porta_gioco = lcfg.porta_gioco;
    output_mode = lcfg.output_mode;
    sim_selezionato = lcfg.sim_selezionato;

    size_t paren = sim_selezionato.find('(');
    std::string sim_mode = (paren != std::string::npos) ? sim_selezionato.substr(0, paren) : sim_selezionato;
    while (!sim_mode.empty() && std::isspace(static_cast<unsigned char>(sim_mode.back()))) sim_mode.pop_back();
    std::transform(sim_mode.begin(), sim_mode.end(), sim_mode.begin(), [](unsigned char c) { return std::toupper(c); });

    bool want_udp = (output_mode.find("Auto") != std::string::npos || output_mode.find("UDP") != std::string::npos);
    bool want_usb = (output_mode.find("Auto") != std::string::npos || output_mode.find("USB") != std::string::npos);
    bool want_ser = (output_mode.find("Auto") != std::string::npos || output_mode.find("Seriale") != std::string::npos);

    router.configure(
        want_udp && cfg.get_bool("PROTOCOLLI", "f1_udp", true),
        want_udp && cfg.get_bool("PROTOCOLLI", "open_json_udp", true),
        static_cast<uint16_t>(cfg.get_int("PROTOCOLLI", "open_json_port", 20778)),
        cfg.get("PROTOCOLLI", "serial_port", cfg.get("HARDWARE", "serial_port", "auto")),
        cfg.get_int("PROTOCOLLI", "serial_baud", cfg.get_int("HARDWARE", "serial_baud", 115200)),
        want_usb,
        want_ser
    );
    if (!want_usb) {
        router.clear_pxn_gt_one_leds();
    } else {
        router.send_pxn_gt_one_leds(dash_state);
    }

    std::jthread gui_thread([&]() {
        osw::run_racing_status_window(lcfg, testi, web_port, web_server, dash_state, dash_mtx, g_running);
    });

    std::atomic<bool> manual_override{false};
    std::atomic<int> manual_tc{2};
    std::atomic<int> manual_abs{1};
    std::atomic<double> manual_bb{56.5};
    std::atomic<int> manual_drs{0};

#ifndef _WIN32
    const std::string wheel_js_glob = cfg.get("CONTROLS", "wheel_js_glob", "/dev/input/by-id/usb-PXN_*-joystick");
    const int btn_tc_dec = cfg.get_int("CONTROLS", "btn_tc_dec", 28);
    const int btn_tc_inc = cfg.get_int("CONTROLS", "btn_tc_inc", 29);
    const int btn_bb_dec = cfg.get_int("CONTROLS", "btn_bb_dec", 30);
    const int btn_bb_inc = cfg.get_int("CONTROLS", "btn_bb_inc", 31);
    const int btn_abs_dec = cfg.get_int("CONTROLS", "btn_abs_dec", 36);
    const int btn_abs_inc = cfg.get_int("CONTROLS", "btn_abs_inc", 37);
    const int btn_drs = cfg.get_int("CONTROLS", "btn_drs", 4);

    std::mutex active_sim_mtx;
    std::string active_sim_name = sim_mode;

    std::jthread wheel_rotary_thread([&, wheel_js_glob, btn_tc_dec, btn_tc_inc, btn_bb_dec, btn_bb_inc, btn_abs_dec, btn_abs_inc, btn_drs](std::stop_token st) {
        if (wheel_js_glob.empty()) return;
        int js_fd = -1;
        while (!st.stop_requested() && g_running.load(std::memory_order_acquire)) {
            if (js_fd < 0) {
                auto matches = expand_glob(wheel_js_glob);
                for (const auto& m : matches) {
                    if (m.find("-event-joystick") != std::string::npos) continue;
                    js_fd = ::open(m.c_str(), O_RDONLY | O_NONBLOCK);
                    if (js_fd >= 0) {
                        std::cout << "[OSW] Manettini volante collegati su: " << m << std::endl;
                        break;
                    }
                }
                if (js_fd < 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(500));
                    continue;
                }
            }
            struct pollfd pfd{js_fd, POLLIN, 0};
            int pr = ::poll(&pfd, 1, 200);
            if (pr < 0) {
                ::close(js_fd);
                js_fd = -1;
                continue;
            }
            if (pr == 0 || !(pfd.revents & POLLIN)) continue;

            struct js_event ev{};
            while (::read(js_fd, &ev, sizeof(ev)) == static_cast<ssize_t>(sizeof(ev))) {
                uint8_t type = ev.type & ~JS_EVENT_INIT;
                if (type == JS_EVENT_BUTTON && ev.value == 1) {
                    // LMU rotaries enabled
                    int b = static_cast<int>(ev.number);
                    if (b != btn_tc_dec && b != btn_tc_inc && b != btn_bb_dec && b != btn_bb_inc &&
                        b != btn_abs_dec && b != btn_abs_inc && b != btn_drs) continue;

                    std::string cur_sim_rot;
                    { std::lock_guard<std::mutex> slk(active_sim_mtx); cur_sim_rot = active_sim_name; }
                    std::lock_guard<std::mutex> lk(dash_mtx);
                    if (b == btn_tc_dec || b == btn_tc_inc) {
                        if (!dash_state.pxn_manual_tc_on && dash_state.tc > 0) manual_tc.store(dash_state.tc);
                        manual_tc.store(b == btn_tc_dec ? std::max(0, manual_tc.load() - 1) : std::min(12, manual_tc.load() + 1));
                        dash_state.pxn_manual_tc_on = true;
                        dash_state.pxn_manual_tc = manual_tc.load();
                    } else if (b == btn_bb_dec || b == btn_bb_inc) {
                        if (!dash_state.pxn_manual_bb_on) {
                            if (dash_state.brake_bias > 1.0) manual_bb.store(dash_state.brake_bias);
                            else if (dash_state.bias > 1.0) manual_bb.store(dash_state.bias);
                        }
                        double step = (b == btn_bb_dec) ? -0.5 : 0.5;
                        double nb = std::clamp(std::round((manual_bb.load() + step) * 10.0) / 10.0, 45.0, 75.0);
                        manual_bb.store(nb);
                        dash_state.pxn_manual_bb_on = true;
                        dash_state.pxn_manual_bb = nb;
                    } else if (b == btn_abs_dec || b == btn_abs_inc) {
                        if (cur_sim_rot == "ACC") continue;
                        if (!dash_state.pxn_manual_abs_on && dash_state.abs > 0) manual_abs.store(dash_state.abs);
                        manual_abs.store(b == btn_abs_dec ? std::max(0, manual_abs.load() - 1) : std::min(12, manual_abs.load() + 1));
                        dash_state.pxn_manual_abs_on = true;
                        dash_state.pxn_manual_abs = manual_abs.load();
                    } else if (b == btn_drs) {
                        if (!dash_state.pxn_manual_drs_on) manual_drs.store(dash_state.drs > 0 ? 1 : 0);
                        manual_drs.store(manual_drs.load() > 0 ? 0 : 1);
                        dash_state.pxn_manual_drs_on = true;
                        dash_state.pxn_manual_drs = manual_drs.load();
                    }
                }
            }
        }
        if (js_fd >= 0) ::close(js_fd);
    });
#endif

    osw::UdpSocket out_sock;
    if (!out_sock.bind(ip_nic, 0)) out_sock.bind("0.0.0.0", 0);

    osw::UdpSocket udp_sock_game;
    osw::UdpSocket sock_lmu, sock_ac, sock_ace, sock_rrre, sock_pmr, sock_acc;
    constexpr uint16_t acc_port = 9000;
    bool bind_ok = false;
    const bool is_auto_mode = true;

    if (is_auto_mode) {
        sock_lmu.bind("127.0.0.1", 9009); sock_lmu.set_non_blocking(true);
        sock_ac.bind("127.0.0.1", 9003); sock_ac.set_non_blocking(true);
        sock_ace.bind("127.0.0.1", 9005); sock_ace.set_non_blocking(true);
        sock_rrre.bind("127.0.0.1", 9007); sock_rrre.set_non_blocking(true);
        uint16_t pmr_p = (porta_gioco == 0 || porta_gioco == 9001 || porta_gioco == 9003 ||
                          porta_gioco == 9005 || porta_gioco == 9007 || porta_gioco == 9009) ? 7576 : porta_gioco;
        sock_pmr.bind("0.0.0.0", pmr_p); sock_pmr.set_non_blocking(true);
        if (!sock_acc.bind(ip_nic, 0)) sock_acc.bind("0.0.0.0", 0);
        sock_acc.set_non_blocking(true);
        bind_ok = true;
    } else if (sim_mode == "ACC") {
        bind_ok = udp_sock_game.bind(ip_nic, 0);
        avvia_sender_proton("805550", "start_acc_shm.sh");
    } else if (sim_mode == "AC") {
        bind_ok = udp_sock_game.bind("127.0.0.1", 9003);
        avvia_sender_proton("244210", "start_ac_shm.sh");
    } else if (sim_mode == "ACE") {
        bind_ok = udp_sock_game.bind("127.0.0.1", 9005);
        avvia_sender_proton("3058630", "start_ace_shm.sh");
    } else if (sim_mode == "RRRE") {
        bind_ok = udp_sock_game.bind("127.0.0.1", 9007);
        avvia_sender_proton("211500", "start_rrre_shm.sh");
    } else if (sim_mode == "LMU") {
        bind_ok = udp_sock_game.bind("127.0.0.1", 9009);
        avvia_sender_proton("2399420", "start_lmu_shm.sh");
    } else if (sim_mode == "RF2" || sim_mode == "LMU") {
        bind_ok = true;
    } else {
        if (porta_gioco == 0 || porta_gioco == 9001 || porta_gioco == 9003 ||
            porta_gioco == 9005 || porta_gioco == 9007 || porta_gioco == 9009) {
            porta_gioco = 7576;
        }
        bind_ok = udp_sock_game.bind("0.0.0.0", porta_gioco);
    }

    if (!bind_ok && g_running.load(std::memory_order_acquire)) {
        std::cerr << "[OSW] Errore critico: impossibile aprire il canale per " << sim_mode << std::endl;
        g_running.store(false, std::memory_order_release);
        return 1;
    }
    if (!is_auto_mode) udp_sock_game.set_non_blocking(true);

    osw::LmuBridge lmu_bridge;
    osw::AcAceBridge ac_ace_bridge;
    osw::AccBridge acc_bridge;
    osw::PmrBridge pmr_bridge;
    osw::RrreBridge rrre_bridge;
    osw::Rf2Bridge rf2_bridge;

    std::array<uint8_t, 4096> rx_buf{};
    std::cout << "=== OpenSimWheel C++20 Release Core Attivo (Auto-Detect -> " << sim_mode << ") ===" << std::endl;

    auto last_idle_led = std::chrono::steady_clock::now();
    auto last_auto_scan = std::chrono::steady_clock::now() - std::chrono::seconds(5);
    std::string launched_proton_sim;
    while (g_running.load(std::memory_order_acquire)) {
        auto now_loop = std::chrono::steady_clock::now();
        if (want_usb && std::chrono::duration_cast<std::chrono::milliseconds>(now_loop - last_idle_led).count() >= 100) {
            last_idle_led = now_loop;
            double now_sys_s = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
            osw::DashState snap_idle{};
            { std::lock_guard<std::mutex> lk(dash_mtx); snap_idle = dash_state; }
            if ((now_sys_s - snap_idle.last_ts) > 0.35) router.send_pxn_gt_one_leds(snap_idle);
        }

        if (is_auto_mode) {
            if (std::chrono::duration_cast<std::chrono::milliseconds>(now_loop - last_auto_scan).count() >= 1000) {
                last_auto_scan = now_loop;
#ifndef _WIN32
                std::string det = detect_running_sim();
#else
                std::string det;
#endif
                std::string prev_sim;
                {
                    std::lock_guard<std::mutex> slk(active_sim_mtx);
                    prev_sim = active_sim_name;
                    if (!det.empty() && det != active_sim_name) active_sim_name = det;
                }
                if (!det.empty() && det != prev_sim) {
                    std::cout << "[OSW AUTO-DETECT] Simulatore rilevato: " << det << std::endl;
                    manual_override.store(false, std::memory_order_release);
                    {
                        std::lock_guard<std::mutex> lk(dash_mtx);
                        dash_state = osw::DashState{};
                        dash_state.sim = det;
                    }
                    if (det != launched_proton_sim) {
                        set_proton_stop_flag(true);
                        std::this_thread::sleep_for(std::chrono::milliseconds(150));
                        set_proton_stop_flag(false);
                        if (det == "LMU") avvia_sender_proton("2399420", "start_lmu_shm.sh");
                        else if (det == "ACC") avvia_sender_proton("805550", "start_acc_shm.sh");
                        else if (det == "AC") avvia_sender_proton("244210", "start_ac_shm.sh");
                        else if (det == "ACE") avvia_sender_proton("3058630", "start_ace_shm.sh");
                        else if (det == "RRRE") avvia_sender_proton("211500", "start_rrre_shm.sh");
                        launched_proton_sim = det;
                    }
                }
            }

            std::string cur_auto;
            { std::lock_guard<std::mutex> slk(active_sim_mtx); cur_auto = active_sim_name; }

            if (cur_auto == "RF2" || cur_auto == "LMU") {
                rf2_bridge.tick(out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
                std::this_thread::sleep_for(std::chrono::milliseconds(8));
                continue;
            }
            if (cur_auto == "ACC") {
                double now_hs = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
                if ((acc_bridge.conn_id() < 0 || (now_hs - acc_bridge.last_rx_ts()) > 3.0) &&
                    (now_hs - acc_bridge.last_hs_ts()) > 2.0) {
                    acc_bridge.send_handshake(sock_acc, acc_port, ip_nic);
                    acc_bridge.set_last_hs_ts(now_hs);
                }
            }

            bool got_any = false;
            int n = 0;
            while ((n = sock_lmu.recv_from(rx_buf.data(), rx_buf.size())) > 0) {
                got_any = true;
                lmu_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            }
            while ((n = sock_ac.recv_from(rx_buf.data(), rx_buf.size())) > 0) {
                got_any = true;
                ac_ace_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router, "AC");
            }
            while ((n = sock_ace.recv_from(rx_buf.data(), rx_buf.size())) > 0) {
                got_any = true;
                ac_ace_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router, "ACE");
            }
            while ((n = sock_rrre.recv_from(rx_buf.data(), rx_buf.size())) > 0) {
                got_any = true;
                rrre_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            }
            while ((n = sock_acc.recv_from(rx_buf.data(), rx_buf.size())) > 0) {
                got_any = true;
                acc_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            }
            while ((n = sock_pmr.recv_from(rx_buf.data(), rx_buf.size())) > 0) {
                got_any = true;
                {
                    std::lock_guard<std::mutex> slk(active_sim_mtx);
                    if (active_sim_name != "PMR") active_sim_name = "PMR";
                }
                pmr_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            }
            if (!got_any) {
                if (cur_auto == "ACC") acc_bridge.process_packet(nullptr, 0, out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
                std::this_thread::sleep_for(std::chrono::milliseconds(8));
            }
            continue;
        }

        if (sim_mode == "RF2" || sim_mode == "LMU") {
            rf2_bridge.tick(out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
            continue;
        }

        if (sim_mode == "ACC") {
            double now_hs = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
            if ((acc_bridge.conn_id() < 0 || (now_hs - acc_bridge.last_rx_ts()) > 3.0) &&
                (now_hs - acc_bridge.last_hs_ts()) > 2.0) {
                acc_bridge.send_handshake(udp_sock_game, acc_port, ip_nic);
                acc_bridge.set_last_hs_ts(now_hs);
            }
        }

        int n = udp_sock_game.recv_from(rx_buf.data(), rx_buf.size());
        if (n > 0) {
            if (sim_mode == "LMU") lmu_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            else if (sim_mode == "AC" || sim_mode == "ACE") ac_ace_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router, sim_mode);
            else if (sim_mode == "ACC") acc_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            else if (sim_mode == "RRRE") rrre_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            else pmr_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
        } else {
            if (sim_mode == "ACC") acc_bridge.process_packet(nullptr, 0, out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            std::this_thread::sleep_for(std::chrono::milliseconds(8));
        }
    }
    set_proton_stop_flag(true);
    if (want_usb) router.clear_pxn_gt_one_leds();
    web_server.stop();
    return 0;
}
