# Release Notes — OpenSimWheel Hub v1.6.2

## What's New in v1.6.2 (2026-12-10)

- **General Release Bug & Regression Fix:** Fixed all regressions and cross-simulator stability issues from the previous release, restoring full telemetry, steering wheel LEDs, and Live Dash reliability across all 7 simulators (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`).
- **PXN GT ONE / VD10 Physical Rotary & DRS Support:** Direct Linux joystick integration for **TC (`BTN 28/29`)**, **Brake Bias (`BTN 30/31`)**, **ABS (`BTN 36/37`)**, and **DRS (`BTN 4`)** with zero-flicker atomic state serialization across `PMR`, `rF2`, `AC`, `ACC`, `ACE`, and `RRRE` (while keeping native game sync on `LMU`).
- **Pit-Wall Live Dash Quick-Selector & Auto IP Detection:** Floating 20-second Live Dash launcher (`GT3 DDU`, `Hybrid Prototype`, `Formula`) with automatic Wi-Fi / LAN / Localhost URL detection and one-click copy/open for external tablets, phones, or secondary screens.
- **Proton Shared Memory & HTTP Socket Hardening:** Added `SOCK_CLOEXEC` on port `8080` to prevent socket inheritance across simulator switches, sanitized Shared Memory registers for **Assetto Corsa EVO (`ACE`)** and **RaceRoom (`RRRE`)**, added dynamic shift-LED `max_rpm` auto-calibration on **ACE**, and locked GT3 Live Dash grid columns against layout jitter.

## What's New in v1.6.1 (2026-12-10)

- **Le Mans Ultimate (LMU) Real-Time SHM & Auto-Calibration:** Updated Proton Shared Memory offsets for live **Traction Control (`TC`)**, **ABS**, **Engine Map (`MAP`)**, and **Brake Bias (`BB`)**, with automatic REST-assisted offset verification (`127.0.0.1:6397`) and `map` broadcast in `OSW_OPEN_TELEMETRY_V1` UDP frames.
- **PXN GT ONE Dual-Mode RPM & Pedal LEDs:** Drives the 15 top RGB LEDs from real engine RPM + shift flash while in gear, seamlessly switching to real-time Linux joystick throttle position (`evdev`/`js`) in neutral, pit lane, or fallback mode.
- **Self-Healing PIN-Encrypted Golden Vault (`gestisci_vault.sh`):** Allows users to seal (`./gestisci_vault.sh seal`) and restore/recompile (`./gestisci_vault.sh restore`) their verified bridge configuration using a personal AES-256 PIN.
- **Automatic Live Dash Selection (`http://<PC-IP>:8080/`):** Automatically serves `livedash_hybrid.html` for LMU/rF2/ERS vehicles and `livedash_gt3.html` for ACC/AC/ACE/RRRE/PMR, while keeping `/hybrid`, `/gt3`, `/classic`, and `/timing` direct routes.
- **Clean Linux Desktop Launcher (`installer.sh`):** Single `Categories=Game;` entry without duplicate menu icons.

---

# Release Notes - OpenSimWheel Hub

## v1.6.0 (3-Mode Live Delta Tracker & Transparent Lap States)

### Italiano
- **Live Delta a 3 Riferimenti (`VS Session Best`, `VS Last Lap`, `VS External Ref`):** Aggiunto il modulo `DeltaTracker` nel core nativo **C++20** (`cpp/include/osw/DeltaTracker.hpp`). Calcola il delta istantaneo lungo il tracciato a 100Hz e salva automaticamente su disco i migliori giri per pista e auto così da avere il riferimento esterno attivo fin dal Giro 1.
- **Trasparenza Totale per il Pilota & Predicted Lap Continuo:** Nella Web Live Dash (`livedash_hybrid.html`), i giri non calcolati mostrano chiaramente il motivo (`GIRO 1 (REG. REF)`, `GIRO INVALIDATO`, `PIT LANE`) al posto di un fuorviante `0.000`. Il **Predicted Lap** continua a scorrere in giallo durante i giri invalidati.

### English
- **3-Mode Live Delta Tracker (`VS Session Best`, `VS Last Lap`, `VS External Ref`):** Added `DeltaTracker` to the native **C++20** core (`cpp/include/osw/DeltaTracker.hpp`), featuring 100Hz *O(log n)* distance-based interpolation and automatic JSON persistence of best laps per track/car combo.
- **Explicit Uncalculated Lap States & Continuous Predicted Lap:** `livedash_hybrid.html` now displays explicit status badges (`LAP 1 RECORDING`, `INVALID LAP`, `PIT LANE`) instead of ambiguous zeros, while keeping **Predicted Lap** live (highlighted in yellow on invalid laps) and preserving UDP compatibility for SF1000 alongside USB HID wheels like PXN VD10 / GT One.

---

## v1.5.0 (Linux & Windows - Native C++20 Core)

### Italiano
- **Nuovo Core Nativo in C++20 & GUI Dear ImGui Motorsport:** Riscrittura completa del motore telemetrico a 100Hz in **C++20** (`cpp/`) abbinato a una nuova interfaccia grafica ultra-leggera in **Dear ImGui** (~0.1% di utilizzo CPU in idle). Include barra LED RPM dal vivo, monitor in tempo reale di Marcia/RPM/Velocità, indicatore energia **Battery / ERS / KERS** (`DEPLOY` / `REGEN` / `READY`) e supporto multilingua dinamico configurabile da `config.ini`.
- **Supporto Nativo Windows 10/11 (Zero Dipendenze Esterni):** Il motore C++20 e l'interfaccia Motorsport girano ora nativamente anche su **Windows 10 e 11**, leggendo direttamente dalla Shared Memory dei simulatori senza bisogno di Python o Proton, con installazione e compilazione automatica in un solo comando tramite `install_windows.ps1`.
- **Routing Modulare degli Output:** Possibilità di selezionare dinamicamente la destinazione dei dati tra **Auto / All (UDP + USB + Web)**, **Solo Web Live Dash**, **Dispositivo UDP (`20777`)**, **Volante/LED USB HID** (inclusi PXN GT One / VD10) o **Microcontrollore Seriale / Arduino UNO Q**.
- **Telemetria Ibrida & Unificata su 7 Simulatori:** Aggiunto il monitoraggio completo dello stato di carica e modalità **Battery / ERS / KERS**, allineato insieme a TC, ABS, Brake Bias, Bandiere FIA, temperature gomme IMO e calcoli carburante *pit-stop-aware* su **LMU, rF2, ACC, AC, ACE, RRRE e PMR**.
- **Auto-Sniffer di Rete & Avvio Rapido:** Rilevamento automatico dell'IP locale LAN/Wi-Fi, scansione dei display UDP sulla rete, auto-riparazione degli script Proton su Linux e script di build/avvio rapido `./avvia_cpp.sh`.

### English
- **New Native C++20 Core & Dear ImGui Motorsport GUI:** Complete rewrite of the 100Hz telemetry engine in **C++20** (`cpp/`) paired with an ultra-lightweight **Dear ImGui Pit-Wall interface** (~0.1% idle CPU usage). Features a live RPM LED bar, real-time Gear/RPM/Speed monitor, **Battery / ERS / KERS** energy bar (`DEPLOY` / `REGEN` / `READY`), and dynamic multi-language support via `config.ini`.
- **Native Windows 10/11 Support (Zero External Dependencies):** The exact same C++20 engine and Motorsport GUI now run natively on **Windows 10 & 11**, reading directly from simulator Shared Memory with no Python or Proton required, plus one-command automated build & setup via `install_windows.ps1`.
- **Modular Output Routing:** Selectable real-time output routing between **Auto / All (UDP + USB + Web)**, **Web Live Dash only**, **UDP Device (`20777`)**, **Native USB HID Wheel/LEDs** (including PXN GT One / VD10), or **Serial MCU / Arduino UNO Q**.
- **Unified Hybrid & Racing Telemetry Across 7 Sims:** Added full **Battery / ERS / KERS** SoC and Deploy/Regen tracking, aligned with TC, ABS, Brake Bias, FIA Flags, 3-zone IMO tyre temps, and pit-stop-aware fuel calculations across **LMU, rF2, ACC, AC, ACE, RRRE, and PMR**.
- **Smart Network Auto-Sniffer & Quick Launch:** Automatic PC LAN/Wi-Fi IP detection, active UDP display scanning, self-healing Proton Shared Memory scripts on Linux, and instant build/launch via `./avvia_cpp.sh`.

---

## v1.4.0 (OpenSimWheel Linux Bridge)

### Italiano
- **Compatibilità Universale & Auto-Sniffer di Rete:** Funziona con **qualsiasi volante con display Wi-Fi/UDP** (standard F1 2020, incluso Thrustmaster SF1000), app dashboard su smartphone/tablet e **Web Live Dash + PitWall Timing** (`porta 8080`). Rilevamento automatico dell'IP locale del PC, scansione della rete per trovare il display e auto-riparazione dei file di configurazione.
- **Telemetria Unificata (TC, ABS, Brake Bias, Bandiere & Fuel):** Allineamento completo dei parametri di assetto ed elettronica in tempo reale sia sui pacchetti UDP per il volante che sulla Web Live Dash su tutti e 7 i simulatori (**PMR, LMU, rF2, ACC, AC, ACE, RRRE**), incluso il reset automatico del consumo carburante dopo i pit-stop.
- **Web Live Dash & Temperature Gomme IMO:** Supporto alle temperature gomme a 3 settori (**Inner / Middle / Outer**) con orientamento speculare reale, gradiente colore dinamico, filtro anti-sfarfallio EMA e PitWall Timing (`/timing`) ottimizzato per tablet/iPad.
- **Configurazione centrale isolata (`osw_bridge.ini`) & Script Proton dedicati:** Sezioni separate per ogni simulatore, installer/uninstaller multilingua con Zenity e script Proton auto-riparanti (`setup_ac_proton.sh`, `setup_ace_proton.sh`, `setup_rrre_proton.sh`, `setup_acc_proton.sh`).

### English
- **Universal Display Compatibility & Smart Network Sniffer:** Works with **any Wi-Fi/UDP display steering wheel** (F1 2020 UDP standard, including Thrustmaster SF1000), mobile/tablet dashboard apps, and the built-in **Web Live Dash + PitWall Timing** (`port 8080`). Automatically detects your PC's LAN IP, scans for active UDP displays, and self-heals `config.ini`.
- **Unified Telemetry (TC, ABS, Brake Bias, FIA Flags & Fuel):** Real-time Traction Control, ABS, Brake Bias, FIA Flags, and pit-stop-aware Fuel consumption are now mapped consistently to both hardware UDP packets and the Web Live Dash across all 7 supported sims (**PMR, LMU, rF2, ACC, AC, ACE, RRRE**).
- **Web Live Dash & 3-Zone IMO Tyre Temps:** Inner/Middle/Outer tyre temperature visualization with mirrored left/right layout, smooth HSL color gradients, EMA anti-flicker filtering, and mobile/iPad-ready PitWall Timing (`/timing`).
- **Isolated Configuration (`osw_bridge.ini`) & Self-Healing Proton Bridges:** Dedicated per-sim sections, multilingual Zenity installer/uninstaller, and resilient Proton Shared Memory setup scripts (`setup_ac_proton.sh`, `setup_ace_proton.sh`, `setup_rrre_proton.sh`, `setup_acc_proton.sh`).

