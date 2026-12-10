# Technical Architecture (v1.6.2)

## Overview
**OpenSimWheel Hub** is a cross-platform (**Linux** and **Windows 10/11**) deterministic telemetry router powered by a native **C++20 core (`cpp/`)** and a lightweight **Dear ImGui Motorsport Pit-Wall GUI** (~0.1% idle CPU usage). It polls simulator shared memory, native process memory, and local sockets at **100Hz**, while throttling wireless UDP output to **40Hz** to prevent Wi-Fi buffer bloat on wireless display steering wheels (such as the Thrustmaster SF1000, ESP32/VoCore DDUs, and mobile/tablet apps).

## Core Components

### 1. Native C++20 Engine & Motorsport Pit-Wall GUI (`cpp/`)
- **Deterministic 100Hz Telemetry Loop & PMR Memory:** Zero-overhead C++20 pipeline utilizing Polymorphic Memory Resources (`std::pmr`) for deterministic execution and verified by an automated unit test suite (`./cpp/build/test_osw`).
- **Dear ImGui Pit-Wall Interface:** Ultra-lightweight native GUI featuring pre-filled network settings (`config.ini`), dynamic multi-language localization (`IT`, `EN`, `DE`, `FR`, `ES`), live RPM shift LED bar, real-time Gear/RPM/Speed monitor, and **Battery / ERS / KERS** energy bar (`DEPLOY` / `REGEN` / `READY`).
- **Modular Output Router:** Dynamically routes normalized telemetry to selectable targets:
  - **Wi-Fi / UDP Steering Wheels & DDUs (`port 20777`):** Encodes standard **F1 2020/2023 UDP packets** (`Packet 1` Session, `Packet 2` Lap Data, `Packet 6` Car Telemetry, `Packet 7` Car Status).
  - **Native USB HID Peripherals:** Direct Linux & Windows HID output for steering wheels and shift LEDs (including PXN VD10 / GT One).
  - **Serial MCUs & Arduino UNO Q:** Dedicated serial/UDP firmware integration (`arduino/OpenSimWheel_UNO_Q`) for external TFT Pit-Wall displays and LED strips.
  - **Built-in HTTP Telemetry Server (`port 8080`):** Serves the real-time JSON endpoint (`/api/telemetry`), the primary **Web Live Dash** (`livedash.html`), and the **PitWall Timing** view (`timing.html`) with zero external web server dependencies.

### 2. Cross-Platform Simulator Readers (Linux & Windows)
- **Native Windows 10/11 Shared Memory Readers:** Directly reads Windows Shared Memory blocks for **LMU, rF2, ACC, AC, ACE, RRRE**, and **PMR** with zero Python or external plugin dependencies.
- **Linux Shared Memory Proton Senders (`scripts/proton_shm/*_shm_sender.py` & `scripts/setup_*_proton.sh`):** Lightweight internal Wine/Proton Shared Memory readers run inside the active `wineserver` context for **LMU, AC, ACC, ACE, and RRRE**, reading Windows memory mappings (`LMU_Data`, `Local\acpmf_*`, `Local\acevo_pmf_*`, `Local\$R3E`) and forwarding compact binary frames over localhost UDP (`9001`, `9003`, `9005`, `9007`, `9009`) to the C++20 hub.
- **Linux DLL-Free Native Memory & REST Scanners (`rF2` & `LMU`):** Reads engine RPM, gears, hybrid energy, and 4-wheel IMO/wear/pressure blocks directly from the Wine process address space via Linux `process_vm_readv` combined with the game's local REST API (`5397` / `6397`).
- **Universal UDP Auto-Sniffer (`0.0.0.0`):** Listens simultaneously on `127.0.0.1` and physical LAN interfaces to auto-detect active simulator ports, including native UDP telemetry from **Project Motor Racing (PMR)** (`port 7576`).

### 3. Deployment, Self-Healing Vault & Build Scripts
- **Build, Installer & Self-Healing Vault (`avvia_cpp.sh`, `installer.sh`, `gestisci_vault.sh`):** Automated CMake C++20 release compilation, desktop integration, and AES-256 PIN-protected Golden Vault backup & restore.
- **Cross-Platform Build & Installation:**
  - **Linux:** `./avvia_cpp.sh` for instant CMake Release compilation and launch, plus multilingual Zenity `installer.sh` / `uninstaller.sh` and Proton bridge setup scripts (`setup_ac_proton.sh`, `setup_acc_proton.sh`, `setup_ace_proton.sh`, `setup_rrre_proton.sh`).
  - **Windows 10/11:** One-command automated toolchain setup (`Git`, `CMake`, `MSVC BuildTools`) and Release build via `install_windows.ps1`.




