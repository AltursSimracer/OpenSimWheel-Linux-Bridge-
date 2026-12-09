#include "osw/racing_gui.hpp"
#include "osw/net_scanner.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <cstring>
#include <cstdio>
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

    static void draw_racing_banner(const std::string& title, const std::string& subtitle, float rpm_ratio = -1.0f) {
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
        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().FontGlobalScale = 1.15f;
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

        while (!glfwWindowShouldClose(window)) {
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
                    if (!ip_lan.empty())
                        ImGui::TextColored(ImVec4(0.30f, 0.85f, 0.45f, 1.0f), "http://%s:8080/livedash_hybrid.html", ip_lan.c_str());
                    else
                        ImGui::TextDisabled("Non collegato");

                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextColored(ImVec4(0.35f, 0.78f, 1.0f, 1.0f), "LiveDash Wi-Fi (WLAN)");
                    ImGui::TableSetColumnIndex(1);
                    if (!ip_wlan.empty())
                        ImGui::TextColored(ImVec4(0.35f, 0.78f, 1.0f, 1.0f), "http://%s:8080/livedash_hybrid.html", ip_wlan.c_str());
                    else
                        ImGui::TextDisabled("Non collegato");
                }
                row_input(out_testi["label_ip"], "##disp", buf_disp, sizeof(buf_disp), "Auto / IP Display (es. 192.168.1.25)");
                row_input(out_testi["label_vport"], "##vport", buf_vport, sizeof(buf_vport), "20777");
                row_input(out_testi["label_gport"], "##gport", buf_gport, sizeof(buf_gport), "0 = Auto-Sniffer");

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
                row_combo(out_testi["label_lang"], "##lang", lang_labels, idx_lang, true);
                row_combo("Simulator", "##sim", elenco_sim, idx_sim, false);
                ImGui::EndTable();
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
        const DashState& dash_state,
        std::mutex& dash_mtx,
        std::atomic<bool>& g_running
    ) {
        if (!glfwInit()) return;
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        const int live_w = 560, live_h = 360;
        GLFWwindow* window = glfwCreateWindow(live_w, live_h, "OpenSimWheel - Pit-Wall Live", nullptr, nullptr);
        if (!window) { glfwTerminate(); return; }
        center_glfw_window(window, live_w, live_h);
        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::GetIO().FontGlobalScale = 1.15f;
        apply_motorsport_theme();

        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 130");

        while (!glfwWindowShouldClose(window) && g_running.load()) {
            glfwWaitEventsTimeout(0.25);

            std::string gear = "N";
            int rpm = 0, max_rpm = 8500, speed = 0, ers_act = 0, ers_chg = 0;
            double ers_pct = -1.0;
            {
                std::lock_guard<std::mutex> lk(dash_mtx);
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

            ImGui::BeginChild("##LiveBox", ImVec2(-1, 58), true);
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
                ImGui::ProgressBar(frac, ImVec2(-1, 24.0f), overlay);
                ImGui::PopStyleColor();
            } else {
                ImGui::ProgressBar(0.0f, ImVec2(-1, 24.0f), "ERS / KERS: NO HYBRID");
            }

            ImGui::Spacing();
            std::string target_str = active_cfg.ip_display.empty() ? "Auto / Local" : (active_cfg.ip_display + ":" + std::to_string(active_cfg.porta_disp));
            std::string porta_str = (active_cfg.porta_gioco == 0) ? "Auto-Sniffer UDP" : std::to_string(active_cfg.porta_gioco);
            ImGui::Text("PC NIC:  %s", active_cfg.ip_nic.c_str());
            ImGui::Text("Target:  %s", target_str.c_str());
            ImGui::Text("Game UDP: %s   |   Web Dash: http://127.0.0.1:%u", porta_str.c_str(), web_port);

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

} // namespace osw
