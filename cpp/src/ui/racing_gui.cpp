#include <filesystem>
#include <fstream>
#include <algorithm>
#include "osw/web_server.hpp"
#include "osw/racing_gui.hpp"
#include "osw/net_scanner.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <cstring>
#include <cstdio>
#ifndef _WIN32
#include <linux/joystick.h>
#include <glob.h>
#include <fcntl.h>
#include <unistd.h>
#endif
#include <thread>
#include <atomic>
#include <mutex>

#include <algorithm>
#include <cmath>

namespace osw {

    static void center_glfw_window(GLFWwindow* window, int w, int h) {
        if (GLFWmonitor* mon = glfwGetPrimaryMonitor()) {
            int mx = 0, my = 0, mw = 0, mh = 0;
            glfwGetMonitorWorkarea(mon, &mx, &my, &mw, &mh);
            if (mw > 0 && mh > 0) {
                glfwSetWindowPos(window, mx + (mw - w) / 2, my + (mh - h) / 2);
                return;
            }
            if (const GLFWvidmode* vm = glfwGetVideoMode(mon)) {
                glfwSetWindowPos(window, (vm->width - w) / 2, (vm->height - h) / 2);
            }
        }
    }

    static void apply_motorsport_theme() {
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding = 0.0f;
        style.FrameRounding = 6.0f;
        style.PopupRounding = 6.0f;
        style.GrabRounding = 6.0f;
        style.FramePadding = ImVec2(8.0f, 5.0f);
        style.ItemSpacing = ImVec2(8.0f, 5.0f);
        style.CellPadding = ImVec2(6.0f, 3.0f);
        style.WindowPadding = ImVec2(16.0f, 12.0f);
        style.FrameBorderSize = 1.0f;

        ImVec4* c = style.Colors;
        c[ImGuiCol_WindowBg]       = ImVec4(0.055f, 0.067f, 0.090f, 1.00f);
        c[ImGuiCol_ChildBg]        = ImVec4(0.082f, 0.102f, 0.137f, 1.00f);
        c[ImGuiCol_PopupBg]        = ImVec4(0.082f, 0.102f, 0.137f, 0.98f);
        c[ImGuiCol_Border]         = ImVec4(0.200f, 0.255f, 0.333f, 0.70f);
        c[ImGuiCol_FrameBg]        = ImVec4(0.105f, 0.133f, 0.180f, 1.00f);
        c[ImGuiCol_FrameBgHovered] = ImVec4(0.145f, 0.185f, 0.250f, 1.00f);
        c[ImGuiCol_FrameBgActive]  = ImVec4(0.180f, 0.230f, 0.310f, 1.00f);
        c[ImGuiCol_Text]           = ImVec4(0.945f, 0.960f, 0.980f, 1.00f);
        c[ImGuiCol_TextDisabled]   = ImVec4(0.550f, 0.620f, 0.710f, 1.00f);
        c[ImGuiCol_Header]         = ImVec4(0.860f, 0.150f, 0.150f, 0.85f);
        c[ImGuiCol_HeaderHovered]  = ImVec4(0.930f, 0.220f, 0.220f, 0.95f);
        c[ImGuiCol_HeaderActive]   = ImVec4(0.750f, 0.100f, 0.100f, 1.00f);
        c[ImGuiCol_Button]         = ImVec4(0.063f, 0.650f, 0.430f, 1.00f);
        c[ImGuiCol_ButtonHovered]  = ImVec4(0.080f, 0.760f, 0.510f, 1.00f);
        c[ImGuiCol_ButtonActive]   = ImVec4(0.045f, 0.540f, 0.360f, 1.00f);
        c[ImGuiCol_Separator]      = ImVec4(0.220f, 0.280f, 0.360f, 0.60f);
    }

    static ImFont* g_popup_font = nullptr;

    static void setup_crisp_font() {
        ImGuiIO& io = ImGui::GetIO();
        g_popup_font = nullptr;
        const char* candidates[] = {
            "/usr/share/fonts/liberation-sans-fonts/LiberationSans-Regular.ttf",
            "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",
            "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
            "/usr/share/fonts/TTF/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/google-noto/NotoSans-Regular.ttf",
            "/usr/share/fonts/noto/NotoSans-Regular.ttf"
        };
        for (const char* fp : candidates) {
            if (std::filesystem::exists(fp)) {
                if (io.Fonts->AddFontFromFileTTF(fp, 16.5f) != nullptr) {
                    g_popup_font = io.Fonts->AddFontFromFileTTF(fp, 18.5f);
                    io.FontGlobalScale = 1.0f;
                    return;
                }
            }
        }
        io.Fonts->AddFontDefault();
        io.FontGlobalScale = 1.15f;
    }

    static std::string detect_sim_code_gui() {
#ifndef _WIN32
        std::error_code ec;
        for (const auto& entry : std::filesystem::directory_iterator("/proc", ec)) {
            if (!entry.is_directory(ec)) continue;
            std::string pid_str = entry.path().filename().string();
            if (pid_str.empty() || !std::all_of(pid_str.begin(), pid_str.end(), ::isdigit)) continue;
            std::string hay;
            { std::ifstream fc(entry.path() / "comm"); std::string c; if (std::getline(fc, c)) hay += c + " "; }
            {
                std::ifstream fa(entry.path() / "cmdline", std::ios::binary);
                std::string a((std::istreambuf_iterator<char>(fa)), std::istreambuf_iterator<char>());
                for (char& ch : a) if (ch == static_cast<char>(0)) ch = ' ';
                hay += a;
            }
            if (hay.empty()) continue;
            std::string low = hay;
            std::transform(low.begin(), low.end(), low.begin(), [](unsigned char c) { return std::tolower(c); });
            if (low.find("appid=2399420") != std::string::npos || low.find("appid=2399420") != std::string::npos || low.find("le mans ultimate") != std::string::npos) return "LMU";
            if (low.find("appid=805550") != std::string::npos || low.find("appid=805550") != std::string::npos || low.find("ac2-win64-shipping") != std::string::npos || low.find("acc.exe") != std::string::npos) return "ACC";
            if (low.find("appid=3058630") != std::string::npos || low.find("appid=3058630") != std::string::npos || low.find("assettocorsaevo") != std::string::npos) return "ACE";
            if (low.find("appid=244210") != std::string::npos || low.find("appid=244210") != std::string::npos || low.find("acs.exe") != std::string::npos || low.find("assettocorsa.exe") != std::string::npos) return "AC";
            if (low.find("appid=211500") != std::string::npos || low.find("appid=211500") != std::string::npos || low.find("rrre64.exe") != std::string::npos || low.find("rrre.exe") != std::string::npos) return "RRRE";
            if (low.find("appid=365960") != std::string::npos || low.find("appid=365960") != std::string::npos || low.find("rfactor2.exe") != std::string::npos) return "RF2";
        }
#endif
        return "";
    }

    void draw_racing_banner(const std::string& title, const std::string& subtitle, float rpm_ratio = -1.0f) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 p = ImGui::GetCursorScreenPos();
        float w = ImGui::GetContentRegionAvail().x;
        float h = 68.0f;

