# Guida Utente — OpenSimWheel Hub v1.7.0 (Linux & Windows)
> **Novità v1.7.0:** Modalità **`AUTO (Auto-Detect Tutti i Sim)`** per **LMU, ACC, AC, ACE, RRRE, rF2 e PMR**, auto-configurazione silenziosa dei prefissi Proton in `avvia_cpp.sh`, lettura RAM nativa **100% senza plugin** su **LMU** e **rF2** (inclusi RPM, marce, km/h e DRS) e riquadro dinamico **`DRS → MAP`** nella Live Dash.

Bridge telemetrico multipiattaforma **100% nativo C++20** a **100Hz** (con regolazione adattiva anti-stutter Wi-Fi) per **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, **Assetto Corsa Competizione (ACC)**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom Racing Experience (RRRE)** e **Project Motor Racing (PMR)**.

Invia telemetria in tempo reale (**giri motore, LED di cambiata, marce, velocità, carburante e giri rimanenti, Batteria / ERS / KERS SoC con stato Deploy/Regen, TC, ABS, ripartizione frenata/Bias, bandiere FIA, temperature gomme/IMO a 3 zone, pressioni, usura e tempi sul giro/settori**) a:
- **Volanti con display Wi-Fi/UDP & schermi DDU** compatibili con lo standard UDP F1 2020/2023 (`porta 20777` — inclusi Thrustmaster SF1000, volanti custom ESP32/VoCore e app per smartphone/tablet come SimHub, SimDashboard, DashPanel, RS Dash).
- **Volanti & LED USB HID** (output HID nativo su Linux & Windows, inclusi PXN GT One / VD10).
- **Arduino & MCU Seriali** (incluso il firmware dedicato per display Pit-Wall Wi-Fi/UDP + TFT Arduino UNO Q in `arduino/OpenSimWheel_UNO_Q`).
- **Web Live Dash + PitWall Timing integrati** (`http://<IP-DEL-PC>:8080` e `/timing`), accessibili dal browser di qualsiasi PC, tablet o smartphone senza hardware aggiuntivo.
- **Web Live Dash Hybrid & GT3 (`http://<TUO_IP_PC>:8080/hybrid` e `/gt3`):** Layout ad alta leggibilità con telemetria ibrida (**DRS / ERS / KERS**), pressioni/usura gomme, elettronica e tempi sul giro centrati, ideale per schermi dedicati da 7 pollici.

---

## 1. Installazione e Disinstallazione su Linux
1. Esegui **`./installer.sh`** da terminale (oppure fai doppio clic su **`Installa_OpenSimWheel.desktop`**).
2. Seleziona i simulatori installati: per **rF2** e **LMU** l'installer abilita automaticamente la lettura nativa della RAM (`kernel.yama.ptrace_scope = 0`) senza richiedere alcun plugin DLL esterno.
3. Il programma viene installato in `~/.local/share/OpenSimWheel`, crea `~/.config/OpenSimWheel/osw_bridge.ini` (oltre a `config.ini` per il motore C++20) e aggiunge **OpenSimWheel Hub** al menu applicazioni e sul Desktop.
4. Per disinstallare mantenendo le impostazioni, esegui `~/.local/share/OpenSimWheel/uninstaller.sh` (oppure `./uninstaller.sh --purge` per rimuovere anche `~/.config/OpenSimWheel`).

### Avvio del Core Nativo C++20 (`./avvia_cpp.sh`)
Puoi avviare il core deterministico **C++20** con l'interfaccia leggera **Dear ImGui Motorsport Pit-Wall** (~0,1% di CPU a riposo) tramite `./avvia_cpp.sh`:
1. **Rilevamento automatico:** Lascia vuote le caselle IP/Porta nella finestra iniziale (oppure usa i valori precompilati rilevati automaticamente) per agganciare l'IP LAN/Wi-Fi locale del PC e la porta attiva del simulatore (`0.0.0.0`).
2. **Routing Output Modulare:** Scegli dal menu a tendina se inviare la telemetria a tutte le uscite (**Auto / Tutte**), solo alla **Web Live Dash**, a un **Dispositivo UDP**, a un **Volante/LED USB HID** o a una **MCU Seriale**.

---

## 2. Configurazione per Simulatore (Linux / Proton)

