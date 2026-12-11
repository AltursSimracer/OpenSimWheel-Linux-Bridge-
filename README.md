# OpenSimWheel Hub v1.7.1 (Linux & Windows)

[![GitHub Release](https://shields.io)](https://github.com)
[![GitHub Last Commit](https://shields.io)](https://github.com)
[![GitHub Downloads](https://shields.io)](https://github.com)
[![License](https://shields.io)](LICENSE.txt)

Cross-platform **100% Native C++20 100Hz Sim-Racing Telemetry Bridge** for **Linux** and **Windows 10/11**, supporting **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, **Assetto Corsa Competizione (ACC)**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom Racing Experience (RRRE)**, and **Project Motor Racing (PMR)**.

Routes real-time telemetry (**RPM, shift LEDs, gears, speed, fuel & remaining laps, Battery / ERS / KERS SoC with Deploy/Regen status, TC, ABS, Brake Bias, FIA flags, tyre temps/IMO, pressures, wear, and lap/sector times**) to:

- **Wi-Fi / UDP Steering Wheels & DDU Displays** supporting the F1 2020/2023 UDP standard (port `20777` — including Thrustmaster SF1000, ESP32/VoCore custom wheels, and mobile/tablet apps like SimHub, SimDashboard, DashPanel, RS Dash).
- **USB HID Steering Wheels & LEDs** (native Linux & Windows HID output, including PXN GT One / VD10).
- **Built-in Web Live Dash + PitWall Timing** (`http://<PC-IP>:8080` and `/timing`), accessible from any PC, tablet, or smartphone browser with zero extra hardware.

---

## What's New in v1.7.1
- **Lovely-Style GT3 Live Dash (`/gt3`) & Enhanced Hybrid Dash (`/hybrid`):** Peripheral visual side spotter bars, live ahead/behind gap tracking, automatic `LMGT3` vs `Hypercar` class detection (`DRS` -> `MAP`), dynamic status icons (lights, rain, wipers, engine temperature), FIA flags banner, and interactive pit fuel/tyre strategy.
- **Native Multi-Wheel USB HID Support:** Automatic LED RPM & flag support for **PXN VD10 / GT ONE**, **Logitech (G29 / G920 / G923 / G Pro)**, **Fanatec (CSL / ClubSport / Podium)**, **Moza Racing**, and **Simagic** with zero external drivers.
- **Arduino Display & Arduino UNO Q 2.0 Ready:** 19-byte XOR-verified binary serial protocol + `BridgeUDP` port `20779` support, GUI serial port auto-scanner, and ready-to-flash firmware in `arduino/OpenSimWheel_Display/OpenSimWheel_Display.ino`.
- **Clean Single-Icon Installer:** Automatic cleanup of legacy/duplicate `.desktop` entries across desktop environments.

## Native C++20 Core & Low-CPU Motorsport GUI (Dear ImGui)

**OpenSimWheel Hub** features a deterministic, zero-overhead **C++20 core (`cpp/`)** paired with a lightweight **Dear ImGui Motorsport Pit-Wall interface** (~0.1% idle CPU, ideal for gaming laptops):

- **Pit-Wall Launcher & Live Status:** Pre-filled network settings saved automatically in `config.ini`, dynamic multi-language support (extensible directly via `config.ini`), live RPM LED bar, real-time Gear/RPM/Speed monitor, and Battery/ERS/KERS bar (`DEPLOY` / `REGEN` / `READY`).
- **Modular Output Routing:** Selectable routing between **Auto / All (UDP + USB + Web)**, **Web Live Dash only**, **UDP Device**, **USB HID Wheel/LEDs**, or **Serial MCU**.
- **Quick Build & Run on Linux (C++20):**
  ```bash
  ./avvia_cpp.sh
  ```

---

## Screenshots / Interface Preview

| Pit-Wall Launcher (Dear ImGui) | Pit-Wall Live Status (Battery / ERS / KERS) | Web Live Dash & Telemetry |
| :---: | :---: | :---: |
| ![Pit-Wall Launcher (Dear ImGui)](docs/images/pitwall_launcher.png) | ![Pit-Wall Live Status (Battery / ERS / KERS)](docs/images/pitwall_live.png) | ![Web Live Dash & Telemetry](docs/images/web_livedash.png) |

---

## Key Features

- **7-Sim Auto-Detect & Zero-Click Proton Setup:** Automatic simulator detection and hot-swap across **LMU, rF2, ACC, AC, ACE, RRRE, and PMR** with silent Proton prefix auto-configuration on startup.
- **Dynamic `DRS → MAP` & Pit-Stop Fuel/Tyre Planner:** Automatic `DRS → MAP` tile switching on GT3 dashboards plus interactive `PIT FUEL` stint calculator and `PIT TYRES` wear planner across all 4 Web Live Dash layouts.

- **3-Mode Live Delta & Continuous Predicted Lap:** Real-time 100Hz *O(log n)* distance-interpolated delta (**VS Session Best**, **VS Last Lap**, **VS External Ref** with automatic per-track/car record saving), explicit uncalculated lap states (`Lap 1`, `Invalid Lap`, `Pit Lane`), and live Predicted Lap inside the native C++20 engine.
- **Smart Auto-Sniffer & Self-Healing:** Automatically detects your PC's local LAN/Wi-Fi IP, scans the network for UDP display wheels/tablets, validates `config.ini`, and repairs Proton SHM scripts on startup.
- **Zero-Plugin Native rF2 & LMU:** Reads engine, gears, hybrid energy, and 4-wheel IMO data directly via Linux kernel memory (`process_vm_readv`) + local REST API (`5397` / `6397`).

---

## Quick Installation & Setup (Linux)

1. Double-click **Installa_OpenSimWheel.desktop** (or run `./installer.sh` in terminal) and select the simulators you want to configure automatically.
2. **Proton Shared Memory Bridges (AC, ACC, ACE, RRRE):** Automatically configured during installation (or run `./scripts/setup_ac_proton.sh`, `./scripts/setup_acc_proton.sh`, `./scripts/setup_ace_proton.sh`, `./scripts/setup_rrre_proton.sh` once).
3. **rFactor 2 (rF2), Le Mans Ultimate (LMU), & Project Motor Racing (PMR):** Ready out-of-the-box with no external plugins required.
4. Launch **OpenSimWheel Hub**, verify the auto-detected IPs, select your simulator (**LMU**, **rF2**, **ACC**, **AC**, **ACE**, **RRRE**, or **PMR**), and click **Start Telemetry**.

---

## Native Windows 10/11 Support (C++20 Core + Motorsport GUI)

**OpenSimWheel Hub** also runs natively on **Windows 10/11** using the exact same C++20 engine and lightweight **Dear ImGui Motorsport** interface (no Python or Proton required):

- **Direct Native Shared Memory:** Reads telemetry directly from **LMU, rF2, ACC, AC, ACE, RRRE**, and **PMR** on Windows.
- **Full Hardware Output:** Supports UDP Wheels/Displays (port `20777`), native Windows USB HID LEDs, Serial MCUs (`COMx`), and the built-in **Web Live Dash** (`http://<PC-IP>:8080`).
- **One-Command Windows Install (PowerShell):**
  ```powershell
  irm https://raw.githubusercontent.com/AltursSimracer/OpenSimWheel-Linux-Bridge-/main/install_windows.ps1 | iex

  ```

---

## Documentation

- English: [docs/GUIDE_EN.md](docs/GUIDE_EN.md)
- Italiano: [docs/GUIDE_IT.md](docs/GUIDE_IT.md)
- Deutsch: [docs/GUIDE_DE.md](docs/GUIDE_DE.md)
- Français: [docs/GUIDE_FR.md](docs/GUIDE_FR.md)
- Español: [docs/GUIDE_ES.md](docs/GUIDE_ES.md)
- Hardware / Kernel Notes (PXN VD10 & GT ONE): [docs/KERNEL_UPSTREAM_PXN_VD10.md](docs/KERNEL_UPSTREAM_PXN_VD10.md)

---

## Support the Project / Supporta il Progetto

**OpenSimWheel Hub** is completely free and open source (GPL-3.0). If this project is useful during your stints on track and you'd like to buy me a coffee to support development and testing on new simulators, any contribution is welcome!

**OpenSimWheel Hub** è completamente gratuito e open source (GPL-3.0). Se questo progetto ti è utile nei tuoi stint in pista e vuoi offrirmi un caffè per supportare lo sviluppo e i test su nuovi simulatori, qualsiasi contributo è benvenuto!

[![Ko-fi](https://img.shields.io/badge/Support%20on-Ko--fi-FF5E5B?style=for-the-badge&logo=ko-fi&logoColor=white)](https://ko-fi.com/alturs)
[![PayPal](https://img.shields.io/badge/Donate-PayPal-00457C?style=for-the-badge&logo=paypal&logoColor=white)](https://www.paypal.me/Alturs329)

---

## Self-Healing Golden Vault (PIN-Protected Backup)

To protect verified calibrations and local builds from accidental overwrites or game updates, **OpenSimWheel Hub v1.7.1** includes an AES-256 encrypted self-healing backup manager (`gestisci_vault.sh`):

- **Seal current verified build with a personal PIN:**
  ```bash
  ./gestisci_vault.sh seal
  ```
- **Restore, rebuild & re-sync Proton SHM senders using your PIN:**
  ```bash
  ./gestisci_vault.sh restore
  ```

### Automatic Live Dash Selection (`http://<PC-IP>:8080/`)

Opening the root URL `http://<PC-IP>:8080/` automatically selects the optimal dashboard layout for the active simulator:
- **Hybrid / Prototype Layout (`livedash_hybrid.html`):** Automatically loaded for **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, or any vehicle equipped with ERS / Battery / Virtual Energy.
- **GT3 / Touring Layout (`livedash_gt3.html`):** Automatically loaded for **ACC**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom (RRRE)**, and **Project Motor Racing (PMR)**.
- **Manual Override URLs:** You can always open a specific layout directly via `/hybrid`, `/gt3`, `/classic`, or `/timing`.
