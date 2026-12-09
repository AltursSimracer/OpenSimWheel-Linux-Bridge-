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
#ifndef _WIN32
#include <glob.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/input.h>
#endif

namespace fs = std::filesystem;

namespace {
    std::atomic<bool> g_running{true};

    void signal_handler(int) {
        g_running = false;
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
                    std::system(cmd.c_str());
                    std::cout << "[OSW] Sender Proton avviato: " << match << std::endl;
                    return true;
                }
            }
        }
        return false;
    }

    #else
    void set_proton_stop_flag(bool) {}
    bool avvia_sender_proton(const std::string&, const std::string&) { return false; }
#endif

    uint16_t rileva_porta_udp_attiva(const std::string& ip_nic, uint16_t porta_richiesta) {
        if (porta_richiesta != 0) return porta_richiesta;
        std::cout << "[OSW] Avvio Auto-Sniffer UDP su " << ip_nic << "..." << std::endl;
        const std::vector<uint16_t> porte_note = {7576, 20777, 5606, 9996, 4444};
        std::vector<std::pair<uint16_t, std::unique_ptr<osw::UdpSocket>>> sockets;

        for (uint16_t p : porte_note) {
            auto s = std::make_unique<osw::UdpSocket>();
            if (s->bind("0.0.0.0", p)) {
                s->set_non_blocking(true);
                sockets.emplace_back(p, std::move(s));
            }
        }

        std::array<uint8_t, 64> buf{};
        while (g_running && !sockets.empty()) {
            for (const auto& [port, sock] : sockets) {
                if (sock->recv_from(buf.data(), buf.size()) > 0) {
                    std::cout << "[OSW] Rilevato traffico telemetria sulla porta: " << port << std::endl;
                    return port;
                }
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        return 7576;
    }

    #ifndef _WIN32
    class PxnVd10Damper {
        int fd_{-1};
        int damper_id_{-1};
        int inertia_id_{-1};
    public:
        void start(int damper_pct, int inertia_pct = 10) {
            if (damper_pct <= 0 && inertia_pct <= 0) return;
            for (int i = 0; i < 64; ++i) {
                std::string ev = "/dev/input/event" + std::to_string(i);
                int fd = ::open(ev.c_str(), O_RDWR | O_NONBLOCK);
                if (fd < 0) continue;
                struct input_id id{};
                if (::ioctl(fd, EVIOCGID, &id) == 0 && id.vendor == 0x36e6 && id.product == 0x4003) {
                    unsigned long ff_bits[(FF_MAX + 7) / 8] = {0};
                    if (::ioctl(fd, EVIOCGBIT(EV_FF, sizeof(ff_bits)), ff_bits) >= 0) {
                        fd_ = fd;
                        break;
                    }
                }
                ::close(fd);
            }
            if (fd_ < 0) return;

            if (damper_pct > 0) {
                struct ff_effect damper{};
                damper.type = FF_DAMPER;
                damper.id = -1;
                damper.u.condition[0].right_coeff = static_cast<int16_t>((std::clamp(damper_pct, 0, 100) * 32767) / 100);
                damper.u.condition[0].left_coeff  = damper.u.condition[0].right_coeff;
                damper.u.condition[0].right_saturation = 0x4FFF;
                damper.u.condition[0].left_saturation  = 0x4FFF;
                damper.u.condition[0].deadband = 1200;
                if (::ioctl(fd_, EVIOCSFF, &damper) == 0) {
                    damper_id_ = damper.id;
                    struct input_event play{};
                    play.type = EV_FF;
                    play.code = static_cast<uint16_t>(damper_id_);
                    play.value = 1;
                    ::write(fd_, &play, sizeof(play));
                }
            }

            if (inertia_pct > 0) {
                struct ff_effect inertia{};
                inertia.type = FF_INERTIA;
                inertia.id = -1;
                inertia.u.condition[0].right_coeff = static_cast<int16_t>((std::clamp(inertia_pct, 0, 100) * 32767) / 100);
                inertia.u.condition[0].left_coeff  = inertia.u.condition[0].right_coeff;
                inertia.u.condition[0].right_saturation = 0x5FFF;
                inertia.u.condition[0].left_saturation  = 0x5FFF;
                if (::ioctl(fd_, EVIOCSFF, &inertia) == 0) {
                    inertia_id_ = inertia.id;
                    struct input_event play{};
                    play.type = EV_FF;
                    play.code = static_cast<uint16_t>(inertia_id_);
                    play.value = 1;
                    ::write(fd_, &play, sizeof(play));
                }
            }

            std::cout << "[PXN VD10] Damper=" << damper_pct << "% (deadband=1200, id=" << damper_id_
                      << "), Inertia=" << inertia_pct << "% (id=" << inertia_id_ << ")" << std::endl;
        }
        void stop() {
            if (fd_ >= 0) {
                for (int eid : {damper_id_, inertia_id_}) {
                    if (eid >= 0) {
                        struct input_event play{};
                        play.type = EV_FF;
                        play.code = static_cast<uint16_t>(eid);
                        play.value = 0;
                        ::write(fd_, &play, sizeof(play));
                        ::ioctl(fd_, EVIOCRMFF, eid);
                    }
                }
                damper_id_ = -1;
                inertia_id_ = -1;
                ::close(fd_);
                fd_ = -1;
                std::cout << "[PXN VD10] Effetti FFB disattivati." << std::endl;
            }
        }
        ~PxnVd10Damper() { stop(); }
    };
    #else
    class PxnVd10Damper {
    public:
        void start(int, int = 0) {}
        void stop() {}
    };
    #endif
} // namespace
int main(int argc, char* argv[]) {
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
#ifdef _WIN32
        LANGID lid = ::GetUserDefaultUILanguage();
        switch (lid & 0xFF) {
            case LANG_ITALIAN: sys_lang = "it"; break;
            case LANG_GERMAN:  sys_lang = "de"; break;
            case LANG_FRENCH:  sys_lang = "fr"; break;
            case LANG_SPANISH: sys_lang = "es"; break;
            default:           sys_lang = "en"; break;
        }
#else
        const char* env_l = std::getenv("LANG");
        if (!env_l || !*env_l) env_l = std::getenv("LC_ALL");
        if (env_l && env_l[0] && env_l[1]) {
            std::string code{static_cast<char>(std::tolower(static_cast<unsigned char>(env_l[0]))),
                             static_cast<char>(std::tolower(static_cast<unsigned char>(env_l[1])))};
            if (code == "it" || code == "de" || code == "fr" || code == "es" || code == "en") {
                sys_lang = code;
            }
        }
#endif
        lingua = sys_lang;
    }
    std::string ip_nic = cfg.get("HARDWARE", "nic_ip", "127.0.0.1");
    std::string ip_display = cfg.get("HARDWARE", "volante_ip", "127.0.0.1");
    uint16_t porta_gioco = static_cast<uint16_t>(cfg.get_int("SIMULATORE", "ascolto_porta_udp", 0));
    uint16_t porta_disp = static_cast<uint16_t>(cfg.get_int("HARDWARE", "volante_porta_udp", 20777));

    if (ip_nic.empty() || ip_nic == "127.0.0.1") {
        std::string auto_nic = osw::rileva_ip_pc();
        if (auto_nic != "127.0.0.1") ip_nic = auto_nic;
    }
    if (ip_display == "127.0.0.1" || ip_display == "0.0.0.0" || ip_display == "192.168.1.100") {
        ip_display.clear();
    }

    std::string gioco_rilevato = osw::rileva_gioco_attivo();
    std::string sim_selezionato = gioco_rilevato;

    const std::vector<std::string> elenco_sim = {
        "PMR (Project Motor Racing)",
        "LMU (Le Mans Ultimate)",
        "ACC (Assetto Corsa Competizione)",
        "AC (Assetto Corsa)",
        "ACE (Assetto Corsa EVO)",
        "RRRE (RaceRoom)",
        "rF2 (rFactor 2)"
    };

    std::map<std::string, std::string> mappa_lingue;
    for (const auto& sec : cfg.sections()) {
        if (cfg.has_option(sec, "lang_name")) {
            std::string k = sec;
            std::transform(k.begin(), k.end(), k.begin(), ::tolower);
            mappa_lingue[k] = cfg.get(sec, "lang_name");
        }
    }
    if (mappa_lingue.empty()) {
        mappa_lingue = {{"it", "IT - Italiano"}, {"en", "EN - English"}};
    }

    std::string output_mode = "Auto / Tutti (UDP + USB + Web)";
    std::map<std::string, std::string> testi;
    osw::LauncherConfig lcfg{lingua, ip_nic, ip_display, porta_disp, porta_gioco, output_mode, sim_selezionato};
    if (!osw::show_racing_launcher(cfg, ini_path.string(), mappa_lingue, elenco_sim, lcfg, testi)) {
        return 0;
    }
    lingua = lcfg.lingua;
    ip_nic = lcfg.ip_nic;
    ip_display = lcfg.ip_display;
    porta_disp = lcfg.porta_disp;
    porta_gioco = lcfg.porta_gioco;
    output_mode = lcfg.output_mode;
    sim_selezionato = lcfg.sim_selezionato;
    if (sim_selezionato.find("Nessuno") != std::string::npos) {
        std::string recheck = osw::rileva_gioco_attivo();
        sim_selezionato = (recheck.find("Nessuno") == std::string::npos) ? recheck : "LMU (Le Mans Ultimate)";
        lcfg.sim_selezionato = sim_selezionato;
    }

    size_t paren = sim_selezionato.find('(');
    std::string sim_mode = (paren != std::string::npos) ? sim_selezionato.substr(0, paren) : sim_selezionato;
    while (!sim_mode.empty() && std::isspace(static_cast<unsigned char>(sim_mode.back()))) sim_mode.pop_back();
    std::transform(sim_mode.begin(), sim_mode.end(), sim_mode.begin(), ::toupper);

    bool want_udp = (output_mode.find("Auto") != std::string::npos || output_mode.find("UDP") != std::string::npos);
    bool want_usb = (output_mode.find("Auto") != std::string::npos || output_mode.find("USB") != std::string::npos);
    bool want_ser = (output_mode.find("Auto") != std::string::npos || output_mode.find("Seriale") != std::string::npos);

    osw::MultiProtocolRouter router;
    router.configure(
        want_udp && cfg.get_bool("PROTOCOLLI", "f1_udp", true),
        want_udp && cfg.get_bool("PROTOCOLLI", "open_json_udp", true),
        static_cast<uint16_t>(cfg.get_int("PROTOCOLLI", "open_json_port", 20778)),
        cfg.get("PROTOCOLLI", "serial_port", ""),
        cfg.get_int("PROTOCOLLI", "serial_baud", 115200),
        want_usb,
        want_ser
    );
    if (want_usb) {
        osw::DashState init_dash{};
        router.send_pxn_gt_one_leds(init_dash);
    }

    PxnVd10Damper vd10_damper;
    if (sim_mode != "RRRE") {
        vd10_damper.start(bridge_cfg.get_int("HUB_SETTINGS", "pxn_vd10_damper_pct", 12), bridge_cfg.get_int("HUB_SETTINGS", "pxn_vd10_inertia_pct", 10));
    }

    osw::DashState dash_state;
    std::mutex dash_mtx;

    uint16_t web_port = static_cast<uint16_t>(bridge_cfg.get_int("HUB_SETTINGS", "porta_web_dashboard", 8080));
    osw::LiveDashServer web_server(dash_state, dash_mtx, web_dir.string());
    if (web_server.start(web_port)) {
        std::cout << "[OSW] Web Live Dash attiva su http://127.0.0.1:" << web_port << std::endl;
    }

    std::string porta_str = (porta_gioco == 0) ? "Auto-Sniffer UDP" : std::to_string(porta_gioco);

    // Finestra Pit-Wall Live Status leggera (4 Hz, <0.2% CPU)
    std::thread gui_thread([&]() {
        osw::run_racing_status_window(lcfg, testi, web_port, dash_state, dash_mtx, g_running);
    });
    gui_thread.detach();

    if (sim_mode == "PMR") {
        porta_gioco = rileva_porta_udp_attiva(ip_nic, porta_gioco);
    }

    osw::UdpSocket out_sock;
    if (!out_sock.bind(ip_nic, 0)) {
        out_sock.bind("0.0.0.0", 0);
    }

    osw::UdpSocket udp_sock_game;
    uint16_t acc_port = 9000;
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
        if (porta_gioco == 9001 || porta_gioco == 9003 || porta_gioco == 9005 || porta_gioco == 9007 || porta_gioco == 9009 || porta_gioco == 0) {
            porta_gioco = 7576;
        }
        bind_ok = udp_sock_game.bind("0.0.0.0", porta_gioco);
    }

    if (!bind_ok && g_running) {
        osw::lancia_finestra_zenity({"--error", "--title=" + testi.at("err_title"), "--text=" + testi.at("err_bind"), "--width=400"}, lingua);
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
    std::cout << "=== OpenSimWheel C++20 Core Attivo (" << sim_mode << ") ===" << std::endl;

    auto last_idle_led = std::chrono::steady_clock::now();
    while (g_running) {
        auto now_loop = std::chrono::steady_clock::now();
        if (std::chrono::duration_cast<std::chrono::milliseconds>(now_loop - last_idle_led).count() >= 250) {
            last_idle_led = now_loop;
            osw::DashState snap_idle;
            {
                std::lock_guard<std::mutex> lk(dash_mtx);
                snap_idle = dash_state;
            }
            router.send_pxn_gt_one_leds(snap_idle);
        }
        if (sim_mode == "RF2") {
            rf2_bridge.tick(out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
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
            if (sim_mode == "LMU") {
                lmu_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            } else if (sim_mode == "AC" || sim_mode == "ACE") {
                ac_ace_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router, sim_mode);
            } else if (sim_mode == "ACC") {
                acc_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            } else if (sim_mode == "RRRE") {
                rrre_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            } else {
                pmr_bridge.process_packet(rx_buf.data(), static_cast<size_t>(n), out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            }
        } else {
            if (sim_mode == "ACC") {
                acc_bridge.process_packet(nullptr, 0, out_sock, ip_display, porta_disp, dash_state, dash_mtx, router);
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
    }

    // Azzera display alla chiusura
    osw::f1udp::PacketCarTelemetryData p6_end{};
    p6_end.m_header.m_packetId = 6;
    osw::f1udp::PacketCarStatusData p7_end{};
    p7_end.m_header.m_packetId = 7;
    out_sock.send_to(osw::f1udp::to_bytes(p6_end), ip_display, porta_disp);
    out_sock.send_to(osw::f1udp::to_bytes(p7_end), ip_display, porta_disp);
    router.clear_pxn_gt_one_leds();

    set_proton_stop_flag(true);
    web_server.stop();
    rf2_bridge.stop();
    lmu_bridge.stop_rest_poller();
    vd10_damper.stop();
    return 0;
}




