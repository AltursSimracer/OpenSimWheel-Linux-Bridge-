#include <filesystem>
#include "osw/web_server.hpp"
#include <fstream>
#include <sstream>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <array>
#include <algorithm>

namespace osw {

    static void close_sock(SocketHandle s) {
        if (s != INVALID_SOCK) {
#ifdef _WIN32
            ::closesocket(s);
#else
            ::close(s);
#endif
        }
    }

    static std::string escape_json(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 4);
        for (char c : s) {
            if (c == '"') out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else out += c;
        }
        return out;
    }

    LiveDashServer::LiveDashServer(DashState& shared_state, std::mutex& state_mutex, const std::string& web_dir)
    : state_(shared_state), mtx_(state_mutex), web_dir_(web_dir) {}

    LiveDashServer::~LiveDashServer() {
        stop();
    }

    bool LiveDashServer::start(uint16_t port) {
        if (running_.load()) return true;
#ifdef _WIN32
        UdpSocket ensure_wsa;
#endif
        #ifdef SOCK_CLOEXEC
        server_fd_ = ::socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
#else
        server_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
#endif
        if (server_fd_ == INVALID_SOCK) return false;

        int opt = 1;
        ::setsockopt(server_fd_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&opt), sizeof(opt));

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(port);

        if (::bind(server_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
            close_sock(server_fd_);
            server_fd_ = INVALID_SOCK;
            return false;
        }

        if (::listen(server_fd_, 16) < 0) {
            close_sock(server_fd_);
            server_fd_ = INVALID_SOCK;
            return false;
        }

        running_ = true;
        accept_thread_ = std::thread(&LiveDashServer::accept_loop, this);
        return true;
    }

    void LiveDashServer::stop() {
        running_ = false;
        if (server_fd_ != INVALID_SOCK) {
#ifdef _WIN32
            ::shutdown(server_fd_, SD_BOTH);
#else
            ::shutdown(server_fd_, SHUT_RDWR);
#endif
            close_sock(server_fd_);
            server_fd_ = INVALID_SOCK;
        }
        if (accept_thread_.joinable()) {
            accept_thread_.join();
        }
    }

    void LiveDashServer::accept_loop() {
        while (running_) {
            sockaddr_in client_addr{};
            socklen_t len = sizeof(client_addr);
            SocketHandle cfd = ::accept(server_fd_, reinterpret_cast<sockaddr*>(&client_addr), &len);
            if (cfd == INVALID_SOCK) continue;
            std::thread(&LiveDashServer::handle_client, this, cfd).detach();
        }
    }

    std::string LiveDashServer::build_telemetry_json() {
        std::lock_guard<std::mutex> lk(mtx_);
        lap_analyzer_.update(state_);
        double now = std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
        bool connected = (now - state_.last_ts) < 1.5;
        double hz = connected ? state_.hz : 0.0;

        if (state_.last_lap > 1.0 &&
            (lap_history_.empty() || std::abs(lap_history_.at(0).time - state_.last_lap) > 0.002 || lap_history_.at(0).lap != state_.lap - 1)) {
            LapHistoryEntry entry;
            entry.lap = std::max(1, state_.lap - 1);
            entry.time = std::round(state_.last_lap * 1000.0) / 1000.0;
            lap_history_.insert(lap_history_.begin(), entry);
            if (lap_history_.size() > 25) lap_history_.resize(25);
        }

        auto fix_imo = [](double t_val, const std::array<double, 3>& imo) -> std::array<double, 3> {
            if (t_val > 0.0 && imo.at(0) == 0.0 && imo.at(1) == 0.0 && imo.at(2) == 0.0) {
                return {t_val, t_val, t_val};
            }
            return imo;
        };

        auto imo_fl = fix_imo(state_.tyre_fl, state_.tyre_fl_imo);
        auto imo_fr = fix_imo(state_.tyre_fr, state_.tyre_fr_imo);
        auto imo_rl = fix_imo(state_.tyre_rl, state_.tyre_rl_imo);
        auto imo_rr = fix_imo(state_.tyre_rr, state_.tyre_rr_imo);

        auto sess = std::make_pair(state_.track, state_.car);
        if (sess != last_session_) {
            delta_tracker_.reset_session();
            last_session_ = sess;
        }
        double dist = state_.lap_dist > 0.0 ? state_.lap_dist : (state_.lap_progress * 5000.0);
        delta_tracker_.update(
            state_.lap, dist, state_.cur_lap, state_.last_lap,
            state_.lap_valid, state_.in_pit,
            state_.delta_last, state_.delta_best, state_.delta_ext,
            state_.predicted_lap
        );
        state_.predicted_valid = state_.lap_valid;

        auto serialize_delta = [](const DeltaResult& d) -> std::string {
            std::ostringstream ds;
            ds << std::fixed << std::setprecision(3);
            ds << "{\"available\":" << (d.available ? "true" : "false");
            if (d.available && d.value.has_value()) {
                ds << ",\"value\":" << *d.value
                   << ",\"ref_lap\":" << d.ref_lap
                   << ",\"ref_total_time\":" << d.ref_total_time
                   << ",\"reason\":null";
            } else {
                ds << ",\"value\":null,\"reason\":\"" << reason_to_str(d.reason) << "\"";
            }
            ds << "}";
            return ds.str();
        };

        auto clean_num = [](double v) -> double { return std::isfinite(v) ? v : 0.0; };
        std::ostringstream ss;
        ss << std::fixed << std::setprecision(2);
        ss << "{"
           << "\"connected\":" << (connected ? "true" : "false") << ","
           << "\"sim\":\"" << escape_json(state_.sim) << "\","
           << "\"gear\":\"" << escape_json(state_.gear) << "\","
           << "\"speed\":" << state_.speed << ","
           << "\"rpm\":" << state_.rpm << ","
           << "\"max_rpm\":" << state_.max_rpm << ","
           << "\"led_pct\":" << state_.led_pct << ","
           << "\"fuel\":" << clean_num(state_.fuel) << ","
           << "\"fuel_cap\":" << clean_num(state_.fuel_cap) << ","
           << "\"fuel_laps\":" << clean_num(state_.fuel_laps) << ","
           << "\"delta_t\":" << std::setprecision(3) << clean_num(state_.delta_t) << std::setprecision(2) << ","
           << "\"brake_fl\":" << clean_num(state_.brake_fl) << ","
           << "\"brake_fr\":" << clean_num(state_.brake_fr) << ","
           << "\"brake_rl\":" << clean_num(state_.brake_rl) << ","
           << "\"brake_rr\":" << clean_num(state_.brake_rr) << ","
           << "\"brake_warn\":" << state_.brake_warn << ","
           << "\"top_speed\":" << state_.top_speed << ",\"throttle\":" << clean_num(state_.throttle) << ",\"brake\":" << clean_num(state_.brake) << ",\"clutch\":" << clean_num(state_.clutch) << "," 
           << "\"tc\":" << (state_.pxn_manual_tc_on ? state_.pxn_manual_tc : state_.tc) << ","
           << "\"abs\":" << (state_.pxn_manual_abs_on ? state_.pxn_manual_abs : state_.abs) << ","
           << "\"bias\":" << (state_.pxn_manual_bb_on ? state_.pxn_manual_bb : state_.bias) << ","
           << "\"brake_bias\":" << (state_.pxn_manual_bb_on ? state_.pxn_manual_bb : state_.brake_bias) << ","
           << "\"flag\":\"" << escape_json(state_.flag) << "\","
           << "\"ers\":" << clean_num(state_.ers) << ","
           << "\"battery_pct\":" << clean_num(state_.ers) << ","
           << "\"ers_active\":" << state_.ers_active << ","
           << "\"ers_charging\":" << state_.ers_charging << ","
           << "\"ers_mode\":" << state_.ers_mode << ","
           << "\"drs\":" << (state_.pxn_manual_drs_on ? state_.pxn_manual_drs : state_.drs) << ","
           << "\"drs_avail\":" << state_.drs_avail << ","
           << "\"engine_temp\":" << state_.engine_temp << ","
           << "\"tyre_fl\":" << clean_num(state_.tyre_fl) << ","
           << "\"tyre_fr\":" << clean_num(state_.tyre_fr) << ","
           << "\"tyre_rl\":" << clean_num(state_.tyre_rl) << ","
           << "\"tyre_rr\":" << clean_num(state_.tyre_rr) << ","
           << "\"has_imo\":" << (state_.has_imo ? "true" : "false") << ","
           << "\"tyre_fl_imo\":[" << imo_fl.at(0) << "," << imo_fl.at(1) << "," << imo_fl.at(2) << "],"
           << "\"tyre_fr_imo\":[" << imo_fr.at(0) << "," << imo_fr.at(1) << "," << imo_fr.at(2) << "],"
           << "\"tyre_rl_imo\":[" << imo_rl.at(0) << "," << imo_rl.at(1) << "," << imo_rl.at(2) << "],"
           << "\"tyre_rr_imo\":[" << imo_rr.at(0) << "," << imo_rr.at(1) << "," << imo_rr.at(2) << "],"
           << "\"tyre_press\":[" << state_.tyre_press.at(0) << "," << state_.tyre_press.at(1) << "," << state_.tyre_press.at(2) << "," << state_.tyre_press.at(3) << "],"
           << "\"tyre_wear\":[" << state_.tyre_wear.at(0) << "," << state_.tyre_wear.at(1) << "," << state_.tyre_wear.at(2) << "," << state_.tyre_wear.at(3) << "],"
           << std::setprecision(3)
           << "\"lap_times\":{"
           << "\"last\":" << (delta_tracker_.last_valid_time() > 0.0 ? delta_tracker_.last_valid_time() : state_.last_lap) << ","
           << "\"best\":" << (delta_tracker_.session_best_time() > 0.0 ? delta_tracker_.session_best_time() : state_.best_lap) << ","
           << "\"predicted\":" << state_.predicted_lap << ","
           << "\"predicted_valid\":" << (state_.predicted_valid ? "true" : "false")
           << "},"
           << "\"deltas\":{"
           << "\"vs_last_lap\":" << serialize_delta(state_.delta_last) << ","
           << "\"vs_session_best\":" << serialize_delta(state_.delta_best) << ","
           << "\"vs_external_ref\":" << serialize_delta(state_.delta_ext)
           << "},"
           << "\"cur_lap\":" << clean_num(state_.cur_lap) << "," << "\"best_lap\":" << clean_num(state_.best_lap) << ","
           << "\"last_lap\":" << clean_num(state_.last_lap) << ","
           << "\"lap\":" << state_.lap << ","
           << "\"pos\":" << clean_num(state_.pos) << ","
           << "\"packets\":" << state_.packets << ","
           << std::setprecision(1)
           << "\"hz\":" << clean_num(hz) << ","
           << "\"lap_history\":[";

        for (size_t i = 0; i < lap_history_.size(); ++i) {
            if (i > 0) ss << ",";
            ss << "{\"lap\":" << lap_history_.at(i).lap
               << ",\"time\":" << std::setprecision(3) << lap_history_.at(i).time
               << ",\"s1\":" << lap_history_.at(i).s1
               << ",\"s2\":" << lap_history_.at(i).s2
               << ",\"s3\":" << lap_history_.at(i).s3 << "}";
        }
        ss << "],\"standings\":[";
        for (size_t i = 0; i < state_.standings.size(); ++i) {
            if (i > 0) ss << ",";
            ss << "{\"pos\":" << state_.standings.at(i).pos
               << ",\"driver\":\"" << escape_json(state_.standings.at(i).driver) << "\""
               << ",\"car\":\"" << escape_json(state_.standings.at(i).car) << "\""
               << ",\"lap\":" << state_.standings.at(i).lap
               << ",\"best_lap\":" << std::setprecision(3) << state_.standings.at(i).best_lap
               << ",\"last_lap\":" << state_.standings.at(i).last_lap << "}";
        }
        ss << "]}";
        return ss.str();
    }

    void LiveDashServer::handle_client(SocketHandle client_fd) {
        std::array<char, 2048> req_buf{};
        auto n = ::recv(client_fd, req_buf.data(), static_cast<int>(req_buf.size() - 1), 0);
        if (n <= 0) {
            close_sock(client_fd);
            return;
        }

        std::istringstream req_stream(req_buf.data());
        std::string method, path;
        req_stream >> method >> path;

        auto send_http = [&](int code, const std::string& ctype, const std::string& body) {
            std::ostringstream resp;
            resp << "HTTP/1.1 " << code << (code == 200 ? " OK\r\n" : " Not Found\r\n")
                 << "Content-Type: " << ctype << "\r\n"
                 << "Access-Control-Allow-Origin: *\r\n"
                 << "Cache-Control: no-store\r\n"
                 << "Content-Length: " << body.size() << "\r\n"
                 << "Connection: close\r\n\r\n"
                 << body;
            std::string full = resp.str();
#ifdef _WIN32
            ::send(client_fd, full.data(), static_cast<int>(full.size()), 0);
#else
            ::send(client_fd, full.data(), static_cast<int>(full.size()), MSG_NOSIGNAL);
#endif
        };

        if (path == "/api/telemetry") {
            send_http(200, "application/json", build_telemetry_json());
        } else if (path == "/api/laps") {
            std::ifstream csv_in("logs/telemetry_laps.csv");
            std::ostringstream js;
            js << "[";
            std::string line;
            bool first_row = true;
            if (csv_in.is_open() && std::getline(csv_in, line)) {
                while (std::getline(csv_in, line)) {
                    if (line.empty()) continue;
                    std::vector<std::string> cols;
                    std::string cur;
                    bool in_q = false;
                    for (char ch : line) {
                        if (ch == '"') { in_q = !in_q; }
                        else if (ch == ',' && !in_q) { cols.push_back(cur); cur.clear(); }
                        else { cur.push_back(ch); }
                    }
                    cols.push_back(cur);
                    if (cols.size() >= 12) {
                        if (!first_row) js << ",";
                        first_row = false;
                        js << "{"
                           << "\"ts\":\"" << escape_json(cols[0]) << "\","
                           << "\"sim\":\"" << escape_json(cols[1]) << "\","
                           << "\"lap\":" << cols[2] << ","
                           << "\"time\":" << cols[3] << ","
                           << "\"s1\":" << cols[4] << ","
                           << "\"s2\":" << cols[5] << ","
                           << "\"s3\":" << cols[6] << ","
                           << "\"top_speed\":" << cols[7] << ","
                           << "\"fuel\":" << cols[8] << ","
                           << "\"tyre\":" << cols[9] << ","
                           << "\"brake\":" << cols[10] << ","
                           << "\"delta\":" << cols[11]
                           << "}";
                    }
                }
            }
            js << "]";
            send_http(200, "application/json", js.str());
        } else if (path == "/api/laps/clear") {
            std::error_code ec;
            std::filesystem::remove("logs/telemetry_laps.csv", ec);
            send_http(200, "application/json", "{\"ok\":true}");
        } else {
            std::string fname = "livedash_hybrid.html";
            {
                std::lock_guard<std::mutex> lk(mtx_);
                if (default_dash_ == "gt3") {
                    fname = "livedash_gt3.html";
                } else if (default_dash_ == "hybrid") {
                    fname = "livedash_hybrid.html";
                } else if (default_dash_ == "dtm") {
                    fname = "livedash_dtm90s.html";
                } else if (default_dash_ == "70s") {
                    fname = "livedash_70s_road.html";
                } else if (default_dash_ == "80s") {
                    fname = "livedash_80s_race.html";
                } else if (default_dash_ == "classic") {
                    fname = "livedash_classic.html";
                } else if (default_dash_ == "timing") {
                    fname = "timing.html";
                } else if (default_dash_ == "alfa") {
                    fname = "livedash.html";
                } else if (default_dash_ == "laps") {
                    fname = "laps.html";
                } else if (!state_.sim.empty() && state_.ers <= 0.1 &&
                    state_.sim.find("Le Mans") == std::string::npos &&
                    state_.sim.find("LMU") == std::string::npos &&
                    state_.sim.find("rFactor") == std::string::npos &&
                    state_.sim.find("RF2") == std::string::npos) {
                    fname = "livedash_gt3.html";
                }
            }
            if (path == "/gt3" || path == "/gt3.html" || path == "/livedash_gt3.html") fname = "livedash_gt3.html";
            else if (path == "/hybrid" || path == "/hybrid.html" || path == "/livedash_hybrid.html") fname = "livedash_hybrid.html";
            else if (path == "/dtm" || path == "/dtm.html" || path == "/livedash_dtm90s.html") fname = "livedash_dtm90s.html";
            else if (path == "/70s" || path == "/70s.html" || path == "/livedash_70s_road.html") fname = "livedash_70s_road.html";
            else if (path == "/80s" || path == "/80s.html" || path == "/livedash_80s_race.html") fname = "livedash_80s_race.html";
            else if (path == "/classic" || path == "/classic.html" || path == "/livedash_classic.html") fname = "livedash_classic.html";
            else if (path == "/timing" || path == "/timing.html") fname = "timing.html";
            else if (path == "/laps" || path == "/laps.html") fname = "laps.html";
            else if (path == "/alfa" || path == "/alfa.html" || path == "/livedash.html") fname = "livedash.html";

            std::ifstream f(web_dir_ + "/" + fname, std::ios::binary);
            if (f.is_open()) {
                std::string html((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                send_http(200, "text/html; charset=utf-8", html);
            } else {
                send_http(404, "text/plain", "404 Not Found");
            }
        }
        close_sock(client_fd);
    }

} // namespace osw
