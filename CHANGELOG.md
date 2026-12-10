## [v1.6.2] - 2026-12-10
- **General Release Bug & Regression Fix**: Resolved all regressions and cross-simulator stability issues introduced in the previous release, restoring complete end-to-end compatibility across all 7 supported titles (`LMU`, `PMR`, `rF2`, `AC`, `ACC`, `ACE`, `RRRE`).
- **Direct PXN GT ONE / VD10 Rotary & DRS Hardware Sync**: Native Linux joystick listener (`/dev/input/by-id/usb-PXN_*-joystick`) mapping physical encoders **TC (`BTN 28/29`)**, **Brake Bias (`BTN 30/31`)**, **ABS (`BTN 36/37`)**, and **DRS Toggle (`BTN 4`)** into zero-flicker atomic `DashState` fields (`pxn_manual_*`) across `PMR`, `rF2`, `AC`, `ACC`, `ACE`, and `RRRE` while preserving native game sync on `LMU`.
- **Pit-Wall Live Dash Quick-Selector & IP Auto-Scanner**: Integrated 20-second floating Live Dash selector inside *Pit-Wall Live* (appears on top of fullscreen sims at launch, then auto-hides) with automatic Wi-Fi / LAN / Localhost IP detection and one-click browser launch / URL copy.
- **Web Server `SOCK_CLOEXEC` & 7-Sim Shared Memory Hardening**: Prevented Proton/Wine child processes from inheriting HTTP port `8080`, sanitized out-of-range `acpmf_graphics` and `$R3E` registers (`ACE` & `RRRE`), added dynamic shift-LED `max_rpm` auto-calibration on `Assetto Corsa EVO`, native `rearFlapActivated` DRS on `rF2`, and fixed CSS Grid layout stability (`minmax(0, 1fr)`) in `livedash_gt3.html`.

## [v1.6.1] - 2026-12-10
- **LMU Proton SHM Auto-Calibration**: Real-time offsets for TC (`idx-42`), ABS (`idx-40`), Engine Map (`idx-38`), and Brake Bias (`idx-132`) with automatic REST fallback verification.
- **PXN GT ONE LEDs**: Instant Linux joystick throttle synchronization + Live Dash 40 Hz polling.
- **Self-Healing PIN Vault (`gestisci_vault.sh`)**: AES-256 encrypted local backup to restore or seal verified builds.
- **Clean Desktop Integration**: Single `Game` category entry in application menus.

# Changelog - OpenSimWheel Hub

## v1.6.0 (2026-12-08)
### Novità principali / Key Features
- **3-Mode Live Delta Tracker (C++20 & Python):** Implementato il motore di calcolo del delta sul giro in tempo reale (`DeltaTracker.hpp` / `delta_tracker.py`) con interpolazione lineare *O(log n)* a 100Hz su tutti i 7 simulatori. Supporta contemporaneamente 3 riferimenti selezionabili al tocco o da tastiera (`D`):
  1. **VS Session Best (`1/3`)**: confronto istantaneo contro il miglior giro valido della sessione corrente.
  2. **VS Last Lap (`2/3`)**: confronto contro il giro precedente valido.
  3. **VS External Ref (`3/3`)**: confronto contro un giro di riferimento esterno / record salvato su file JSON per combinazione pista+auto (`references/`), attivo fin dalla prima curva del Giro 1.
- **Stati Espliciti per Giri Non Calcolati & Predicted Lap Continuo:** La Web Live Dash (`livedash_hybrid.html`) sostituisce lo zero ambiguo con stati chiari (`GIRO 1 (REG. REF)`, `GIRO INVALIDATO`, `PIT LANE`, `USCITA BOX`, `NESSUN REF CARICATO`). Il **Predicted Lap** rimane sempre attivo e vira al giallo nei giri invalidati per non perdere il riferimento sul passo.
- **Compatibilità Hardware Estesa:** Testato su **PXN VD10 + GT One** (USB HID) mantenendo piena compatibilità con **Thrustmaster SF1000** (pacchetto UDP `udp_sf1000_delta_ms`).

---

