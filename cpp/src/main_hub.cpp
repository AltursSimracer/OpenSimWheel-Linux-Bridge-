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
    (void)argc;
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
        cfg.get("PROTOCOLLI", "serial_port", ""),
        cfg.get_int("PROTOCOLLI", "serial_baud", 115200),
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
        cfg.get("PROTOCOLLI", "serial_port", ""),
        cfg.get_int("PROTOCOLLI", "serial_baud", 115200),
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

    std::jthread wheel_rotary_thread([&, wheel_js_glob, btn_tc_dec, btn_tc_inc, btn_bb_dec, btn_bb_inc, btn_abs_dec, btn_abs_inc, btn_drs](std::stop_token st) {
        if (sim_mode == "LMU" || wheel_js_glob.empty()) return;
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
                    int b = static_cast<int>(ev.number);
                    if (b != btn_tc_dec && b != btn_tc_inc && b != btn_bb_dec && b != btn_bb_inc &&
                        b != btn_abs_dec && b != btn_abs_inc && b != btn_drs) continue;

                    std::lock_guard<std::mutex> lk(dash_mtx);
                    if (!manual_override.load(std::memory_order_acquire)) {
                        if (dash_state.tc > 0) manual_tc.store(dash_state.tc);
                        if (dash_state.abs > 0) manual_abs.store(dash_state.abs);
                        if (dash_state.brake_bias > 1.0) manual_bb.store(dash_state.brake_bias);
                        else if (dash_state.bias > 1.0) manual_bb.store(dash_state.bias);
                        manual_drs.store(dash_state.drs > 0 ? 1 : 0);
                        manual_override.store(true, std::memory_order_release);
                    }
                    if (b == btn_tc_dec) manual_tc.store(std::max(0, manual_tc.load() - 1));
                    else if (b == btn_tc_inc) manual_tc.store(std::min(12, manual_tc.load() + 1));
                    else if (b == btn_bb_dec) {
                        double nb = std::clamp(std::round((manual_bb.load() - 0.5) * 10.0) / 10.0, 45.0, 75.0);
                        manual_bb.store(nb);
                    } else if (b == btn_bb_inc) {
                        double nb = std::clamp(std::round((manual_bb.load() + 0.5) * 10.0) / 10.0, 45.0, 75.0);
                        manual_bb.store(nb);
                    } else if (b == btn_abs_dec) manual_abs.store(std::max(0, manual_abs.load() - 1));
                    else if (b == btn_abs_inc) manual_abs.store(std::min(12, manual_abs.load() + 1));
                    else if (b == btn_drs) manual_drs.store(manual_drs.load() > 0 ? 0 : 1);

                    dash_state.pxn_manual_active = true;
                    dash_state.pxn_manual_tc = manual_tc.load();
                    dash_state.pxn_manual_abs = manual_abs.load();
                    dash_state.pxn_manual_bb = manual_bb.load();
                    dash_state.pxn_manual_drs = manual_drs.load();
                }
            }
        }
        if (js_fd >= 0) ::close(js_fd);
    });
#endif

    osw::UdpSocket out_sock;
    if (!out_sock.bind(ip_nic, 0)) out_sock.bind("0.0.0.0", 0);

    osw::UdpSocket udp_sock_game;
    constexpr uint16_t acc_port = 9000;
    bool bind_ok = false;

    if (sim_mode == "ACC") {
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
    } else if (sim_mode == "RF2") {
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
    udp_sock_game.set_non_blocking(true);

    osw::LmuBridge lmu_bridge;
    osw::AcAceBridge ac_ace_bridge;
    osw::AccBridge acc_bridge;
    osw::PmrBridge pmr_bridge;
    osw::RrreBridge rrre_bridge;
    osw::Rf2Bridge rf2_bridge;

    std::array<uint8_t, 4096> rx_buf{};
    std::cout << "=== OpenSimWheel C++20 Release Core Attivo (" << sim_mode << ") ===" << std::endl;

    auto last_idle_led = std::chrono::steady_clock::now();
    while (g_running.load(std::memory_order_acquire)) {
        auto now_loop = std::chrono::steady_clock::now();
        if (want_usb && std::chrono::duration_cast<std::chrono::milliseconds>(now_loop - last_idle_led).count() >= 100) {
            last_idle_led = now_loop;
            double now_sys_s = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
            osw::DashState snap_idle{};
            { std::lock_guard<std::mutex> lk(dash_mtx); snap_idle = dash_state; }
            if ((now_sys_s - snap_idle.last_ts) > 0.35) router.send_pxn_gt_one_leds(snap_idle);
        }

        if (sim_mode == "RF2") {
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