        dl->AddRectFilled(p, ImVec2(p.x + w, p.y + h), IM_COL32(18, 24, 34, 255), 8.0f);
        dl->AddRect(p, ImVec2(p.x + w, p.y + h), IM_COL32(56, 189, 248, 90), 8.0f, 0, 1.5f);

        int num_leds = 15;
        float led_gap = 4.0f;
        float led_w = (w - 28.0f - (num_leds - 1) * led_gap) / num_leds;
        int lit = (rpm_ratio < 0.0f) ? num_leds : static_cast<int>(std::round(std::clamp(rpm_ratio, 0.0f, 1.0f) * num_leds));
        for (int i = 0; i < num_leds; ++i) {
            ImU32 col = IM_COL32(35, 42, 54, 255);
            if (i < lit) {
                if (i < 5) col = IM_COL32(16, 185, 129, 255);
                else if (i < 10) col = IM_COL32(239, 68, 68, 255);
                else col = IM_COL32(168, 85, 247, 255);
            }
            float lx = p.x + 14.0f + i * (led_w + led_gap);
            dl->AddRectFilled(ImVec2(lx, p.y + 8.0f), ImVec2(lx + led_w, p.y + 15.0f), col, 3.0f);
        }

        float fx = p.x + 14.0f, fy = p.y + 24.0f, sq = 8.0f;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 4; ++c) {
                ImU32 sc = ((r + c) % 2 == 0) ? IM_COL32(245, 248, 255, 255) : IM_COL32(20, 25, 35, 255);
                dl->AddRectFilled(ImVec2(fx + c * sq, fy + r * sq), ImVec2(fx + (c + 1) * sq, fy + (r + 1) * sq), sc);
            }
        }
        dl->AddRect(ImVec2(fx, fy), ImVec2(fx + 4 * sq, fy + 3 * sq), IM_COL32(148, 163, 184, 180));

        dl->AddText(ImVec2(fx + 42.0f, p.y + 21.0f), IM_COL32(248, 250, 252, 255), title.c_str());
        dl->AddText(ImVec2(fx + 42.0f, p.y + 40.0f), IM_COL32(56, 189, 248, 255), subtitle.c_str());
        ImGui::Dummy(ImVec2(w, h + 4.0f));
    }

    bool show_racing_launcher(
        IniConfig& cfg,
        const std::string& ini_path,
        const std::map<std::string, std::string>& mappa_lingue,
        const std::vector<std::string>& elenco_sim,
        LauncherConfig& out_cfg,
        std::map<std::string, std::string>& out_testi
    ) {
        if (!glfwInit()) return false;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

        const int win_w = 740, win_h = 580;
        GLFWwindow* window = glfwCreateWindow(win_w, win_h, "OpenSimWheel - Pit-Wall Launcher", nullptr, nullptr);
        if (!window) { glfwTerminate(); return false; }
        center_glfw_window(window, win_w, win_h);
        glfwMakeContextCurrent(window); glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_TRUE);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        setup_crisp_font();
        apply_motorsport_theme();

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 130");

        char buf_nic[64]{}, buf_disp[64]{}, buf_vport[16]{}, buf_gport[16]{};
        std::snprintf(buf_nic, sizeof(buf_nic), "%s", out_cfg.ip_nic.c_str());
        std::snprintf(buf_disp, sizeof(buf_disp), "%s", out_cfg.ip_display.c_str());
        std::snprintf(buf_vport, sizeof(buf_vport), "%u", out_cfg.porta_disp);
        std::snprintf(buf_gport, sizeof(buf_gport), "%u", out_cfg.porta_gioco);

        const std::vector<std::string> output_modes = {
            "Auto / Tutti (UDP + USB + Web)",
            "Solo Web Live Dash",
            "Dispositivo UDP (Volante/App/Display)",
            "Periferica USB HID (Volante/LED)",
            "Dispositivo Seriale (MCU/Arduino)"
        };

        int idx_out = 0;
        for (int i = 0; i < (int)output_modes.size(); ++i)
            if (output_modes[i] == out_cfg.output_mode) idx_out = i;

        int idx_sim = 0;
        for (int i = 0; i < (int)elenco_sim.size(); ++i)
            if (elenco_sim[i] == out_cfg.sim_selezionato) idx_sim = i;

        std::vector<std::string> lang_keys, lang_labels;
        for (const auto& [k, lbl] : mappa_lingue) {
            lang_keys.push_back(k);
            lang_labels.push_back(lbl);
        }
        int idx_lang = 0;
        for (int i = 0; i < (int)lang_keys.size(); ++i)
            if (lang_keys[i] == out_cfg.lingua) idx_lang = i;

        out_testi = ottieni_testi_lingua(cfg, out_cfg.lingua);
        bool started = false;

        std::mutex upd_mtx;
        std::string latest_release_tag;
        std::thread([&]() {
#ifndef _WIN32
            FILE* fp = ::popen("curl -fsSL --max-time 2 https://github.com 2>/dev/null | grep -oE '\"tag_name\":[[:space:]]*\"[^\"]+\"' | head -n1 | cut -d'\"' -f4", "r");
            if (fp) {
                char buf[64]{};
                if (std::fgets(buf, sizeof(buf), fp)) {
                    std::string tag(buf);
                    while (!tag.empty() && (tag.back() == '\n' || tag.back() == '\r' || tag.back() == ' ')) tag.pop_back();
                    if (!tag.empty() && tag != "v1.7.1") {
                        std::lock_guard<std::mutex> lk(upd_mtx);
                        latest_release_tag = tag;
                    }
                }
                ::pclose(fp);
            }
#endif
        }).detach();

        bool wiz_open = false;
        int wiz_step = 0;
        std::string wiz_dev_path;
        int wiz_btns[7] = {28, 29, 30, 31, 36, 37, 4};
        std::vector<int> wiz_fds;
        std::vector<std::string> wiz_paths;
        const char* wiz_prompts[7] = {
            "1/7: Gira o premi [ TC - ] (Decremento TC)",
            "2/7: Gira o premi [ TC + ] (Incremento TC)",
            "3/7: Gira o premi [ BB - ] (Brake Bias -)",
            "4/7: Gira o premi [ BB + ] (Brake Bias +)",
            "5/7: Gira o premi [ ABS - ] (Decremento ABS)",
            "6/7: Gira o premi [ ABS + ] (Incremento ABS)",
            "7/7: Premi il pulsante [ DRS ]"
        };

        bool user_picked_sim = false;
        double last_sim_scan_gui = -5.0;
        while (!glfwWindowShouldClose(window)) {
            if (!user_picked_sim && (glfwGetTime() - last_sim_scan_gui) >= 0.6) {
                last_sim_scan_gui = glfwGetTime();
                std::string det_code = detect_sim_code_gui();
                if (!det_code.empty()) {
                    for (int i = 0; i < (int)elenco_sim.size(); ++i) {
                        std::string up = elenco_sim[i];
                        std::transform(up.begin(), up.end(), up.begin(), [](unsigned char c) { return std::toupper(c); });
                        if (up.rfind(det_code + " ", 0) == 0 || up.find("(" + det_code + ")") != std::string::npos) {
                            idx_sim = i;
                            break;
                        }
                    }
                }
            }
            glfwWaitEventsTimeout(0.25);
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            int dw = 0, dh = 0, ww = 0, wh = 0;
            glfwGetFramebufferSize(window, &dw, &dh);
            glfwGetWindowSize(window, &ww, &wh);
            if (ww <= 0) ww = dw;
            if (wh <= 0) wh = dh;
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImVec2((float)ww, (float)wh));
            ImGui::Begin("##MainLauncher", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

            draw_racing_banner(out_testi["title"], "MOTORSPORT TELEMETRY ENGINE  |  LOW-CPU CORE");
            {
                std::string new_tag;
                { std::lock_guard<std::mutex> lk(upd_mtx); new_tag = latest_release_tag; }
                if (!new_tag.empty()) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.10f, 0.55f, 0.25f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.15f, 0.70f, 0.35f, 1.0f));
                    std::string upd_lbl = "NUOVO AGGIORNAMENTO DISPONIBILE: " + new_tag + "  (Clicca per scaricare)";
                    if (ImGui::Button(upd_lbl.c_str(), ImVec2(-1, 26))) {
                        (void)std::system("gio open 'https://github.com' >/dev/null 2>&1 || setsid -f xdg-open 'https://github.com' >/dev/null 2>&1");
                    }
                    ImGui::PopStyleColor(2);
                }
            }

            ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.08f, 0.14f, 0.20f, 1.00f));
            ImGui::BeginChild("##NoticeBox", ImVec2(-1, 40), true);
            ImGui::TextWrapped("%s", out_testi["text"].c_str());
            ImGui::EndChild();
            ImGui::PopStyleColor();

            if (ImGui::BeginTable("##FormGrid", 2, ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn("Label", ImGuiTableColumnFlags_WidthFixed, 210.0f);
                ImGui::TableSetupColumn("Input", ImGuiTableColumnFlags_WidthStretch);

                auto row_input = [&](const std::string& lbl, const char* id, char* buf, size_t sz, const char* hint) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::Text("%s", lbl.c_str());
                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetNextItemWidth(-1);
                    ImGui::InputTextWithHint(id, hint, buf, sz);
                };

                row_input(out_testi["label_nic"], "##nic", buf_nic, sizeof(buf_nic), "Auto (Ethernet / Wi-Fi)");
                {
                    std::string ip_lan = osw::rileva_ip_cablato();
                    std::string ip_wlan = osw::rileva_ip_wifi();
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.45f, 1.0f), "LiveDash Cablato (LAN)");
                    ImGui::TableSetColumnIndex(1);
                    if (!ip_lan.empty()) {
                        ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.45f, 1.0f), "http://%s:8080/", ip_lan.c_str());
                        if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                        if (ImGui::IsItemClicked()) {
                            std::string u = "gio open \"http://" + ip_lan + ":8080/\" >/dev/null 2>&1 || setsid -f xdg-open \"http://" + ip_lan + ":8080/\" >/dev/null 2>&1";
                            (void)std::system(u.c_str());
                        }
                    } else {
                        ImGui::TextDisabled("Non collegato");
                    }

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextColored(ImVec4(0.35f, 0.78f, 1.0f, 1.0f), "LiveDash Wi-Fi (WLAN)");
                    ImGui::TableSetColumnIndex(1);
                    if (!ip_wlan.empty())
                        ImGui::TextColored(ImVec4(0.35f, 0.78f, 1.0f, 1.0f), "http://%s:8080/", ip_wlan.c_str());
                    else
                        ImGui::TextDisabled("Non collegato");
                }
                row_input(out_testi["label_ip"], "##disp", buf_disp, sizeof(buf_disp), "Auto / IP Display (es. 192.168.1.25)");
                row_input(out_testi["label_vport"], "##vport", buf_vport, sizeof(buf_vport), "20777");
                row_input(out_testi["label_gport"], "##gport", buf_gport, sizeof(buf_gport), "0 = Auto-Sniffer");
                {
                    static int shift_pct = std::clamp(cfg.get_int("NETWORK", "SHIFT_PCT", 94), 85, 99);
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(ImVec4(0.95f, 0.72f, 0.25f, 1.0f), "LED Shift Point (%%)");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetNextItemWidth(-1.0f);
                    if (ImGui::SliderInt("##shiftpct", &shift_pct, 85, 99, "%d%%")) {
                        cfg.set("NETWORK", "SHIFT_PCT", std::to_string(shift_pct));
                        cfg.save(ini_path);
                    }
                }

                auto row_combo = [&](const std::string& lbl, const char* id, const std::vector<std::string>& items, int& idx, bool is_lang) {
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::Text("%s", lbl.c_str());
                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetNextItemWidth(-1);
                    if (!items.empty() && ImGui::BeginCombo(id, items[idx].c_str())) {
                        for (int i = 0; i < (int)items.size(); ++i) {
                            bool sel = (idx == i);
                            if (ImGui::Selectable(items[i].c_str(), sel)) {
                                idx = i;
                                if (is_lang) {
                                    out_cfg.lingua = lang_keys[idx];
                                    out_testi = ottieni_testi_lingua(cfg, out_cfg.lingua);
                                }
                            }
                            if (sel) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                };

                row_combo("Output Mode", "##outmode", output_modes, idx_out, false);
                {
                    static std::vector<std::string> ser_ports;
                    static int idx_ser = 0;
                    static bool ser_init = false;
                    auto scan_serial_ports = [&]() {
                        std::string cur_val = cfg.get("HARDWARE", "serial_port", cfg.get("PROTOCOLLI", "serial_port", "auto"));
                        ser_ports = {"auto", "Disabilitato"};
#ifndef _WIN32
                        glob_t sgl{};
                        if (::glob("/dev/ttyACM*", 0, nullptr, &sgl) == 0) {
                            for (size_t i = 0; i < sgl.gl_pathc; ++i) ser_ports.emplace_back(sgl.gl_pathv[i]);
                            ::globfree(&sgl);
                        }
                        if (::glob("/dev/ttyUSB*", 0, nullptr, &sgl) == 0) {
                            for (size_t i = 0; i < sgl.gl_pathc; ++i) ser_ports.emplace_back(sgl.gl_pathv[i]);
                            ::globfree(&sgl);
                        }
#else
                        for (int c = 1; c <= 16; ++c) ser_ports.push_back("COM" + std::to_string(c));
#endif
                        if (!cur_val.empty() && cur_val != "Disabilitato" &&
                            std::find(ser_ports.begin(), ser_ports.end(), cur_val) == ser_ports.end()) {
                            ser_ports.push_back(cur_val);
                        }
                        idx_ser = 0;
                        if (cur_val.empty() || cur_val == "Disabilitato") idx_ser = 1;
                        else {
                            for (int i = 0; i < (int)ser_ports.size(); ++i) {
                                if (ser_ports[i] == cur_val) { idx_ser = i; break; }
                            }
                        }
                    };
                    if (!ser_init) { scan_serial_ports(); ser_init = true; }
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::AlignTextToFramePadding();
                    ImGui::TextColored(ImVec4(0.35f, 0.85f, 0.95f, 1.0f), "Arduino / Serial Port");
                    ImGui::TableSetColumnIndex(1);
                    ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 56.0f);
                    if (!ser_ports.empty() && ImGui::BeginCombo("##serport", ser_ports[idx_ser].c_str())) {
                        for (int i = 0; i < (int)ser_ports.size(); ++i) {
                            bool sel = (idx_ser == i);
                            if (ImGui::Selectable(ser_ports[i].c_str(), sel)) {
                                idx_ser = i;
                                std::string val_to_save = (ser_ports[i] == "Disabilitato") ? "" : ser_ports[i];
                                cfg.set("HARDWARE", "serial_port", val_to_save);
                                cfg.set("PROTOCOLLI", "serial_port", val_to_save);
                                cfg.save(ini_path);
                                cfg.save("config.ini");
                            }
                            if (sel) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    ImGui::SameLine();
                    if (ImGui::Button("Scan##ser", ImVec2(-1.0f, 0.0f))) scan_serial_ports();
                }
                row_combo(out_testi["label_lang"], "##lang", lang_labels, idx_lang, true);
                int prev_idx_sim = idx_sim;
                row_combo("Simulator", "##sim", elenco_sim, idx_sim, false);
                if (idx_sim != prev_idx_sim) user_picked_sim = true;
                ImGui::EndTable();
            }

            if (ImGui::Button("Rileva Manettini Volante (Wizard TC / BB / ABS / DRS)", ImVec2(-1, 28))) {
#ifndef _WIN32
                for (int fd : wiz_fds) if (fd >= 0) ::close(fd);
                wiz_fds.clear(); wiz_paths.clear();
                glob_t gl{};
                if (::glob("/dev/input/by-id/*-joystick", 0, nullptr, &gl) == 0) {
                    for (size_t i = 0; i < gl.gl_pathc; ++i) {
                        std::string path = gl.gl_pathv[i];
                        if (path.find("-event-joystick") != std::string::npos) continue;
                        int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK);
                        if (fd >= 0) {
                            struct js_event ev{};
                            while (::read(fd, &ev, sizeof(ev)) == sizeof(ev)) {}
                            wiz_fds.push_back(fd);
                            wiz_paths.push_back(path);
                        }
                    }
                    ::globfree(&gl);
                }
                if (wiz_fds.empty() && ::glob("/dev/input/js*", 0, nullptr, &gl) == 0) {
                    for (size_t i = 0; i < gl.gl_pathc; ++i) {
                        std::string path = gl.gl_pathv[i];
                        int fd = ::open(path.c_str(), O_RDONLY | O_NONBLOCK);
                        if (fd >= 0) {
                            struct js_event ev{};
                            while (::read(fd, &ev, sizeof(ev)) == sizeof(ev)) {}
                            wiz_fds.push_back(fd);
                            wiz_paths.push_back(path);
                        }
                    }
                    ::globfree(&gl);
                }
#endif
                wiz_step = 0;
                wiz_dev_path.clear();
                wiz_open = true;
                ImGui::OpenPopup("Wizard Manettini Volante");
            }

            if (ImGui::BeginPopupModal("Wizard Manettini Volante", &wiz_open, ImGuiWindowFlags_AlwaysAutoResize)) {
#ifndef _WIN32
                if (wiz_fds.empty()) {
                    ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.3f, 1.0f), "Nessun volante / joystick rilevato in /dev/input/!");
                } else if (wiz_step < 7) {
                    ImGui::TextColored(ImVec4(0.2f, 0.9f, 1.0f, 1.0f), "%s", wiz_prompts[wiz_step]);
                    ImGui::Spacing();
                    ImGui::TextDisabled("Dispositivi in ascolto: %zu", wiz_fds.size());
                    for (size_t k = 0; k < wiz_fds.size(); ++k) {
                        struct js_event ev{};
                        while (::read(wiz_fds[k], &ev, sizeof(ev)) == sizeof(ev)) {
                            if ((ev.type & ~JS_EVENT_INIT) == JS_EVENT_BUTTON && ev.value == 1) {
                                wiz_dev_path = wiz_paths[k];
                                wiz_btns[wiz_step] = static_cast<int>(ev.number);
                                wiz_step++;
                                break;
                            }
                        }
                    }
                } else {
                    ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.4f, 1.0f), "Configurazione completata!");
                    ImGui::Text("Volante: %s", wiz_dev_path.c_str());
                    ImGui::Text("TC: %d/%d | BB: %d/%d | ABS: %d/%d | DRS: %d",
                                wiz_btns[0], wiz_btns[1], wiz_btns[2], wiz_btns[3], wiz_btns[4], wiz_btns[5], wiz_btns[6]);
                    if (ImGui::Button("Salva in config.ini", ImVec2(180, 30))) {
                        cfg.set("CONTROLS", "wheel_js_glob", wiz_dev_path);
                        cfg.set("CONTROLS", "btn_tc_dec", std::to_string(wiz_btns[0]));
                        cfg.set("CONTROLS", "btn_tc_inc", std::to_string(wiz_btns[1]));
                        cfg.set("CONTROLS", "btn_bb_dec", std::to_string(wiz_btns[2]));
                        cfg.set("CONTROLS", "btn_bb_inc", std::to_string(wiz_btns[3]));
                        cfg.set("CONTROLS", "btn_abs_dec", std::to_string(wiz_btns[4]));
                        cfg.set("CONTROLS", "btn_abs_inc", std::to_string(wiz_btns[5]));
                        cfg.set("CONTROLS", "btn_drs", std::to_string(wiz_btns[6]));
                        cfg.save(ini_path);
                        for (int fd : wiz_fds) if (fd >= 0) ::close(fd);
                        wiz_fds.clear();
                        wiz_open = false;
                        ImGui::CloseCurrentPopup();
                    }
                    ImGui::SameLine();
                }
