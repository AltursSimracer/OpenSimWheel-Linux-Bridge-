## [v1.7.0] - 2026-12-10
### Italiano (IT)
- **100% Plugin-Free su LMU & rF2, Riquadro `DRS → MAP` & Zero-Click Proton:** Lettura RAM nativa diretta per Le Mans Ultimate (offset motore/cambio `+768` e parser REST `focus:true`) senza alcuna DLL esterna, commutazione automatica **`DRS → MAP`** nella Live Dash e auto-configurazione silenziosa dei prefissi Proton (incluso supporto a `Proton - Experimental`).
- **Rilevamento Automatico Simulatore (`Auto-Detect` & Hot-Swap 7 Simulatori):** Il bridge rileva automaticamente quale simulatore è avviato (`LMU`, `ACC`, `AC`, `ACE`, `RRRE`, `rF2`, `PMR`), mostra da solo il nome reale del gioco nella GUI e nella Live Dash senza selezione manuale e gestisce il cambio simulatore a caldo.
- **Wizard Interattivo "Rileva Manettini" nella GUI & Controlli Indipendenti (`TC / BB / ABS / DRS`):** Nuovo wizard a 7 passaggi nel launcher per mappare qualsiasi volante o button box USB direttamente in `config.ini [CONTROLS]`, con gestione indipendente per canale (sincronizzazione nativa `ABS` su ACC + controllo manettini immediato per `TC`, `BB` e `DRS`).
- **Allarmi Bandiere FIA sui LED del Volante & Avviso `LOW FUEL`:** Gli estremi della barra LED superiore del volante PXN lampeggiano in giallo/blu/rosso in caso di bandiera FIA, mentre la Live Dash mostra l'avviso **`BOX THIS LAP • LOW FUEL`** sotto i 2 giri di carburante residui.
- **Visualizzatore Giri (`web/laps.html`), Pit-Stop Fuel Calculator (`REFUEL`) & Slider `LED Shift Point %`:** Tabella interattiva dei giri registrati con Best Lap viola e settori migliori verdi, calcolo automatico litri da imbarcare al pit-stop nella Live Dash e slider nella GUI (`85% - 99%`) per regolare il punto di cambiata dei LED del volante PXN.
- **Motore Analisi Giri C++20 (`LapAnalyzer`: Live Delta-T `±0.000s`, Allarmi Freni & CSV Logger):** Calcolo in tempo reale del distacco istantaneo sul giro record (`±0.000s`), monitoraggio finestra termica freni (`BRK OK / COLD / HOT`) e salvataggio automatico dei giri completati in `logs/telemetry_laps.csv`.
- **Controllo Aggiornamenti GitHub in-app (`Update Notifier`) & Sync TC/ABS Reali su ACC:** Verifica in background all'avvio se è disponibile una nuova release su GitHub e legge i livelli reali di `TC` e `ABS` dalla Shared Memory `acpmf_graphics` di Assetto Corsa Competizione.

### English (EN)
- **100% Plugin-Free LMU & rF2, Dynamic `DRS → MAP` Tile & Zero-Click Proton Setup:** Native kernel RAM reading for Le Mans Ultimate (engine/gear offset `+768` and `focus:true` REST parser) with zero external DLLs, automatic **`DRS → MAP`** tile switching on the Live Dash, and silent Proton prefix auto-setup (including paths with spaces like `Proton - Experimental`).
- **Automatic Simulator Detection (`Auto-Detect` & 7-Sim Hot-Swap):** Automatically detects which simulator is running (`LMU`, `ACC`, `AC`, `ACE`, `RRRE`, `rF2`, `PMR`), displays the real simulator name in both the GUI and Live Dash without manual selection, and supports seamless hot-swapping between titles.
- **Interactive GUI Wheel Rotary Wizard & Per-Channel Controls (`TC / BB / ABS / DRS`):** Built-in 7-step button learn wizard in the launcher to map rotary encoders and DRS buttons from any USB steering wheel or button box directly into `config.ini [CONTROLS]`, with per-channel independence (native ACC `ABS` sync alongside hardware rotary controls).
- **FIA Flag Edge-LED Alerts & `LOW FUEL` Pit Banner:** Flashes the outer top LEDs on PXN wheels for Yellow/Blue/Red flags while displaying a **`BOX THIS LAP • LOW FUEL`** alert on the Live Dash when remaining fuel drops below 2 laps.
- **Lap Telemetry Viewer (`web/laps.html`), Pit-Stop Fuel Calculator (`REFUEL`) & `LED Shift Point %` Slider:** Interactive session lap table with purple Best Lap and green best sectors, live pit-stop refuel calculation on the dashboard, and GUI slider (`85% - 99%`) to tune PXN wheel shift LEDs.
- **C++20 Lap Telemetry Engine (`LapAnalyzer`: Live Delta-T `±0.000s`, Brake Thermal Alerts & CSV Logger):** Real-time lap delta interpolation against session best lap (`±0.000s`), brake thermal window monitoring, and automatic lap logging to `logs/telemetry_laps.csv`.
- **In-App GitHub Update Notifier & Real ACC TC/ABS Sync:** Non-blocking startup check for newer GitHub releases and real `TC` / `ABS` level reading from Assetto Corsa Competizione `acpmf_graphics` Shared Memory.

