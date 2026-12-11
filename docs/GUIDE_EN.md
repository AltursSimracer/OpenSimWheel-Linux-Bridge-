# User Guide — OpenSimWheel Hub v1.7.0 (Linux & Windows)
> **What’s New in v1.7.0:** **`AUTO (Auto-Detect All Sims)`** mode for **LMU, ACC, AC, ACE, RRRE, rF2, and PMR**, zero-click silent Proton prefix auto-setup in `avvia_cpp.sh`, **100% plugin-free** native RAM reading on **LMU** and **rF2** (RPM, gears, speed, DRS), and dynamic **`DRS → MAP`** Live Dash tile.

Cross-platform **100% native C++20 100Hz** telemetry bridge (with adaptive anti-stutter Wi-Fi pacing) for **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, **Assetto Corsa Competizione (ACC)**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom Racing Experience (RRRE)**, and **Project Motor Racing (PMR)**.

Routes real-time telemetry (**RPM, shift LEDs, gears, speed, fuel & remaining laps, Battery / ERS / KERS SoC with Deploy/Regen status, TC, ABS, Brake Bias, FIA flags, 3-zone IMO tyre temps, pressures, wear, and lap/sector times**) to:
- **Wi-Fi / UDP Steering Wheels & DDU Displays** supporting the F1 2020/2023 UDP standard (`port 20777` — including Thrustmaster SF1000, custom ESP32/VoCore wheels, and mobile/tablet apps like SimHub, SimDashboard, DashPanel, RS Dash).
- **USB HID Steering Wheels & LEDs** (native Linux & Windows HID output, including PXN GT One / VD10).
- **Arduino & Serial MCUs** (including dedicated Arduino UNO Q Wi-Fi/UDP + TFT Pit-Wall display firmware in `arduino/OpenSimWheel_UNO_Q`).
- **Built-in Web Live Dash + PitWall Timing** (`http://<PC-IP>:8080` and `/timing`), accessible from any PC, tablet, or smartphone browser with zero extra hardware.
- **Web Live Dash Hybrid & GT3 (`http://<YOUR_PC_IP>:8080/hybrid` and `/gt3`):** High-visibility dashboard layout featuring **DRS / ERS / KERS** hybrid status, tyre pressures/wear, electronics, and centered lap times, ideal for dedicated 7-inch displays.

---

## 1. Linux Installation & Uninstallation
1. Run **`./installer.sh`** from a terminal (or double-click **`Installa_OpenSimWheel.desktop`**).
2. Select your installed simulators: for **rF2** and **LMU**, the installer automatically enables native Linux RAM reading (`kernel.yama.ptrace_scope = 0`) without requiring any external DLL plugins.
3. The application installs to `~/.local/share/OpenSimWheel`, creates `~/.config/OpenSimWheel/osw_bridge.ini` (and `config.ini` for the C++20 engine), and adds **OpenSimWheel Hub** to your application menu and desktop.
4. To uninstall while keeping settings, run `~/.local/share/OpenSimWheel/uninstaller.sh` (or `./uninstaller.sh --purge` to remove `~/.config/OpenSimWheel` as well).

### Launching the Native C++20 Core (`./avvia_cpp.sh`)
You can launch the deterministic **C++20 core** with the lightweight **Dear ImGui Motorsport Pit-Wall** GUI (~0.1% idle CPU) via `./avvia_cpp.sh`:
1. **Auto-Detection:** Leave IP/Port entries blank in the startup dialog (or rely on pre-filled auto-detected values) to automatically bind your PC LAN/Wi-Fi IP and active simulator port (`0.0.0.0`).
2. **Modular Output Routing:** Select from the dropdown whether to route telemetry to all outputs (**Auto / All**), **Web Live Dash only**, a **UDP Device**, a **USB HID Wheel/LEDs**, or a **Serial MCU**.

---

## 2. Per-Simulator Setup (Linux / Proton)