### Le Mans Ultimate (LMU) & rFactor 2 (rF2) — 100% Nativo (Zero Plugin)
1. **Nessun plugin esterno richiesto:** Non copiare alcuna `.dll` nella cartella `Plugins/` del gioco (evita crash all'avvio su Proton 9.0 / GE-Proton). Il bridge legge motore, marce, energia ibrida (Batteria/ERS) e dati IMO/usura/pressione delle 4 ruote direttamente tramite memoria nativa del kernel Linux (`process_vm_readv`) e API REST locale (`5397` / `6397`).
2. Nelle **Proprietà su Steam**:
   - In **Compatibilità**, seleziona **`Proton 9.0`** o **`Proton Experimental`** per rF2, e **`GE-Proton`** / **`Proton Experimental`** per LMU.
   - In **Controller**, imposta **Disattiva Steam Input**.
3. Nel menu **Controls -> Force Feedback** del gioco, attiva **Invert Force Feedback** se usi un volante Thrustmaster.
4. Avvia il gioco, apri **OpenSimWheel Hub**, seleziona **LMU** o **RF2** e clicca su **Avvia Telemetria** (o **OK**).

### Assetto Corsa Competizione (ACC)
1. Avvia almeno una volta ACC su Steam per inizializzare il prefisso Proton (`AppID 805550`).
2. Esegui una sola volta **`./scripts/setup_acc_proton.sh`** (oppure seleziona **ACC** durante l'installazione) per configurare l'inoltro della Shared Memory nel prefisso Proton di ACC (porte `9000`/`9001`).
3. Avvia ACC, apri **OpenSimWheel Hub**, seleziona **ACC (Assetto Corsa Competizione)** e avvia la telemetria.

### Assetto Corsa (AC)
1. Avvia almeno una volta il gioco su Steam per creare il prefisso Proton (`AppID 244210`).
2. Esegui una sola volta **`./scripts/setup_ac_proton.sh`** (porta interna `9003`, con rilascio automatico di `mmap` al ritorno al menu).
3. Avvia AC, apri **OpenSimWheel Hub**, seleziona **AC (Assetto Corsa)** e avvia la telemetria.

### Assetto Corsa EVO (ACE)
1. Avvia almeno una volta il gioco su Steam per creare il prefisso Proton (`AppID 3058630`).
2. Esegui una sola volta **`./scripts/setup_ace_proton.sh`** (porta interna `9005`, lettore nativo `Local\acevo_pmf_*` con rilevamento automatico del limitatore motore reale).
3. Avvia ACE, apri **OpenSimWheel Hub**, seleziona **ACE (Assetto Corsa EVO)** e avvia la telemetria.

### RaceRoom Racing Experience (RRRE)
1. Avvia almeno una volta il gioco su Steam per creare il prefisso Proton (`AppID 211500`).
2. Esegui una sola volta **`./scripts/setup_rrre_proton.sh`** (porta interna `9007`, lettore nativo `Local\$R3E`).
3. **Consigli per volanti su Linux:**
   - Nelle **Proprietà di RaceRoom su Steam -> Controller**, imposta **Disattiva Steam Input** e nelle **Opzioni di avvio** usa `SDL_JOYSTICK_HIDAPI=1 PROTON_ENABLE_HIDRAW=1 %command%`.
4. Avvia RaceRoom, apri **OpenSimWheel Hub**, seleziona **RRRE (RaceRoom)** e avvia la telemetria.

### Project Motor Racing (PMR)
1. Attiva l'uscita telemetria UDP nelle impostazioni di PMR sulla porta **`7576`** (o `5606`).
2. Apri **OpenSimWheel Hub**, seleziona **PMR (Project Motor Racing)** e avvia la telemetria.

---

## 3. Supporto Nativo su Windows 10/11 (Core C++20 + GUI Motorsport)

**OpenSimWheel Hub** funziona nativamente su **Windows 10/11** utilizzando lo stesso motore C++20 e l'interfaccia leggera Dear ImGui Pit-Wall (senza bisogno di Python o Proton):
1. Apri **PowerShell** ed esegui `install_windows.ps1` (installa automaticamente Git, CMake, Visual Studio Build Tools, compila il motore C++20 e avvia `opensimwheel_hub.exe`).
2. **Shared Memory Nativa Diretta:** Legge la telemetria direttamente da **LMU, rF2, ACC, AC, ACE, RRRE e PMR** su Windows senza alcun plugin esterno.
3. Verifica l'IP del tuo PC rilevato automaticamente, inserisci l'IP/porta UDP di destinazione (`20777`) o la porta seriale `COM` nel launcher (salvati automaticamente in `config.ini`), seleziona il simulatore e clicca su **Avvia Telemetria**.

---

## 4. Smart Auto-Sniffer, Configurazione Centrale & Web Live Dash
- **Auto-Sniffer & Auto-Riparazione:** All'avvio, OpenSimWheel rileva automaticamente l'indirizzo IP LAN/Wi-Fi locale del tuo PC, scansiona la rete per trovare volanti con display UDP o tablet compatibili, valida `config.ini` e ripara gli script SHM Proton se necessario.
- **Configurazione Centrale (`config.ini` & `osw_bridge.ini`):** Impostazioni di rete, preferenze di lingua e porte dei simulatori (`[SIM_RF2]`, `[SIM_LMU]`, `[SIM_ACC]`, `[SIM_AC]`, `[SIM_ACE]`, `[SIM_RRRE]`, `[SIM_PMR]`) vengono salvate automaticamente e possono essere estese direttamente.
- **Web Live Dash (`http://<IP_DEL_TUO_PC>:8080`):** Mostra LED di cambiata, marcia, velocità, stato Batteria/ERS/KERS, TC, ABS, ripartizione frenata, bandiere FIA attive, consumo carburante e temperature gomme (commutabile tra **MEDIA** e **IMO**).
- **PitWall Timing (`http://<IP_DEL_TUO_PC>:8080/timing`):** Schermata a tutto schermo con posizione, giro, tempi attuale/ultimo/migliore e tutti e 3 i settori (`S1 / S2 / S3`), ottimizzata per tablet e smartphone.

---

## 5. Ottimizzazione Opzionale Kernel Linux (Shared Memory & IPC Proton)

Durante l'installazione su Linux (`./installer.sh`), viene chiesto se applicare un profilo opzionale per la memoria condivisa del kernel (`/etc/sysctl.d/99-opensimwheel-shm.conf`):
- `kernel.shmmax = 2147483648` e `kernel.shmall = 524288`: garantiscono buffer `/dev/shm` sufficienti per la telemetria a 100Hz.
- `kernel.yama.ptrace_scope = 0`: consente ai bridge esterni di accedere alla memoria condivisa esposta dai processi Wine/Proton sulle distribuzioni con restrizioni IPC attive (es. Ubuntu/Debian).

> **Nota:** Se utilizzi già un kernel ottimizzato per il gaming (es. CachyOS, Liquorix) o preferisci non modificare `sysctl`, puoi scegliere **No** in sicurezza. Se attivato, `./uninstaller.sh` rimuove automaticamente `/etc/sysctl.d/99-opensimwheel-shm.conf`.

---

## Live Delta a 3 Modalità & Predicted Lap (Web Live Dash)

La dashboard ibrida (`/hybrid`) integra un motore di calcolo **Live Delta a 100Hz** (`DeltaTracker`) che fornisce piena consapevolezza di ciò che sta accadendo in pista:

- **Cambio Riferimento in Tempo Reale:** Tocca il riquadro **Delta** in alto al centro (su tablet/iPad) oppure premi il tasto **`D`** sulla tastiera per ruotare tra i 3 riferimenti simultanei:
  1. **`VS SESSION BEST` (`1/3`):** Confronto istantaneo contro il miglior giro valido della sessione corrente.
  2. **`VS LAST LAP` (`2/3`):** Confronto istantaneo contro l'ultimo giro valido completato.
  3. **`VS EXTERNAL REF` (`3/3`):** Confronto contro il record salvato su disco (`references/`) per la combinazione pista + auto attuale, attivo fin dalla prima curva del Giro 1.
- **Stati Espliciti per i Giri Non Calcolati:** Invece di mostrare un fuorviante `0.000`, la dashboard indica chiaramente perché il delta è sospeso:
  - `GIRO 1 (REG. REF)`: Primo giro in corso, registrazione della traccia di riferimento.
  - `GIRO INVALIDATO`: Taglio pista rilevato; il giro attuale non aggiornerà il Best Lap.
  - `PIT LANE`: Vettura nella corsia dei box.
  - `NESSUN REF CARICATO`: Nessun giro esterno salvato ancora per questa pista/auto.
- **Predicted Lap Continuo:** Il tempo sul giro previsto (`PREDICTED LAP`) si aggiorna ad ogni centesimo di secondo. Se il giro viene invalidato, continua a scorrere colorandosi di **giallo** per non farti mai perdere il riferimento sul passo.


## Backup Auto-Riparante Protetto da PIN (`gestisci_vault.sh`)

Per mettere al sicuro la tua configurazione funzionante contro modifiche accidentali:
- **Sigilla la versione corrente con il tuo PIN:** `./gestisci_vault.sh seal`
- **Ripristina, ricompila e risincronizza Proton con il tuo PIN:** `./gestisci_vault.sh restore`

### Selezione Automatica della Live Dash (`http://<IP-PC>:8080/`)

Aprendo l'indirizzo principale `http://<IP-PC>:8080/`, il server sceglie automaticamente la grafica ideale in base al simulatore attivo:
- **Layout Hybrid / Prototipi (`livedash_hybrid.html`):** Caricato automaticamente per **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)** o vetture dotate di ERS / Batteria / Virtual Energy.
- **Layout GT3 / Turismo (`livedash_gt3.html`):** Caricato automaticamente per **ACC**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom (RRRE)** e **Project Motor Racing (PMR)**.
- **Selezione Manuale Diretta:** Puoi comunque forzare in qualsiasi momento una specifica grafica aprendo `/hybrid`, `/gt3`, `/classic` oppure `/timing`.
