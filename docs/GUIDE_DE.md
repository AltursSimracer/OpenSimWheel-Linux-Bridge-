# Benutzerhandbuch — OpenSimWheel Hub v1.7.0 (Linux & Windows)
> **Neu in v1.7.0:** **`AUTO`-Modus (Automatische Erkennung aller 7 Simulatoren)** für **LMU, ACC, AC, ACE, RRRE, rF2 und PMR**, automatische Proton-Einrichtung in `avvia_cpp.sh`, **100 % pluginfreies** natives RAM-Auslesen für **LMU** und **rF2** sowie dynamische **`DRS → MAP`**-Anzeige im Live-Dash.

Plattformübergreifende **100 % native C++20 100Hz**-Telemetrie-Bridge (mit adaptivem Anti-Stutter-WLAN-Pacing) für **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, **Assetto Corsa Competizione (ACC)**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom Racing Experience (RRRE)** und **Project Motor Racing (PMR)**.

Sendet Echtzeit-Telemetrie (**Drehzahl, Schalt-LEDs, Gänge, Geschwindigkeit, Kraftstoff & verbleibende Runden, Batterie / ERS / KERS SoC mit Deploy-/Regen-Status, TC, ABS, Bremsbalance/Bias, FIA-Flaggen, 3-Zonen-IMO-Reifentemperaturen, Reifendruck, Verschleiß sowie Runden- und Sektorzeiten**) an:
- **WLAN-/UDP-Lenkräder & DDU-Displays** nach dem F1-2020/2023-UDP-Standard (`Port 20777` — z. B. Thrustmaster SF1000, eigene ESP32/VoCore-Displays sowie Smartphone-/Tablet-Apps wie SimHub, SimDashboard, DashPanel, RS Dash).
- **USB-HID-Lenkräder & -LEDs** (native HID-Ausgabe unter Linux & Windows, einschließlich PXN GT One / VD10).
- **Arduino & serielle MCUs** (einschließlich spezieller Arduino UNO Q WLAN/UDP- + TFT-Pit-Wall-Display-Firmware unter `arduino/OpenSimWheel_UNO_Q`).
- **Integriertes Web Live Dash + PitWall Timing** (`http://<PC-IP>:8080` und `/timing`), direkt im Browser auf PC, Tablet oder Smartphone nutzbar — ganz ohne zusätzliche Hardware.
- **Web Live Dash Hybrid & GT3 (`http://<DEINE_PC_IP>:8080/hybrid` und `/gt3`):** Übersichts-Dashboard mit **DRS / ERS / KERS**-Hybridstatus, Reifendruck/-verschleiß, Elektronik und zentrierten Rundenzeiten — ideal für dedizierte 7-Zoll-Displays.

---

## 1. Installation & Deinstallation unter Linux
1. Doppelklicke auf **`Installa_OpenSimWheel.desktop`** (oder führe `./installer.sh` im Terminal aus).
2. Wähle im Auswahlfenster die auf deinem PC installierten Simulatoren aus: Für **rF2** und **LMU** aktiviert das Installationsprogramm automatisch den nativen Linux-RAM-Zugriff (`kernel.yama.ptrace_scope = 0`), ohne dass externe DLL-Plugins benötigt werden.
3. Das Programm wird unter `~/.local/share/OpenSimWheel` installiert, erstellt `~/.config/OpenSimWheel/osw_bridge.ini` (sowie `config.ini` für die C++20-Engine) und fügt **OpenSimWheel Hub** dem Anwendungsmenü und dem Desktop hinzu.
4. Zur Deinstallation (unter Beibehaltung der Einstellungen) führe `~/.local/share/OpenSimWheel/uninstaller.sh` aus (oder `./uninstaller.sh --purge`, um auch `~/.config/OpenSimWheel` zu entfernen).

### Starten der nativen C++20-Core-Engine (`./avvia_cpp.sh`)
Du kannst den deterministischen **C++20-Kern** mit der ressourcenschonenden **Dear ImGui Motorsport Pit-Wall**-Oberfläche (~0,1 % CPU-Last im Leerlauf) über `./avvia_cpp.sh` starten:
1. **Automatische Erkennung:** Lasse die IP-/Port-Felder im Startdialog leer (oder nutze die automatisch erkannten Werte), um die lokale LAN-/WLAN-IP des PCs und den aktiven Simulator-Port (`0.0.0.0`) automatisch zu binden.
2. **Modulares Ausgabe-Routing:** Wähle im Dropdown-Menü, ob die Telemetrie an alle Ausgänge (**Auto / Alle**), nur an das **Web Live Dash**, ein **UDP-Gerät**, ein **USB-HID-Lenkrad/-LEDs** oder eine **serielle MCU** geleitet werden soll.

---

## 2. Einrichtung nach Simulator (Linux / Proton)