## v1.5.0 (2026-12-08)
### Novità principali / Key Features
- **Nuovo Core Nativo in C++20 & GUI Dear ImGui Motorsport:** Riscrittura del motore telemetrico a 100Hz in **C++20** (`cpp/`) con gestione memoria deterministica (`std::pmr`), suite di unit test (`test_osw`) e nuova interfaccia grafica ultra-leggera in **Dear ImGui** (~0.1% CPU in idle).
- **Supporto Nativo Windows 10/11:** L'intero motore C++20 e l'interfaccia Motorsport girano ora nativamente anche su **Windows 10 e 11** leggendo direttamente la Shared Memory dei 7 simulatori senza Python o Proton, con installazione e compilazione automatizzata tramite `install_windows.ps1`.
- **Telemetria Battery / ERS / KERS & Barra Energia Live:** Aggiunto il monitoraggio dello stato di carica (SoC %) e delle modalità (`DEPLOY` / `REGEN` / `READY`) nella GUI Dear ImGui, nei pacchetti UDP e nella Web Live Dash.
- **Routing Modulare degli Output & Supporto USB HID / Serial:** Selettore dinamico per instradare i dati verso **Auto / All (UDP + USB + Web)**, **Solo Web Live Dash**, **Dispositivo UDP (`20777`)**, **Volanti/LED USB HID nativi** (inclusi PXN VD10 / GT One) o **MCU Seriali / Arduino UNO Q** (`arduino/OpenSimWheel_UNO_Q`).
- **Auto-Sniffer di Rete Universale (`0.0.0.0`) & Avvio Rapido:** Rilevamento automatico dell'IP locale della scheda di rete, ascolto simultaneo su `127.0.0.1` e LAN, supporto multilingua dinamico da `config.ini` e script di build/avvio rapido `./avvia_cpp.sh`.

---

## v1.4.0 (2026-11-17)
### Novità principali / Key Features
- **Web Live Dash & Temperature Gomme IMO:** Supporto alle temperature gomme a 3 settori (**Inner / Middle / Outer**) con orientamento speculare reale tra lato sinistro (`FL/RL`) e destro (`FR/RR`), gradiente colore dinamico continuo (HSL), filtro anti-sfarfallio EMA e rilevamento automatico `has_imo`.
- **PitWall Timing & Settore 3 (`S3`):** Calcolo automatico e stabile del terzo settore (`S3`) su tutti i simulatori supportati, con layout ottimizzato anche per iPad e browser mobile (`100dvh` e fetch anti-accavallamento).
- **ACC Shared Memory Completo (`acpmf_physics`):** Estesa la lettura della memoria condivisa a 512 byte per estrarre anche il **Brake Bias** reale e i 3 settori **IMO** delle gomme.
- **Fix Le Mans Ultimate (`LMU`) & rFactor 2 (`rF2`):** Risolto un errore sulla lettura delle bandiere di settore REST in LMU, aggiunto il calcolo stabile di `S3` e migliorata la gestione di `tyre_press` e `tyre_wear` al cambio simulatore.
- **Installer, Uninstaller & Documentazione Multilingua:** Aggiornati `installer.sh`, `uninstaller.sh` (con supporto grafico Zenity e flag `--purge`) e allineate tutte e 5 le guide utente (`IT`, `EN`, `DE`, `FR`, `ES`).

---

## v1.3.0 (2026-11-16)
### Novità principali / Key Features
- **Configurazione centrale isolata (`osw_bridge.ini`):** Sezioni dedicate (`[SIM_PMR]`, `[SIM_LMU]`, `[SIM_ACC]`, `[SIM_AC]`, `[SIM_ACE]`, `[SIM_RRRE]`, `[SIM_RF2]`) con porte UDP esclusive per evitare qualsiasi interferenza al cambio simulatore.
- **Script Proton indipendenti:** Suddivisione in `setup_ac_proton.sh`, `setup_ace_proton.sh`, `setup_rrre_proton.sh` e `setup_acc_proton.sh`.
- **Auto-riparazione all'avvio (`_auto_ripara_prefisso_proton`):** Ripristino automatico di `osw_bridge.ini`, pulizia dei file `stop*.flag` residui e rigenerazione automatica di `drive_c/osw_shm` nei prefissi Steam.
- **Assetto Corsa EVO (`ACE`):** Supporto nativo per la nuova memoria condivisa `Local\acevo_pmf_*`, lettura dinamica del limitatore reale (`Offset 204` float) e allineamento marce sul Thrustmaster SF1000.
- **RaceRoom Racing Experience (`RRRE` v3.6):** Allineamento agli offset aggiornati di `Local\$R3E` (`1392` speed, `1396` rps, `1408` gear), protezione `NaN`/`Inf` tramite `math.isfinite()` e pacchetto binario `R3EM` da 84 byte.
- **Stabilità Wi-Fi Thrustmaster SF1000 e Proton:** Frequenza ottimizzata a 40 Hz (`0.025s`) con protezione istanza singola anti-balbuzie sul display Wi-Fi, rilascio automatico `mmap` al ritorno ai box/menu e chiusura pulita dei processi senza `SIGKILL`.