### Le Mans Ultimate (LMU) & rFactor 2 (rF2) — 100% Native (No Plugins)
1. **No external plugins required:** Do not place any `.dll` files inside the game's `Plugins/` folder (prevents startup crashes on Proton 9.0 / GE-Proton). The bridge reads engine, gears, hybrid energy (Battery/ERS), and 4-wheel IMO/wear/pressure data directly via native Linux kernel memory (`process_vm_readv`) and local REST API (`5397` / `6397`).
2. In **Steam Properties**:
   - Under **Compatibility**, select **`Proton 9.0`** or **`Proton Experimental`** for rF2, and **`GE-Proton`** / **`Proton Experimental`** for LMU.
   - Under **Controller**, select **Disable Steam Input**.
3. In the game's **Controls -> Force Feedback** menu, enable **Invert Force Feedback** if using a Thrustmaster wheel.
4. Launch the game, open **OpenSimWheel Hub**, select **LMU** or **RF2**, and click **Start Telemetry** (or **OK**).

### Assetto Corsa Competizione (ACC)
1. Launch ACC at least once on Steam to initialize its Proton prefix (`AppID 805550`).
2. Run **`./scripts/setup_acc_proton.sh`** once (or select **ACC** during installation) to configure Shared Memory forwarding inside the ACC Steam Proton prefix (ports `9000`/`9001`).
3. Launch ACC, open **OpenSimWheel Hub**, select **ACC (Assetto Corsa Competizione)**, and start telemetry.

### Assetto Corsa (AC)
1. Launch the game at least once on Steam to initialize its Proton prefix (`AppID 244210`).
2. Run **`./scripts/setup_ac_proton.sh`** once (internal port `9003`, with automatic `mmap` release when returning to the menu).
3. Launch AC, open **OpenSimWheel Hub**, select **AC (Assetto Corsa)**, and start telemetry.

### Assetto Corsa EVO (ACE)
1. Launch the game at least once on Steam to initialize its Proton prefix (`AppID 3058630`).
2. Run **`./scripts/setup_ace_proton.sh`** once (internal port `9005`, native `Local\acevo_pmf_*` reader with automatic real engine rev-limiter detection).
3. Launch ACE, open **OpenSimWheel Hub**, select **ACE (Assetto Corsa EVO)**, and start telemetry.

### RaceRoom Racing Experience (RRRE)
1. Launch the game at least once on Steam to initialize its Proton prefix (`AppID 211500`).
2. Run **`./scripts/setup_rrre_proton.sh`** once (internal port `9007`, native `Local\$R3E` reader).
3. **Wheel Tips on Linux:**
   - In **Steam Properties for RaceRoom -> Controller**, select **Disable Steam Input** and set Launch Options to `SDL_JOYSTICK_HIDAPI=1 PROTON_ENABLE_HIDRAW=1 %command%`.
4. Launch RaceRoom, open **OpenSimWheel Hub**, select **RRRE (RaceRoom)**, and start telemetry.

### Project Motor Racing (PMR)
1. Enable UDP telemetry output in PMR settings on port **`7576`** (or `5606`).
2. Open **OpenSimWheel Hub**, select **PMR (Project Motor Racing)**, and start telemetry.

---

## 3. Native Windows 10/11 Setup (C++20 Core + Motorsport GUI)

**OpenSimWheel Hub** runs natively on **Windows 10/11** using the exact same C++20 engine and Dear ImGui Pit-Wall interface (no Python or Proton required):
1. Open **PowerShell** and run `install_windows.ps1` (automatically installs Git, CMake, Visual Studio Build Tools, compiles the C++20 engine, and launches `opensimwheel_hub.exe`).
2. **Direct Native Shared Memory:** Reads telemetry directly from **LMU, rF2, ACC, AC, ACE, RRRE, and PMR** on Windows with zero external plugins.
3. Verify your auto-detected PC IP, enter your target UDP device IP/port (`20777`) or Serial `COM` port in the launcher (saved automatically in `config.ini`), select your simulator, and click **Start Telemetry**.

---

