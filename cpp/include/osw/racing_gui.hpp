#pragma once
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <atomic>
#include <mutex>
#include "osw/ini_config.hpp"
#include "osw/output_router.hpp"
#include "osw/web_server.hpp"

namespace osw {

    struct LauncherConfig {
        std::string lingua;
        std::string ip_nic;
        std::string ip_display;
        uint16_t porta_disp = 20777;
        uint16_t porta_gioco = 0;
        std::string output_mode;
        std::string sim_selezionato;
    };

    bool show_racing_launcher(
        IniConfig& cfg,
        const std::string& ini_path,
        const std::map<std::string, std::string>& mappa_lingue,
        const std::vector<std::string>& elenco_sim,
        LauncherConfig& out_cfg,
        std::map<std::string, std::string>& out_testi
    );

    void run_racing_status_window(
        const LauncherConfig& active_cfg,
        const std::map<std::string, std::string>& testi,
        uint16_t web_port,
        LiveDashServer& web_server,
        const DashState& dash_state,
        std::mutex& dash_mtx,
        std::atomic<bool>& g_running
    );

    bool run_installer_wizard(const std::string& lang_code, const std::string& root_pkg);

} // namespace osw
