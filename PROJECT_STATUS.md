## Status and known limitations (v1.6.0)

This project is a working cross-platform **C++20 & Python telemetry hub** that routes live sim racing data to Wi-Fi/UDP wheel displays, USB HID peripherals, Serial MCUs (including Arduino UNO Q), and the built-in Web Live Dash. It was written by a passionate sim racer with the help of AI—the code prioritizes real-world functionality and low CPU overhead (~0.1% idle) over academic elegance, and it works reliably on track.

### What works today
- **3-Mode Live Delta & Continuous Predicted Lap (`DeltaTracker`):** Real-time *O(log n)* distance-interpolated lap delta across all 7 sims (**VS Session Best**, **VS Last Lap**, and **VS External Ref** with automatic JSON track+car record persistence), explicit uncalculated lap states (`Lap 1 Recording`, `Invalid Lap`, `Pit Lane`), and continuous Predicted Lap.
- **Core Telemetry (100Hz):** Speed, gear, RPM and shift LEDs, pit-stop-aware fuel & remaining laps, TC, ABS, Brake Bias, FIA flags, 3-zone IMO tyre temps, pressures, wear, and lap/sector times.
- **Battery / ERS / KERS:** SoC percentage and `DEPLOY` / `REGEN` / `READY` status implemented in the C++20 engine, Dear ImGui Motorsport Pit-Wall GUI, and Web Live Dash.
- **Supported Simulators (7):** Le Mans Ultimate (LMU), rFactor 2 (rF2), Assetto Corsa Competizione (ACC), Assetto Corsa (AC), Assetto Corsa EVO (ACE), RaceRoom Racing Experience (RRRE), and Project Motor Racing (PMR).
- **Platforms:** Native C++20 + Dear ImGui Motorsport GUI on **Linux** (tested on CachyOS / KDE Plasma) and **Windows 10/11** (`install_windows.ps1`), plus legacy Python bridge support.
- **Tested Hardware:** Thrustmaster T-GT II, SF1000 (firmware v9.15), T-LCM, PXN VD10 / GT One (USB HID), Arduino UNO Q, and tablet/PC browsers via Web Live Dash (`port 8080`).
- **Smart Networking:** Universal UDP Auto-Sniffer (`0.0.0.0`), automatic local NIC IP detection, selectable **Output Mode** (*Auto / All*, *Web Live Dash Only*, *UDP Device*, *USB HID Peripheral*, *Serial MCU*), PMR memory management, and unit test suite (`./cpp/build/test_osw`).

### Known limitations / What is still open
- **Battery / ERS / KERS bar on the Thrustmaster SF1000 hardware display:** The values are present and verified in the F1 2020/2023 UDP stream (and work in the Dear ImGui GUI and Web Live Dash), but the SF1000 screen does not render the ERS bar in standard UDP mode. This appears to be a firmware limitation of the wheel itself rather than the bridge, though further testing is welcome.

### Help wanted
Contributions, feedback, and testing on additional hardware are always welcome—especially for:
- Investigating whether specific F1 2020/2023 UDP packet flags enable the **ERS bar on the SF1000** screen;
- Testing and adding profiles for additional **USB HID** or **Wi-Fi/UDP** steering wheels and DDUs.

Feel free to open an issue, submit a pull request, or fork the project!

################################################################################################################

## Stato del progetto e limitazioni note (v1.6.0)

Questo progetto è un **hub telemetrico multipiattaforma (C++20 & Python)** funzionante che instrada i dati dei simulatori di guida in tempo reale verso volanti con display Wi-Fi/UDP, periferiche USB HID, microcontrollori seriali (incluso Arduino UNO Q) e la Web Live Dash integrata. È stato realizzato da un appassionato di simracing con l'aiuto dell'intelligenza artificiale: il codice privilegia la funzionalità reale in pista e un bassissimo consumo di risorse (~0,1% di CPU in idle) rispetto all'eleganza accademica, e funziona in modo affidabile.

### Cosa funziona oggi
- **Telemetria principale (100Hz):** Velocità, marcia, RPM e LED di cambiata, carburante con calcolo giri residui *pit-stop-aware*, TC, ABS, Brake Bias, bandiere FIA, temperature gomme IMO a 3 settori, pressioni, usura e tempi sul giro/settori.
- **Battery / ERS / KERS:** Percentuale di carica (SoC %) e stato (`DEPLOY` / `REGEN` / `READY`) implementati nel motore C++20, nella GUI Dear ImGui Motorsport Pit-Wall e nella Web Live Dash (`/hybrid`).
- **Simulatori supportati (7):** Le Mans Ultimate (LMU), rFactor 2 (rF2), Assetto Corsa Competizione (ACC), Assetto Corsa (AC), Assetto Corsa EVO (ACE), RaceRoom Racing Experience (RRRE) e Project Motor Racing (PMR).
- **Piattaforme:** Core nativo C++20 + GUI Dear ImGui Motorsport su **Linux** (testato su CachyOS / KDE Plasma) e **Windows 10/11** (`install_windows.ps1`), oltre al supporto legacy per il bridge Python.
- **Hardware testato:** Thrustmaster T-GT II, SF1000 (firmware v9.15), T-LCM, PXN VD10 / GT One (USB HID con effetti Damper/Inertia nativi), Arduino UNO Q e browser su PC/tablet tramite Web Live Dash (`porta 8080`).
- **Rete intelligente:** Auto-Sniffer UDP universale (`0.0.0.0`), rilevamento automatico dell'IP locale della scheda di rete, selettore **Modalità Output** (*Auto / Tutti*, *Solo Web Live Dash*, *Dispositivo UDP*, *Periferica USB HID*, *MCU Seriale*), gestione memoria PMR e suite di unit test (`./cpp/build/test_osw`).

### Limitazioni note / Cosa resta aperto
- **Delta giro (Lap delta):** Non ancora implementato in modo unificato su tutti i 7 simulatori.
- **Barra Battery / ERS / KERS sul display hardware del Thrustmaster SF1000:** I valori sono presenti e verificati nel flusso UDP F1 2020/2023 (e funzionano sia nella GUI Dear ImGui sia nella Web Live Dash), ma lo schermo dell'SF1000 non visualizza la barra ERS in modalità UDP standard. Sembra trattarsi di una limitazione del firmware del volante stesso piuttosto che del bridge, ma ulteriori test sono benvenuti.

### Aiuto cercato
Contributi, segnalazioni e test su nuovo hardware sono sempre benvenuti, in particolare per:
- Implementare un calcolo unificato del **delta giro** su tutti e 7 i simulatori;
- Verificare se specifici flag nei pacchetti UDP F1 2020/2023 abilitino la **barra ERS sullo schermo dell'SF1000**;
- Testare e aggiungere profili per altri volanti o display **USB HID** e **Wi-Fi/UDP**.

Sentiti libero di aprire una issue, inviare una pull request o fare un fork del progetto!

