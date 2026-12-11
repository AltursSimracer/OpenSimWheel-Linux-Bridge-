#pragma once
#include "osw/dash_state.hpp"
#include "osw/udp_socket.hpp"
#include "osw/DeltaTracker.hpp"
#include "osw/lap_analyzer.hpp"
#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <atomic>
#include <cstdint>
#include <utility>

namespace osw {

    struct LapHistoryEntry {
        int lap{1};
        double time{0.0};
        double s1{0.0};
        double s2{0.0};
        double s3{0.0};
    };

    class LiveDashServer {
    public:
        LiveDashServer(DashState& shared_state, std::mutex& state_mutex, const std::string& web_dir);
        ~LiveDashServer();

        bool start(uint16_t port = 8080);
        void stop();
        bool is_running() const { return running_.load(); }
        void set_default_dash(const std::string& dash) {
            std::lock_guard<std::mutex> lk(mtx_);
            default_dash_ = dash;
        }
        std::string default_dash() const {
            std::lock_guard<std::mutex> lk(mtx_);
            return default_dash_;
        }

    private:
        void accept_loop();
        void handle_client(SocketHandle client_fd);
        std::string build_telemetry_json();

        DashState& state_;
        std::mutex& mtx_;
        std::string web_dir_;
        std::string default_dash_{"auto"};
        SocketHandle server_fd_{INVALID_SOCK};
        std::atomic<bool> running_{false};
        std::thread accept_thread_;
        std::vector<LapHistoryEntry> lap_history_;
        DeltaTracker delta_tracker_;
        LapAnalyzer lap_analyzer_;
        std::pair<std::string, std::string> last_session_{"", ""};
    };

} // namespace osw