## 4. Smart Auto-Sniffer, Central Config & Web Live Dash
- **Auto-Sniffer & Self-Healing:** On startup, OpenSimWheel automatically detects your PC's local LAN/Wi-Fi IP address, scans the network for compatible UDP display wheels or tablets, validates `config.ini`, and repairs Proton SHM scripts if needed.
- **Central Config (`config.ini` & `osw_bridge.ini`):** Network settings, language preferences, and simulator ports (`[SIM_RF2]`, `[SIM_LMU]`, `[SIM_ACC]`, `[SIM_AC]`, `[SIM_ACE]`, `[SIM_RRRE]`, `[SIM_PMR]`) are saved automatically and can be extended directly.
- **Web Live Dash (`http://<YOUR_PC_IP>:8080`):** Displays shift LEDs, gear, speed, Battery/ERS/KERS status, TC, ABS, Brake Bias, active FIA flags, fuel consumption, and tyre temps (toggleable between **AVG** and **IMO**).
- **PitWall Timing (`http://<YOUR_PC_IP>:8080/timing`):** Fullscreen timing view with position, lap, current/last/best lap times, and all 3 sectors (`S1 / S2 / S3`), optimized for tablets and smartphones.

---

## 5. Optional Linux Kernel Optimization (Proton Shared Memory & IPC)

During Linux installation (`./installer.sh`), you are asked whether to apply an optional kernel Shared Memory profile (`/etc/sysctl.d/99-opensimwheel-shm.conf`):
- `kernel.shmmax = 2147483648` and `kernel.shmall = 524288`: ensures ample `/dev/shm` shared memory buffers for 100Hz telemetry.
- `kernel.yama.ptrace_scope = 0`: allows external telemetry bridges to attach to Shared Memory exposed by Wine/Proton processes on distros with strict IPC policies (e.g., Ubuntu/Debian).

> **Note:** If you already run a gaming-tuned kernel (e.g., CachyOS, Liquorix) or prefer not to touch `sysctl`, you can safely select **No**. If enabled, `./uninstaller.sh` automatically removes `/etc/sysctl.d/99-opensimwheel-shm.conf`.

---

## 3-Mode Live Delta & Continuous Predicted Lap (Web Live Dash)

The Hybrid Live Dash (`/hybrid`) features a **100Hz Live Delta engine** (`DeltaTracker`) designed to give drivers complete awareness on track:

- **Real-Time Reference Switching:** Tap the top-center **Delta** box (on tablet/iPad) or press **`D`** on your keyboard to cycle through 3 simultaneous references:
  1. **`VS SESSION BEST` (`1/3`):** Live comparison against the fastest valid lap of the current session.
  2. **`VS LAST LAP` (`2/3`):** Live comparison against the previous valid lap.
  3. **`VS EXTERNAL REF` (`3/3`):** Live comparison against your saved best lap on disk (`references/`) for the current track + car combo, active right from Turn 1 of Lap 1.
- **Explicit Uncalculated Lap States:** Instead of displaying an ambiguous `0.000`, the dashboard clearly states why the delta is paused:
  - `GIRO 1 (REG. REF)` / `LAP 1 RECORDING`: First lap in progress, recording the initial reference trace.
  - `GIRO INVALIDATO` / `INVALID LAP`: Off-track / cut detected; this lap will not overwrite your Best Lap.
  - `PIT LANE`: Car is inside the pit lane.
  - `NESSUN REF CARICATO` / `NO REF LOADED`: No external reference saved yet for this track/car combo.
- **Continuous Predicted Lap:** `PREDICTED LAP` updates continuously every hundredth of a second. If a lap is invalidated, it keeps running in **yellow** so you never lose track of your live pace.


## PIN-Protected Self-Healing Vault (`gestisci_vault.sh`)

To protect your working build from accidental overwrites:
- **Seal current build with your personal PIN:** `./gestisci_vault.sh seal`
- **Restore, rebuild & re-sync Proton senders with your PIN:** `./gestisci_vault.sh restore`

### Automatic Live Dash Selection (`http://<PC-IP>:8080/`)

Opening the root URL `http://<PC-IP>:8080/` automatically selects the optimal dashboard layout for the active simulator:
- **Hybrid / Prototype Layout (`livedash_hybrid.html`):** Automatically loaded for **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, or any vehicle equipped with ERS / Battery / Virtual Energy.
- **GT3 / Touring Layout (`livedash_gt3.html`):** Automatically loaded for **ACC**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom (RRRE)**, and **Project Motor Racing (PMR)**.
- **Manual Override URLs:** You can always open a specific layout directly via `/hybrid`, `/gt3`, `/classic`, or `/timing`.
