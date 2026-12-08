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

    std::string lingua = cfg.get("SETTINGS", "language", "it");
    std::string ip_nic = cfg.get("HARDWARE", "nic_ip", "127.0.0.1");
    std::string ip_display = cfg.get("HARDWARE", "volante_ip", "127.0.0.1");
    uint16_t porta_gioco = static_cast<uint16_t>(cfg.get_int("SIMULATORE", "ascolto_porta_udp", 0));
    uint16_t porta_disp = static_cast<uint16_t>(cfg.get_int("HARDWARE", "volante_porta_udp", 20777));

    if (false) {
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
    while (true) {
        testi = osw::ottieni_testi_lingua(cfg, lingua);
        std::string lc = lingua;
        std::transform(lc.begin(), lc.end(), lc.begin(), ::tolower);
        if (!mappa_lingue.count(lc)) lc = "en";

        std::string combo_lang = mappa_lingue.at(lc);
        for (const auto& [k, label] : mappa_lingue) {
            if (k != lc) combo_lang += "|" + label;
        }

        std::string combo_sim = sim_selezionato;
        for (const auto& s : elenco_sim) {
            if (s != sim_selezionato) combo_sim += "|" + s;
        }

        std::string combo_out = "Auto / Tutti (UDP + USB + Web)|Solo Web Live Dash|Dispositivo UDP (Volante/App/Display)|Periferica USB HID (Volante/LED)|Dispositivo Seriale (MCU/Arduino)";
        std::string header_markup = "<b><span size='large'>" + testi.at("title") + "</span></b>\n<span foreground='#38bdf8'>" + testi.at("text") + "</span>";
        std::vector<std::string> form_opts = {
            "--forms",
            "--title=" + testi.at("title"),
            "--text=" + header_markup,
            "--ok-label=" + testi.at("btn_ok"),
            "--cancel-label=" + testi.at("btn_cancel"),
            "--add-entry=" + testi.at("label_nic"),
            "--add-entry=" + testi.at("label_ip"),
            "--add-entry=" + testi.at("label_vport"),
            "--add-entry=" + testi.at("label_gport"),
            "--add-combo=Modalita Output",
            "--combo-values=" + combo_out,
            "--add-combo=" + testi.at("label_lang"),
            "--combo-values=" + combo_lang,
            "--add-combo=Simulatore",
            "--combo-values=" + combo_sim,
            "--width=560"
        };

        std::string output;
        int rc = osw::lancia_finestra_zenity(form_opts, lc, &output);
        if (rc != 0) return 0;

        std::vector<std::string> campi;
        std::stringstream ss(output);
        std::string item;
        while (std::getline(ss, item, '|')) campi.push_back(item);

        if (campi.size() >= 1 && !campi.at(0).empty()) ip_nic = campi.at(0);
        if (campi.size() >= 2 && !campi.at(1).empty()) ip_display = campi.at(1);
        if (campi.size() >= 3 && !campi.at(2).empty()) {
            try { porta_disp = static_cast<uint16_t>(std::stoi(campi.at(2))); } catch (...) {}
        }
        if (campi.size() >= 4 && !campi.at(3).empty()) {
            try { porta_gioco = static_cast<uint16_t>(std::stoi(campi.at(3))); } catch (...) {}
        }

        if (campi.size() >= 5 && !campi.at(4).empty()) output_mode = campi.at(4);
        std::string nuova_lingua = lc;
        if (campi.size() >= 6 && !campi.at(5).empty()) {
            size_t dash = campi.at(5).find('-');
            std::string cod = (dash != std::string::npos) ? campi.at(5).substr(0, dash) : campi.at(5);
            while (!cod.empty() && std::isspace(static_cast<unsigned char>(cod.back()))) cod.pop_back();
            std::transform(cod.begin(), cod.end(), cod.begin(), ::tolower);
            if (mappa_lingue.count(cod)) nuova_lingua = cod;
        }
        if (campi.size() >= 7 && !campi.at(6).empty()) sim_selezionato = campi.at(6);
        if (sim_selezionato.find("Nessuno") != std::string::npos) {
            std::string recheck = osw::rileva_gioco_attivo();
            sim_selezionato = (recheck.find("Nessuno") == std::string::npos) ? recheck : "LMU (Le Mans Ultimate)";
        }

        cfg.set("SETTINGS", "language", nuova_lingua);
        cfg.set("HARDWARE", "nic_ip", ip_nic);
        cfg.set("HARDWARE", "volante_ip", ip_display);
        cfg.set("HARDWARE", "volante_porta_udp", std::to_string(porta_disp));
        cfg.set("SIMULATORE", "ascolto_porta_udp", std::to_string(porta_gioco));
        cfg.save(ini_path.string());

        if (nuova_lingua != lc) {
            lingua = nuova_lingua;
            continue;
        }
        break;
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

    // Finestra di stato Zenity in background per arrestare l'Hub in modo pulito
    std::thread gui_thread([&]() {
        std::string target_str = ip_display.empty() ? "Auto / Locale" : (ip_display + ":" + std::to_string(porta_disp));
        std::string corpo = "Simulatore: " + sim_selezionato +
                            "\nModalita Output: " + output_mode +
                            "\nPC NIC: " + ip_nic +
                            "\nTarget Output: " + target_str +
                            "\nPorta Gioco: " + porta_str +
                            "\nWeb Live Dash: http://127.0.0.1:" + std::to_string(web_port) +
                            "\n\n" + testi.at("info_text");
        #ifndef _WIN32
        osw::lancia_finestra_zenity({"--info", "--title=" + testi.at("info_title"), "--text=" + corpo, "--ok-label=" + testi.at("info_ok"), "--width=460"}, lingua);
        g_running = false;
#endif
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