### Le Mans Ultimate (LMU) & rFactor 2 (rF2) — 100 % nativ (Ohne Plugins)
1. **Keine externen Plugins erforderlich:** Lege keine `.dll`-Dateien im `Plugins/`-Ordner des Spiels ab (verhindert Abstürze beim Start unter Proton 9.0 / GE-Proton). Die Bridge liest Motordaten, Gänge, Hybridenergie (Batterie/ERS) und alle 4 Räder (IMO-Temperaturen, Druck, Verschleiß) direkt über den nativen Linux-Kernel-Speicher (`process_vm_readv`) sowie die lokale REST-API (`Port 5397` / `6397`).
2. In den **Steam-Eigenschaften**:
   - Unter **Kompatibilität** **`Proton 9.0`** oder **`Proton Experimental`** für rF2 sowie **`GE-Proton`** / **`Proton Experimental`** für LMU auswählen.
   - Unter **Controller** **Steam-Eingabe deaktivieren** wählen.
3. Aktiviere im Spiel unter **Steuerung -> Force Feedback** die Option **Force Feedback umkehren**, falls du ein Thrustmaster-Lenkrad verwendest.
4. Starte das Spiel, öffne **OpenSimWheel Hub**, wähle **LMU** oder **RF2** und klicke auf **Telemetrie starten** (oder **OK**).

### Assetto Corsa Competizione (ACC)
1. Starte ACC mindestens einmal über Steam, um das Proton-Präfix zu initialisieren (`AppID 805550`).
2. Führe einmalig **`./scripts/setup_acc_proton.sh`** aus (oder wähle **ACC** während der Installation), um die Shared-Memory-Weiterleitung im ACC-Proton-Präfix einzurichten (Ports `9000`/`9001`).
3. Starte ACC, öffne **OpenSimWheel Hub**, wähle **ACC (Assetto Corsa Competizione)** und starte die Telemetrie.

### Assetto Corsa (AC)
1. Starte das Spiel mindestens einmal über Steam, um das Proton-Präfix zu initialisieren (`AppID 244210`).
2. Führe einmalig **`./scripts/setup_ac_proton.sh`** aus (interner Port `9003`, mit automatischer `mmap`-Freigabe bei Rückkehr ins Menü).
3. Starte AC, öffne **OpenSimWheel Hub**, wähle **AC (Assetto Corsa)** und starte die Telemetrie.

### Assetto Corsa EVO (ACE)
1. Starte das Spiel mindestens einmal über Steam, um das Proton-Präfix zu initialisieren (`AppID 3058630`).
2. Führe einmalig **`./scripts/setup_ace_proton.sh`** aus (interner Port `9005`, nativer `Local\acevo_pmf_*`-Reader mit automatischer Erkennung des echten Drehzahlbegrenzers).
3. Starte ACE, öffne **OpenSimWheel Hub**, wähle **ACE (Assetto Corsa EVO)** und starte die Telemetrie.

### RaceRoom Racing Experience (RRRE)
1. Starte das Spiel mindestens einmal über Steam, um das Proton-Präfix zu initialisieren (`AppID 211500`).
2. Führe einmalig **`./scripts/setup_rrre_proton.sh`** aus (interner Port `9007`, nativer `Local\$R3E`-Reader).
3. **Lenkrad-Tipps unter Linux:**
   - Wähle in den **Steam-Eigenschaften für RaceRoom -> Controller** die Option **Steam-Eingabe deaktivieren** und setze die Startoptionen auf `SDL_JOYSTICK_HIDAPI=1 PROTON_ENABLE_HIDRAW=1 %command%`.
4. Starte RaceRoom, öffne **OpenSimWheel Hub**, wähle **RRRE (RaceRoom)** und starte die Telemetrie.

### Project Motor Racing (PMR)
1. Aktiviere die UDP-Telemetrieausgabe in den Einstellungen von PMR auf Port **`7576`** (oder `5606`).
2. Öffne **OpenSimWheel Hub**, wähle **PMR (Project Motor Racing)** und starte die Telemetrie.

---

## 3. Native Unterstützung für Windows 10/11 (C++20-Core + Motorsport-GUI)

**OpenSimWheel Hub** läuft nativ unter **Windows 10/11** mit derselben C++20-Engine und der schlanken Dear ImGui Pit-Wall-Oberfläche (kein Python oder Proton erforderlich):
1. Öffne **PowerShell** und führe `install_windows.ps1` aus (installiert automatisch Git, CMake, Visual Studio Build Tools, kompiliert die C++20-Engine und startet `opensimwheel_hub.exe`).
2. **Direkter nativer Shared Memory:** Liest Telemetriedaten direkt aus **LMU, rF2, ACC, AC, ACE, RRRE und PMR** unter Windows — ganz ohne externe Plugins.
3. Überprüfe deine automatisch erkannte PC-IP, trage Ziel-UDP-IP/Port (`20777`) oder den seriellen `COM`-Port im Launcher ein (wird automatisch in `config.ini` gespeichert), wähle deinen Simulator aus und klicke auf **Telemetrie starten**.

