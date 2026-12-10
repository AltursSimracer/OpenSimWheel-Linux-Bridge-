# Release Notes — OpenSimWheel Hub v1.6.2 (IT / EN / DE / FR / ES)

## [v1.6.2] - 2026-12-10
### Italiano (IT)
- **Fix Bug Generale & Regressioni della Release:** Risolti tutti i bug di stabilità e le regressioni della release precedente, ripristinando la piena compatibilità telemetrica, LED volante e Live Dash su tutti e 7 i simulatori (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`).
- **Supporto Universale Manettini Rotativi & DRS (`config.ini [CONTROLS]`):** Listener joystick Linux nativo (`/dev/input/by-id/usb-PXN_*-joystick` di default, personalizzabile in `config.ini`) per **TC (`BTN 28/29`)**, **Brake Bias (`BTN 30/31`)**, **ABS (`BTN 36/37`)** e **DRS (`BTN 4`)** con stato atomico anti-sfarfallio su `PMR`, `rF2`, `AC`, `ACC`, `ACE` e `RRRE` (mantenendo la sincronizzazione nativa su `LMU`).
- **Selettore Rapido Pit-Wall Live Dash & Scansione IP Automatica:** Finestra flottante a 20 secondi per scegliere la Live Dash (`GT3 DDU`, `Hybrid Prototype`, `Formula`), rilevamento automatico degli IP locali (Wi-Fi / LAN / Localhost) e apertura/copia URL in un clic.
- **Hardening Socket HTTP (`SOCK_CLOEXEC`) & Shared Memory 7 Simulatori:** Impedita l'ereditarietà della porta `8080` ai processi figli Proton/Wine, sanitizzati i registri Shared Memory fuori scala su **ACE** e **RRRE**, aggiunta auto-calibrazione dinamica del limitatore `max_rpm` per i LED su **Assetto Corsa EVO**, supporto DRS nativo (`rearFlapActivated`) su **rF2** e griglia CSS bloccata su `livedash_gt3.html`.

### English (EN)
- **General Release Bug & Regression Fix:** Resolved all regressions and cross-simulator stability issues introduced in the previous release, restoring complete end-to-end compatibility across all 7 supported titles (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`).
- **Universal Wheel Rotary & DRS Hardware Sync (`config.ini [CONTROLS]`):** Native Linux joystick listener (`/dev/input/by-id/usb-PXN_*-joystick` default, customizable in `config.ini`) mapping physical encoders **TC (`BTN 28/29`)**, **Brake Bias (`BTN 30/31`)**, **ABS (`BTN 36/37`)**, and **DRS Toggle (`BTN 4`)** into zero-flicker atomic `DashState` fields across `PMR`, `rF2`, `AC`, `ACC`, `ACE`, and `RRRE` while preserving native game sync on `LMU`.
- **Pit-Wall Live Dash Quick-Selector & IP Auto-Scanner:** 20-second floating Live Dash selector inside *Pit-Wall Live* with automatic Wi-Fi / LAN / Localhost IP detection and one-click browser launch / URL copy.
- **Web Server `SOCK_CLOEXEC` & 7-Sim Shared Memory Hardening:** Prevented Proton/Wine child processes from inheriting HTTP port `8080`, sanitized out-of-range Shared Memory registers on **ACE** and **RRRE**, added dynamic shift-LED `max_rpm` auto-calibration on **Assetto Corsa EVO**, native `rearFlapActivated` DRS on **rF2**, and locked CSS Grid columns (`minmax(0, 1fr)`) in `livedash_gt3.html`.

### Deutsch (DE)
- **Allgemeiner Release-Bugfix & Regressionsbehebung:** Alle Stabilitätsprobleme und Regressionen der vorherigen Version wurden behoben; volle Telemetrie-, Lenkrad-LED- und Live-Dash-Kompatibilität auf allen 7 Simulatoren (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`) wiederhergestellt.
- **Universelle Drehregler- & DRS-Hardware-Synchronisation (`config.ini [CONTROLS]`):** Nativer Linux-Joystick-Listener (Standard PXN GT ONE / VD10, über `config.ini` für jedes Lenkrad anpassbar) für **TC**, **Brake Bias**, **ABS** und **DRS** ohne Flackern.
- **Pit-Wall Live-Dash Schnellauswahl & Automatische IP-Erkennung:** 20-Sekunden-Overlay zur Auswahl des Dashboards (`GT3 DDU`, `Hybrid Prototype`, `Formula`) mit automatischer WLAN-/LAN-/Localhost-IP-Erkennung.
- **`SOCK_CLOEXEC` & Shared-Memory-Härtung:** Verhindert das Blockieren von Port `8080` durch Proton/Wine-Kindprozesse, bereinigt ungültige Shared-Memory-Werte in **ACE** und **RRRE** und kalibriert Shift-LEDs in **Assetto Corsa EVO** automatisch.

### Français (FR)
- **Correction Générale des Bugs & Régressions :** Résolution complète des régressions de la version précédente avec compatibilité totale télémétrie, LED volant et Live Dash sur les 7 simulateurs (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`).
- **Synchronisation Matérielle Universelle des Encodeurs & DRS (`config.ini [CONTROLS]`) :** Écoute native du joystick Linux (PXN GT ONE / VD10 par défaut, personnalisable dans `config.ini`) pour **TC**, **Brake Bias**, **ABS** et **DRS** sans scintillement.
- **Sélecteur Rapide Pit-Wall Live Dash & Détection IP Automatique :** Fenêtre flottante de 20 secondes pour choisir le tableau de bord (`GT3 DDU`, `Hybrid Prototype`, `Formula`) avec détection automatique des adresses IP Wi-Fi / LAN / Localhost.
- **Sécurisation `SOCK_CLOEXEC` & Shared Memory :** Empêche les processus Proton/Wine d'hériter du port `8080`, assainit les registres Shared Memory sur **ACE** et **RRRE**, et calibre automatiquement les LED RPM sur **Assetto Corsa EVO**.

### Español (ES)
- **Corrección General de Errores y Regresiones:** Solucionados todos los problemas de estabilidad y regresiones de la versión anterior, restaurando la compatibilidad completa de telemetría, LEDs del volante y Live Dash en los 7 simuladores (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`).
- **Sincronización Hardware Universal de Selectores y DRS (`config.ini [CONTROLS]`):** Lector nativo de joystick Linux (PXN GT ONE / VD10 por defecto, configurable en `config.ini`) para **TC**, **Brake Bias**, **ABS** y **DRS** sin parpadeos.
- **Selector Rápido Pit-Wall Live Dash y Detección Automática de IP:** Ventana flotante de 20 segundos para elegir el dashboard (`GT3 DDU`, `Hybrid Prototype`, `Formula`) con detección automática de IP Wi-Fi / LAN / Localhost.
- **Endurecimiento `SOCK_CLOEXEC` y Shared Memory:** Evita que los procesos hijos de Proton/Wine hereden el puerto `8080`, sanea los registros de memoria compartida en **ACE** y **RRRE** y autocalibra los LEDs RPM en **Assetto Corsa EVO**.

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