#endif
                if (ImGui::Button("Chiudi", ImVec2(120, 30))) {
#ifndef _WIN32
                    for (int fd : wiz_fds) if (fd >= 0) ::close(fd);
                    wiz_fds.clear();
#endif
                    wiz_open = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            float btn_w = (ImGui::GetContentRegionAvail().x - 12.0f) * 0.5f;
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.75f, 0.14f, 0.14f, 1.00f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.88f, 0.20f, 0.20f, 1.00f));
            if (ImGui::Button(out_testi["btn_cancel"].c_str(), ImVec2(btn_w, 40.0f))) {
                started = false;
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            ImGui::PopStyleColor(2);

            ImGui::SameLine();
            if (ImGui::Button(out_testi["btn_ok"].c_str(), ImVec2(btn_w, 40.0f))) {
                if (std::strlen(buf_nic) > 0) out_cfg.ip_nic = buf_nic;
                out_cfg.ip_display = buf_disp;
                try { if (std::strlen(buf_vport) > 0) out_cfg.porta_disp = static_cast<uint16_t>(std::stoi(buf_vport)); } catch (...) {}
                try { if (std::strlen(buf_gport) > 0) out_cfg.porta_gioco = static_cast<uint16_t>(std::stoi(buf_gport)); } catch (...) {}
                out_cfg.output_mode = output_modes[idx_out];
                if (!elenco_sim.empty()) out_cfg.sim_selezionato = elenco_sim[idx_sim];
                if (!lang_keys.empty()) out_cfg.lingua = lang_keys[idx_lang];

                cfg.set("SETTINGS", "language", out_cfg.lingua);
                cfg.set("HARDWARE", "nic_ip", out_cfg.ip_nic);
                cfg.set("HARDWARE", "volante_ip", out_cfg.ip_display);
                cfg.set("HARDWARE", "volante_porta_udp", std::to_string(out_cfg.porta_disp));
                cfg.set("SIMULATORE", "ascolto_porta_udp", std::to_string(out_cfg.porta_gioco));
                cfg.save(ini_path);

                started = true;
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }

            ImGui::End();
            ImGui::Render();
            glViewport(0, 0, dw, dh);
            glClearColor(0.055f, 0.067f, 0.090f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return started;
    }

    void run_racing_status_window(
        const LauncherConfig& active_cfg,
        const std::map<std::string, std::string>& testi,
        uint16_t web_port,
        LiveDashServer& web_server,
        const DashState& dash_state,
        std::mutex& dash_mtx,
        std::atomic<bool>& g_running
    ) {
        if (!glfwInit()) return;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        const int live_w = 720, live_h = 640;
        GLFWwindow* window = glfwCreateWindow(live_w, live_h, "OpenSimWheel - Pit-Wall Live", nullptr, nullptr);
        if (!window) { glfwTerminate(); return; }
        center_glfw_window(window, live_w, live_h);
        glfwMakeContextCurrent(window); glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_TRUE);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        setup_crisp_font();
        apply_motorsport_theme();

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 130");

        std::string ip_wifi = osw::rileva_ip_wifi();
        std::string ip_lan  = osw::rileva_ip_cablato();
        std::string ip_pc   = osw::rileva_ip_pc();
        std::string best_net_ip = !ip_wifi.empty() ? ip_wifi : (!ip_lan.empty() ? ip_lan : ip_pc);
        std::string detected_disp = active_cfg.ip_display.empty()
            ? osw::cerca_display_in_rete(best_net_ip)
            : active_cfg.ip_display;

        int selected_dash = 0;
        if (active_cfg.sim_selezionato.find("PMR") != std::string::npos ||
            active_cfg.sim_selezionato.find("ACC") != std::string::npos ||
            active_cfg.sim_selezionato.find("(AC)") != std::string::npos ||
            active_cfg.sim_selezionato.find("ACE") != std::string::npos ||
            active_cfg.sim_selezionato.find("RRRE") != std::string::npos) {
            selected_dash = 1;
        } else if (active_cfg.sim_selezionato.find("LMU") != std::string::npos ||
                   active_cfg.sim_selezionato.find("rF2") != std::string::npos) {
            selected_dash = 2;
        }

        const char* dash_ids[]    = { "auto", "gt3", "hybrid", "classic", "alfa", "timing", "laps" };
        const char* dash_labels[] = { "AUTO", "GT3", "HYBRID", "CLASSIC 60/70", "ALFA COCKPIT", "LIVE TIMING", "LAPS" };
        const char* dash_files[]  = { "", "livedash_gt3.html", "livedash_hybrid.html", "livedash_classic.html", "livedash.html", "timing.html", "laps.html" };
        web_server.set_default_dash(dash_ids[selected_dash]);

        constexpr double kPanelTimeoutSec = 20.0;
        bool show_dash_panel = true; glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_TRUE);
        double panel_open_time = glfwGetTime();
        std::string status_feedback;

        while (!glfwWindowShouldClose(window) && g_running.load()) {
            glfwWaitEventsTimeout(0.10);

            std::string gear = "N", live_sim_label = active_cfg.sim_selezionato;
            int rpm = 0, max_rpm = 8500, speed = 0, ers_act = 0, ers_chg = 0;
            double ers_pct = -1.0;
            {
                std::lock_guard<std::mutex> lk(dash_mtx);
                if (!dash_state.sim.empty()) live_sim_label = dash_state.sim;
                gear = dash_state.gear.empty() ? "N" : dash_state.gear;
                rpm = dash_state.rpm;
                max_rpm = std::max(1, dash_state.max_rpm);
                speed = dash_state.speed;
                ers_pct = dash_state.ers;
                ers_act = dash_state.ers_active;
                ers_chg = dash_state.ers_charging;
            }
            float rpm_ratio = static_cast<float>(rpm) / static_cast<float>(max_rpm);

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            int dw = 0, dh = 0, ww = 0, wh = 0;
            glfwGetFramebufferSize(window, &dw, &dh);
            glfwGetWindowSize(window, &ww, &wh);
            if (ww <= 0) ww = dw;
            if (wh <= 0) wh = dh;
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImVec2((float)ww, (float)wh));
            ImGui::Begin("##StatusDash", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove);

            auto it_title = testi.find("info_title");
            draw_racing_banner((it_title != testi.end()) ? it_title->second : "OSW Pit-Wall Active", active_cfg.sim_selezionato, rpm_ratio);

            ImGui::BeginChild("##LiveBox", ImVec2(-1, 56), true);
            if (ImGui::BeginTable("##LiveMetrics", 3, ImGuiTableFlags_SizingStretchSame)) {
                auto centered_cell = [&](const char* lbl, const char* val, ImVec4 col) {
                    ImGui::TableNextColumn();
                    float cw = ImGui::GetColumnWidth();
                    float lw = ImGui::CalcTextSize(lbl).x;
                    float vw = ImGui::CalcTextSize(val).x;
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (cw - lw) * 0.5f));
                    ImGui::TextDisabled("%s", lbl);
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, (cw - vw) * 0.5f));
                    ImGui::TextColored(col, "%s", val);
                };
                char rpm_buf[24], spd_buf[24];
                std::snprintf(rpm_buf, sizeof(rpm_buf), "%d", rpm);
                std::snprintf(spd_buf, sizeof(spd_buf), "%d km/h", speed);
                centered_cell("GEAR", gear.c_str(), ImVec4(0.22f, 0.74f, 0.97f, 1.0f));
                centered_cell("RPM", rpm_buf, ImVec4(0.95f, 0.96f, 0.98f, 1.0f));
                centered_cell("SPEED", spd_buf, ImVec4(0.30f, 0.85f, 0.45f, 1.0f));
                ImGui::EndTable();
            }
            ImGui::EndChild();

            ImGui::Spacing();
            if (ers_pct >= 0.0) {
                float frac = static_cast<float>(std::clamp(ers_pct / 100.0, 0.0, 1.0));
                ImVec4 bar_col = ers_act ? ImVec4(0.95f, 0.45f, 0.08f, 1.0f) : (ers_chg ? ImVec4(0.06f, 0.78f, 0.45f, 1.0f) : ImVec4(0.22f, 0.74f, 0.97f, 1.0f));
                char overlay[48];
                std::snprintf(overlay, sizeof(overlay), "ERS / BAT: %.1f%%  [%s]", ers_pct, ers_act ? "DEPLOY" : (ers_chg ? "REGEN" : "READY"));
                ImGui::PushStyleColor(ImGuiCol_PlotHistogram, bar_col);
                ImGui::ProgressBar(frac, ImVec2(-1, 22.0f), overlay);
                ImGui::PopStyleColor();
            } else {
                ImGui::ProgressBar(0.0f, ImVec2(-1, 22.0f), "ERS / KERS: NO HYBRID");
            }

            ImGui::Spacing();

            bool dash_on = web_server.is_running();
            std::string full_net_url = "http://" + best_net_ip + ":" + std::to_string(web_port) + "/" + dash_files[selected_dash];
            std::string full_loc_url = "http://127.0.0.1:" + std::to_string(web_port) + "/" + dash_files[selected_dash];

            if (show_dash_panel) {
                double elapsed = glfwGetTime() - panel_open_time;
                double remaining = kPanelTimeoutSec - elapsed;
                if (remaining <= 0.0) {
                    show_dash_panel = false; glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_FALSE);
                } else {
                    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.075f, 0.125f, 0.185f, 1.00f));
                    ImGui::BeginChild("##DashSelectorBox", ImVec2(-1, 215.0f), true);

                    ImGui::TextColored(ImVec4(0.22f, 0.74f, 0.97f, 1.0f), "LIVE DASH (iPad / Telefono / 2° Monitor)");
                    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 135.0f);
                    ImGui::TextDisabled("Auto-hide: %02ds", (int)std::ceil(remaining));
                    ImGui::SameLine();
                    if (ImGui::SmallButton("X")) {
                        show_dash_panel = false; glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_FALSE);
                    }

                    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.22f, 0.74f, 0.97f, 0.75f));
                    ImGui::ProgressBar(static_cast<float>(remaining / kPanelTimeoutSec), ImVec2(-1, 4.0f), "");
                    ImGui::PopStyleColor();

                    if (dash_on) {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.06f, 0.65f, 0.43f, 1.0f));
                        if (ImGui::Button("DASH: ATTIVA (ON)", ImVec2(150.0f, 26.0f))) {
                            web_server.stop();
                            panel_open_time = glfwGetTime();
                        }
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.55f, 0.18f, 0.18f, 1.0f));
                        if (ImGui::Button("DASH: SPENTA (OFF)", ImVec2(150.0f, 26.0f))) {
                            web_server.start(web_port);
                            web_server.set_default_dash(dash_ids[selected_dash]);
                            panel_open_time = glfwGetTime();
                        }
                        ImGui::PopStyleColor();
                    }
                    ImGui::SameLine();
                    ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.45f, 1.0f), "%s", full_net_url.c_str());

                    float avail_w = ImGui::GetContentRegionAvail().x;
                    float row3_w = (avail_w - 2.0f * 6.0f) / 3.0f;
                    float row2_w = (avail_w - 1.0f * 6.0f) / 2.0f;
                    for (int i = 0; i < 7; ++i) {
                        if (i != 0 && i != 3 && i != 5) ImGui::SameLine(0.0f, 6.0f);
                        float chip_w = (i < 3) ? row3_w : row2_w;
                        bool is_sel = (selected_dash == i);
                        if (is_sel) {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.52f, 0.85f, 1.0f));
                        } else {
                            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.18f, 0.25f, 1.0f));
                        }
                        if (ImGui::Button(dash_labels[i], ImVec2(chip_w, 28.0f))) {
                            selected_dash = i;
                            panel_open_time = glfwGetTime();
                            if (!web_server.is_running()) web_server.start(web_port);
                            web_server.set_default_dash(dash_ids[selected_dash]);
                            status_feedback = std::string("Dash selezionata: ") + dash_labels[i];
                        }
                        ImGui::PopStyleColor();
                    }

                    float act_w = (ImGui::GetContentRegionAvail().x - 8.0f) * 0.5f;
                    if (ImGui::Button("APRI SU MONITOR / BROWSER", ImVec2(act_w, 26.0f))) {
                        panel_open_time = glfwGetTime();
                        if (!web_server.is_running()) web_server.start(web_port);
                        web_server.set_default_dash(dash_ids[selected_dash]);
                        std::string cmd = "gio open \"" + full_loc_url + "\" >/dev/null 2>&1 || firefox --new-window \"" + full_loc_url + "\" >/dev/null 2>&1 || setsid -f xdg-open \"" + full_loc_url + "\" >/dev/null 2>&1";
                        (void)std::system(cmd.c_str());
                        status_feedback = "Aperta nel browser!";
                    }
                    ImGui::SameLine(0.0f, 8.0f);
                    if (ImGui::Button("COPIA URL (iPad / Telefono)", ImVec2(act_w, 26.0f))) {
                        panel_open_time = glfwGetTime();
                        ImGui::SetClipboardText(full_net_url.c_str());
                        status_feedback = "URL copiato negli appunti!";
                    }

                    if (!status_feedback.empty()) {
                        ImGui::TextColored(ImVec4(0.95f, 0.80f, 0.25f, 1.0f), "%s", status_feedback.c_str());
                    }

                    ImGui::EndChild();
                    ImGui::PopStyleColor();
                }
            } else {
                std::string target_str = detected_disp.empty() ? "Auto / Local" : (detected_disp + ":" + std::to_string(active_cfg.porta_disp));
                std::string porta_str = (active_cfg.porta_gioco == 0) ? "Auto-Sniffer UDP" : std::to_string(active_cfg.porta_gioco);
                ImGui::Text("Target UDP: %s  |  Game UDP: %s", target_str.c_str(), porta_str.c_str());
                ImGui::Text("Rete LiveDash: %s  [%s]", full_net_url.c_str(), dash_on ? "ATTIVA" : "SPENTA");
                if (ImGui::Button("CONFIGURA / SCEGLI LIVE DASH (iPad / Monitor)", ImVec2(-1, 30.0f))) {
                    ip_wifi = osw::rileva_ip_wifi();
                    ip_lan  = osw::rileva_ip_cablato();
                    ip_pc   = osw::rileva_ip_pc();
                    best_net_ip = !ip_wifi.empty() ? ip_wifi : (!ip_lan.empty() ? ip_lan : ip_pc);
                    show_dash_panel = true; glfwSetWindowAttrib(window, GLFW_FLOATING, GLFW_TRUE);
                    panel_open_time = glfwGetTime();
                    status_feedback.clear();
                }
            }

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.82f, 0.15f, 0.15f, 1.00f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.94f, 0.22f, 0.22f, 1.00f));
            if (ImGui::Button("STOP / EXIT PIT-WALL", ImVec2(-1, 38.0f))) {
                g_running = false;
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }
            ImGui::PopStyleColor(2);

            ImGui::End();
            ImGui::Render();
            glViewport(0, 0, dw, dh);
            glClearColor(0.055f, 0.067f, 0.090f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }

        g_running = false;
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
    }

    bool run_installer_wizard(const std::string& lang_code, const std::string& root_pkg) {
        if (!glfwInit()) return false;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

        bool hide_wiz_popup = false;
        {
            std::ifstream fcfg("config.ini");
            std::string line;
            while (std::getline(fcfg, line)) {
                if (line.find("hide_shm_notice=1") != std::string::npos || line.find("hide_shm_notice = 1") != std::string::npos) {
                    hide_wiz_popup = true;
                    break;
                }
            }
        }
        bool show_wiz_popup = !hide_wiz_popup;
        bool dont_show_wiz = hide_wiz_popup;
        constexpr double kWizPopupSec = 40.0;
        double wiz_popup_start = 0.0;

        const int win_w = 740, win_h = show_wiz_popup ? 765 : 540;
        GLFWwindow* window = glfwCreateWindow(win_w, win_h, "OpenSimWheel Hub v1.7.1 - Setup Wizard", nullptr, nullptr);
        if (!window) { glfwTerminate(); return false; }
        center_glfw_window(window, win_w, win_h);
        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        setup_crisp_font();
        apply_motorsport_theme();

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 130");

        const char* langs[] = { "it", "en", "de", "fr", "es" };
        const char* lang_names[] = { "IT - Italiano", "EN - English", "DE - Deutsch", "FR - Francais", "ES - Espanol" };
        int idx_l = 1;
        for (int i = 0; i < 5; ++i) if (lang_code == langs[i]) idx_l = i;

        bool sel_acc = true, sel_ac = true, sel_ace = true, sel_rrre = true;
        bool opt_kernel = false;
        bool done_setup = false;
        std::string result_log;
        wiz_popup_start = glfwGetTime();

        while (!glfwWindowShouldClose(window)) {
            glfwWaitEventsTimeout(0.15);
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            int dw = 0, dh = 0, ww = 0, wh = 0;
            glfwGetFramebufferSize(window, &dw, &dh);
            glfwGetWindowSize(window, &ww, &wh);
            if (ww <= 0) ww = dw;
            if (wh <= 0) wh = dh;
            float top_offset = show_wiz_popup ? 218.0f : 0.0f;
            ImGui::SetNextWindowPos(ImVec2(0.0f, top_offset));
            ImGui::SetNextWindowSize(ImVec2((float)ww, std::max(300.0f, (float)wh - top_offset)));
            ImGui::Begin("##InstallerWizard", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus);

            std::string lc = langs[idx_l];
            const char* title_txt = (lc == "it") ? "CONFIGURAZIONE SIMULATORI - OPENSIMWHEEL v1.7.1" :
                                    (lc == "de") ? "SIMULATOR-EINRICHTUNG - OPENSIMWHEEL v1.7.1" :
                                    (lc == "fr") ? "CONFIGURATION SIMULATEURS - OPENSIMWHEEL v1.7.1" :
                                    (lc == "es") ? "CONFIGURACION SIMULADORES - OPENSIMWHEEL v1.7.1" :
                                                   "SIMULATOR SETUP - OPENSIMWHEEL v1.7.1";
            draw_racing_banner(title_txt, "NATIVE IMGUI SETUP WIZARD  |  ZERO ZENITY");

            ImGui::SetNextItemWidth(220.0f);
            ImGui::Combo("##wizlang", &idx_l, lang_names, 5);
            lc = langs[idx_l];

            ImGui::Spacing();
            const char* info_native = (lc == "it") ? "• LMU, rFactor 2 e PMR: pronti subito (100% nativi, zero plugin)." :
                                      (lc == "de") ? "• LMU, rFactor 2 & PMR: Sofort einsatzbereit (100% nativ)." :
                                      (lc == "fr") ? "• LMU, rFactor 2 & PMR : prets immediatement (100% natifs)." :
                                      (lc == "es") ? "• LMU, rFactor 2 y PMR: listos de inmediato (100% nativos)." :
                                                     "• LMU, rFactor 2 & PMR: ready out-of-the-box (100% native).";
            ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.45f, 1.0f), "%s", info_native);
            ImGui::Spacing();

            ImGui::Checkbox("ACC  - Assetto Corsa Competizione (Steam Proton AppID 805550)", &sel_acc);
            ImGui::Checkbox("AC   - Assetto Corsa (Steam Proton AppID 244210)", &sel_ac);
            ImGui::Checkbox("ACE  - Assetto Corsa EVO (Steam Proton AppID 3058630)", &sel_ace);
            ImGui::Checkbox("RRRE - RaceRoom Racing Experience (Steam Proton AppID 211500)", &sel_rrre);

            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();

            const char* k_lbl = (lc == "it") ? "Ottimizza parametri Kernel Shared Memory (shmmax / ptrace_scope=0)" :
                                (lc == "de") ? "Linux-Kernel Shared-Memory-Parameter optimieren (optional)" :
                                (lc == "fr") ? "Optimiser les parametres noyau Shared Memory (optionnel)" :
                                (lc == "es") ? "Optimizar parametros del kernel Shared Memory (opcional)" :
                                               "Optimize Linux Kernel Shared Memory parameters (optional)";
            ImGui::Checkbox(k_lbl, &opt_kernel);

            if (!result_log.empty()) {
                ImGui::Spacing();
                ImGui::BeginChild("##SetupLog", ImVec2(-1, 130), true);
                ImGui::TextWrapped("%s", result_log.c_str());
                ImGui::EndChild();
            }

            ImGui::Spacing();
            float bw = (ImGui::GetContentRegionAvail().x - 12.0f) * 0.5f;
            if (!done_setup) {
                const char* btn_run = (lc == "it") ? "APPLICA CONFIGURAZIONE" :
                                      (lc == "de") ? "EINRICHTUNG STARTEN" :
                                      (lc == "fr") ? "APPLIQUER LA CONFIGURATION" :
                                      (lc == "es") ? "APLICAR CONFIGURACION" :
                                                     "APPLY CONFIGURATION";
                if (ImGui::Button(btn_run, ImVec2(bw, 38.0f))) {
                    result_log.clear();
                    auto run_sim_script = [&](const char* script_rel, const char* label) {
                        std::string full = root_pkg + "/scripts/" + script_rel;
                        if (std::filesystem::exists(full)) {
                            std::string cmd = "bash \"" + full + "\" </dev/null 2>&1";
                            FILE* fp = ::popen(cmd.c_str(), "r");
                            if (fp) {
                                char line[256];
                                while (std::fgets(line, sizeof(line), fp)) result_log += line;
                                ::pclose(fp);
                            }
                        } else {
                            result_log += std::string("[SKIP] ") + label + "\n";
                        }
                    };
                    if (sel_acc)  run_sim_script("setup_acc_proton.sh", "ACC");
                    if (sel_ac)   run_sim_script("setup_ac_proton.sh", "AC");
                    if (sel_ace)  run_sim_script("setup_ace_proton.sh", "ACE");
                    if (sel_rrre) run_sim_script("setup_rrre_proton.sh", "RRRE");
                    if (opt_kernel) {
                        const char* kcmd = R"(pkexec bash -c 'printf "# OpenSimWheel\nkernel.shmmax = 2147483648\nkernel.shmall = 524288\nkernel.yama.ptrace_scope = 0\n" > /etc/sysctl.d/99-opensimwheel-shm.conf && sysctl --system >/dev/null' 2>&1)";
                        int rc = std::system(kcmd);
                        result_log += (rc == 0) ? "[OK] Kernel Shared Memory configured.\n" : "[INFO] Kernel step skipped.\n";
                    }
                    if (result_log.empty()) result_log = "[OK] Setup completed!";
                    done_setup = true;
                }
                ImGui::SameLine();
            }

            const char* btn_close = (lc == "it") ? "CHIUDI / AVVIA" : "CLOSE / FINISH";
            if (ImGui::Button(btn_close, ImVec2(done_setup ? -1.0f : bw, 38.0f))) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            }

            ImGui::End();

            if (show_wiz_popup) {
                double rem = kWizPopupSec - (glfwGetTime() - wiz_popup_start);
                if (rem <= 0.0) {
                    show_wiz_popup = false;
                    glfwSetWindowSize(window, 720, 540);
                } else {
                    const char* p_title = "INFORMAZIONE OPEN SOURCE - PARAMETRI KERNEL & /dev/shm";
                    const char* p_body =
                        "Perche' spuntare 'Ottimizza parametri Kernel Shared Memory' qui sotto?\n"
                        "Consente al motore nativo OpenSimWheel (zero plugin esterni) di leggere "
                        "direttamente dalla memoria condivisa (/dev/shm) la telemetria in tempo reale "
                        "di tutti e 7 i simulatori (LMU, rF2, ACC, AC, ACE, RRRE, PMR).\n"
                        "Filosofia Open Source: tutto gira al 100% in locale sul tuo PC, nessun dato viene inviato.";
                    const char* p_chk = "Non mostrare piu' questo avviso";
                    const char* p_timer = "Chiusura automatica in %ds";

                    if (lc == "en") {
                        p_title = "OPEN SOURCE NOTICE - KERNEL & /dev/shm PARAMETERS";
                        p_body =
                            "Why check 'Optimize Linux Kernel Shared Memory parameters' below?\n"
                            "It allows the native OpenSimWheel engine (zero external plugins) to read "
                            "real-time telemetry directly from Shared Memory (/dev/shm) across all "
                            "7 simulators (LMU, rF2, ACC, AC, ACE, RRRE, PMR).\n"
                            "Open Source philosophy: 100% local on your PC, zero data sent online.";
                        p_chk = "Do not show this notice again";
                        p_timer = "Auto-closing in %ds";
                    } else if (lc == "de") {
                        p_title = "OPEN-SOURCE-HINWEIS - KERNEL & /dev/shm PARAMETER";
                        p_body =
                            "Warum unten 'Linux-Kernel Shared-Memory-Parameter optimieren' aktivieren?\n"
                            "Damit kann die native OpenSimWheel-Engine (ohne externe Plugins) Echtzeit-Telemetrie "
                            "direkt aus dem Shared Memory (/dev/shm) aller 7 Simulatoren "
                            "(LMU, rF2, ACC, AC, ACE, RRRE, PMR) lesen.\n"
                            "Open-Source-Prinzip: 100% lokal auf Ihrem PC, keine Datenuebertragung.";
                        p_chk = "Diesen Hinweis nicht mehr anzeigen";
                        p_timer = "Automatische Schliessung in %ds";
                    } else if (lc == "fr") {
                        p_title = "AVIS OPEN SOURCE - PARAMETRES NOYAU & /dev/shm";
                        p_body =
                            "Pourquoi cocher 'Optimiser les parametres noyau Shared Memory' ci-dessous ?\n"
                            "Cela permet au moteur natif OpenSimWheel (sans plugin externe) de lire "
                            "la telemetrie en temps reel depuis la memoire partagee (/dev/shm) des "
                            "7 simulateurs (LMU, rF2, ACC, AC, ACE, RRRE, PMR).\n"
                            "Philosophie Open Source : 100% local sur votre PC, aucune donnee envoyee.";
                        p_chk = "Ne plus afficher cet avis";
                        p_timer = "Fermeture automatique dans %ds";
                    } else if (lc == "es") {
                        p_title = "AVISO OPEN SOURCE - PARAMETROS KERNEL & /dev/shm";
                        p_body =
                            "Por que marcar 'Optimizar parametros del kernel Shared Memory' abajo?\n"
                            "Permite al motor nativo OpenSimWheel (sin plugins externos) leer "
                            "la telemetria en tiempo real desde la memoria compartida (/dev/shm) de los "
                            "7 simuladores (LMU, rF2, ACC, AC, ACE, RRRE, PMR).\n"
                            "Filosofia Open Source: 100% local en tu PC, no se envian datos online.";
                        p_chk = "No volver a mostrar este aviso";
                        p_timer = "Cierre automatico en %ds";
                    }

                    ImGui::SetNextWindowPos(ImVec2(8.0f, 6.0f), ImGuiCond_Always);
                    ImGui::SetNextWindowSize(ImVec2((float)ww - 16.0f, 204.0f), ImGuiCond_Always);
                    ImGui::SetNextWindowBgAlpha(1.00f);

                    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 10.0f);
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(16.0f, 12.0f));
                    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.5f);
                    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.06f, 0.09f, 0.14f, 1.00f));
                    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.00f, 0.68f, 0.10f, 1.00f));

                    ImGuiWindowFlags pop_flags = ImGuiWindowFlags_NoDecoration |
                                                 ImGuiWindowFlags_NoSavedSettings |
                                                 ImGuiWindowFlags_NoFocusOnAppearing |
                                                 ImGuiWindowFlags_NoNav |
                                                 ImGuiWindowFlags_NoMove;

                    if (ImGui::Begin("##WizardShmOpenSourcePopup", nullptr, pop_flags)) {
                        if (g_popup_font) ImGui::PushFont(g_popup_font);
                        ImGui::TextColored(ImVec4(1.00f, 0.78f, 0.20f, 1.0f), "%s", p_title);
                        ImGui::SameLine(ImGui::GetWindowWidth() - 38.0f);
                        if (ImGui::SmallButton("X##wizshmclose")) {
                            show_wiz_popup = false;
                            glfwSetWindowSize(window, 720, 540);
                        }

                        ImGui::Separator();
                        ImGui::Spacing();

                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.00f, 1.00f, 1.00f, 1.00f));
                        ImGui::PushTextWrapPos(ImGui::GetWindowWidth() - 16.0f);
                        ImGui::TextUnformatted(p_body);
                        ImGui::PopTextWrapPos();
                        ImGui::PopStyleColor();

                        ImGui::Spacing();
                        if (ImGui::Checkbox(p_chk, &dont_show_wiz)) {
                            std::ofstream fout("config.ini", std::ios::app);
                            if (fout.is_open()) {
                                fout << "\nhide_shm_notice=" << (dont_show_wiz ? "1" : "0") << "\n";
                            }
                        }

                        ImGui::Spacing();
                        char tbuf[48];
                        std::snprintf(tbuf, sizeof(tbuf), p_timer, (int)std::ceil(rem));
                        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(1.00f, 0.68f, 0.10f, 0.90f));
                        ImGui::ProgressBar(static_cast<float>(rem / kWizPopupSec), ImVec2(-1.0f, 16.0f), tbuf);
                        ImGui::PopStyleColor();
                        if (g_popup_font) ImGui::PopFont();
                    }
                    ImGui::End();
                    ImGui::PopStyleColor(2);
                    ImGui::PopStyleVar(3);
                }
            }

            ImGui::Render();
            glViewport(0, 0, dw, dh);
            glClearColor(0.03f, 0.04f, 0.06f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            glfwSwapBuffers(window);
        }

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return true;
    }

} // namespace osw