### Deutsch (DE)
- **100 % Pluginfrei für LMU & rF2, Dynamische `DRS → MAP`-Anzeige & Zero-Click Proton:** Natives RAM-Auslesen für Le Mans Ultimate ohne externe DLLs, automatische **`DRS → MAP`**-Umschaltung im Live-Dash und stille Proton-Einrichtung beim Start.
- **Automatische Simulator-Erkennung (7 Simulatoren & Hot-Swap):** Erkennt automatisch das laufende Spiel (`LMU`, `ACC`, `AC`, `ACE`, `RRRE`, `rF2`, `PMR`) und zeigt den Simulatornamen ohne manuelle Auswahl an.
- **Interaktiver Lenkrad-Assistent & Unabhängige Kanäle (`TC / BB / ABS / DRS`):** 7-Schritte-Assistent im Launcher zum Zuweisen beliebiger Drehregler und DRS-Tasten direkt in `config.ini [CONTROLS]`.
- **FIA-Flaggen-LEDs & `LOW FUEL`-Warnung:** Blinkende äußere Lenkrad-LEDs bei Gelb/Blau/Rot sowie **`BOX THIS LAP • LOW FUEL`**-Hinweis im Live-Dash unter 2 Runden Restbenzin.
- **In-App GitHub Update-Benachrichtigung & Echte ACC TC/ABS-Werte:** Automatische Prüfung auf neue Releases beim Start und direkte `TC`/`ABS`-Erkennung in ACC.

### Français (FR)
- **100 % Sans Plugin sur LMU & rF2, Tuile Dynamique `DRS → MAP` & Proton Zero-Click :** Lecture RAM native directe pour Le Mans Ultimate sans aucune DLL externe, bascule automatique **`DRS → MAP`** sur le Live Dash et configuration silencieuse des préfixes Proton.
- **Détection Automatique du Simulateur (7 Jeux & Hot-Swap) :** Détecte automatiquement le simulateur lancé (`LMU`, `ACC`, `AC`, `ACE`, `RRRE`, `rF2`, `PMR`) et affiche son nom sans sélection manuelle.
- **Assistant Interactif des Encodeurs & Canaux Indépendants (`TC / BB / ABS / DRS`) :** Assistant en 7 étapes dans le lanceur pour configurer n'importe quel volant ou boîte à boutons dans `config.ini [CONTROLS]`.
- **Alertes Drapeaux FIA sur LED Volant & `LOW FUEL` :** Clignotement des LED extérieures du volant pour les drapeaux et alerte **`BOX THIS LAP • LOW FUEL`** sur le Live Dash sous 2 tours restants.
- **Notification de Mise à Jour GitHub & Sync TC/ABS Réels sur ACC :** Vérification automatique des nouvelles versions au démarrage et lecture directe des niveaux `TC`/`ABS` dans ACC.

### Español (ES)
- **100 % Sin Plugins en LMU y rF2, Bloque Dinámico `DRS → MAP` y Proton Zero-Click:** Lectura nativa de RAM para Le Mans Ultimate sin archivos DLL externos, cambio automático **`DRS → MAP`** en el Live Dash y autoconfiguración silenciosa de prefijos Proton.
- **Detección Automática de Simulador (7 Juegos y Cambio en Caliente):** Detecta automáticamente el simulador activo (`LMU`, `ACC`, `AC`, `ACE`, `RRRE`, `rF2`, `PMR`) y muestra su nombre sin selección manual.
- **Asistente Interactivo de Selectores y Canales Independientes (`TC / BB / ABS / DRS`):** Asistente de 7 pasos en el lanzador para mapear cualquier volante o botonera USB directamente en `config.ini [CONTROLS]`.
- **Alertas de Banderas FIA en LEDs del Volante y `LOW FUEL`:** Parpadeo en los LEDs exteriores del volante para banderas FIA y aviso **`BOX THIS LAP • LOW FUEL`** en el Live Dash con menos de 2 vueltas de combustible.
- **Notificador de Actualizaciones de GitHub y Sincronización TC/ABS en ACC:** Comprobación automática de nuevas versiones al iniciar y lectura real de `TC`/`ABS` en ACC.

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