---

## 4. Smart Auto-Sniffer, Zentrale Konfiguration & Web Live Dash
- **Auto-Sniffer & Self-Healing:** Beim Start erkennt OpenSimWheel automatisch die lokale LAN-/WLAN-IP-Adresse deines PCs, durchsucht das Netzwerk nach kompatiblen UDP-Lenkrädern oder Tablets, validiert `config.ini` und repariert bei Bedarf Proton-SHM-Skripte.
- **Zentrale Konfiguration (`config.ini` & `osw_bridge.ini`):** Netzwerkeinstellungen, Spracheinstellungen und Simulator-Ports (`[SIM_RF2]`, `[SIM_LMU]`, `[SIM_ACC]`, `[SIM_AC]`, `[SIM_ACE]`, `[SIM_RRRE]`, `[SIM_PMR]`) werden automatisch gespeichert und lassen sich direkt erweitern.
- **Web Live Dash (`http://<DEINE_PC_IP>:8080`):** Zeigt Schalt-LEDs, Gang, Geschwindigkeit, Batterie-/ERS-/KERS-Status, TC, ABS, Bremsbalance, aktive FIA-Flaggen, Kraftstoffverbrauch und Reifentemperaturen (umschaltbar zwischen **AVG** und **IMO**).
- **PitWall Timing (`http://<DEINE_PC_IP>:8080/timing`):** Vollbild-Zeitnahme mit Position, Runde, aktueller/letzter/bester Rundenzeit und allen 3 Sektoren (`S1 / S2 / S3`), optimiert für Tablets und Smartphones.

---

## 5. Optionale Linux-Kernel-Optimierung (Proton Shared Memory & IPC)

Während der Linux-Installation (`./installer.sh`) wirst du gefragt, ob ein optionales Kernel-Profil für Shared Memory (`/etc/sysctl.d/99-opensimwheel-shm.conf`) angewendet werden soll:
- `kernel.shmmax = 2147483648` und `kernel.shmall = 524288`: sorgt für ausreichend große `/dev/shm`-Puffer für 100Hz-Telemetrie.
- `kernel.yama.ptrace_scope = 0`: erlaubt externen Telemetrie-Bridges den Zugriff auf den Shared Memory von Wine/Proton-Prozessen auf Distributionen mit restriktiven IPC-Regeln (z. B. Ubuntu/Debian).

> **Hinweis:** Wenn du bereits einen Gaming-Kernel verwendest (z. B. CachyOS, Liquorix) oder `sysctl` nicht ändern möchtest, kannst du bedenkenlos **Nein** wählen. Bei Aktivierung entfernt `./uninstaller.sh` die Datei `/etc/sysctl.d/99-opensimwheel-shm.conf` automatisch.

---

## 3-Modi Live-Delta & Kontinuierliche Predicted Lap (Web Live Dash)

Das Hybrid-Dashboard (`/hybrid`) verfügt über eine **100Hz Live-Delta-Engine** (`DeltaTracker`), die dem Fahrer volle Transparenz auf der Strecke bietet:

- **Echtzeit-Referenzwechsel:** Tippen Sie oben in der Mitte auf das **Delta**-Feld (auf Tablet/iPad) oder drücken Sie **`D`** auf der Tastatur, um zwischen den 3 gleichzeitigen Referenzen zu wechseln:
  1. **`VS SESSION BEST` (`1/3`):** Live-Vergleich mit der schnellsten gültigen Runde der aktuellen Sitzung.
  2. **`VS LAST LAP` (`2/3`):** Live-Vergleich mit der vorherigen gültigen Runde.
  3. **`VS EXTERNAL REF` (`3/3`):** Vergleich mit der gespeicherten Bestzeit auf der Festplatte (`references/`) für die aktuelle Strecken-/Fahrzeug-Kombination, aktiv ab Kurve 1 in Runde 1.
- **Klare Statusanzeigen für nicht berechnete Runden:** Anstatt einer irreführenden `0.000` zeigt das Dashboard eindeutig an, warum das Delta pausiert ist:
  - `GIRO 1 (REG. REF)`: Erste Runde läuft, Referenzkurve wird aufgezeichnet.
  - `GIRO INVALIDATO`: Streckenbegrenzung überschritten; diese Runde überschreibt nicht die Bestzeit.
  - `PIT LANE`: Fahrzeug befindet sich in der Boxengasse.
  - `NESSUN REF CARICATO`: Noch keine externe Referenz für diese Strecke/dieses Fahrzeug gespeichert.
- **Kontinuierliche Predicted Lap:** Die voraussichtliche Rundenzeit (`PREDICTED LAP`) wird jede Hundertstelsekunde aktualisiert. Bei einer ungültigen Runde läuft sie in **Gelb** weiter, damit Sie Ihr Tempo jederzeit im Blick behalten.
