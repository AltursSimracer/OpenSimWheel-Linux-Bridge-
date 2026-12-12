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

> **100% Open Source & Zero Data Collection (Privacy & Security Guarantee):**  
> **OpenSimWheel Hub** is 100% free, open-source (`GPL-3.0`), and contains **no external sniffers, trackers, telemetry-harvesting modules, or hidden internet connections** that can steal or transmit personal data from your PC. Network scanning operates strictly inside your local LAN/Wi-Fi subnet solely to detect your own sim-racing wheels and displays.
>  
> **100% Open Source e Zero Raccolta Dati (Garanzia Privacy e Sicurezza):**  
> **OpenSimWheel Hub** è completamente gratuito e Open Source (`GPL-3.0`): **non contiene sniffer esterni, tracker o connessioni nascoste verso Internet** in grado di sottrarre o inviare dati dal tuo PC. La scansione di rete opera esclusivamente nella tua rete locale (LAN/Wi-Fi) al solo scopo di rilevare i tuoi volanti e display da sim-racing.

---

## What's New in v1.7.1
- **Lovely-Style GT3 Live Dash (`/gt3`) & Enhanced Hybrid Dash (`/hybrid`):** Peripheral visual side spotter bars, live ahead/behind gap tracking, automatic `LMGT3` vs `Hypercar` class detection (`DRS` -> `MAP`), dynamic status icons (lights, rain, wipers, engine temperature), FIA flags banner, and interactive pit fuel/tyre strategy.
- **Native Multi-Wheel USB HID Support:** Automatic LED RPM & flag support for **PXN VD10 / GT ONE**, **Logitech (G29 / G920 / G923 / G Pro)**, **Fanatec (CSL / ClubSport / Podium)**, **Moza Racing**, and **Simagic** with zero external drivers.
- **Arduino Display & Arduino UNO Q 2.0 Ready:** 19-byte XOR-verified binary serial protocol + `BridgeUDP` port `20779` support, GUI serial port auto-scanner, and ready-to-flash firmware in `arduino/OpenSimWheel_Display/OpenSimWheel_Display.ino`.
- **Clean Single-Icon Installer:** Automatic cleanup of legacy/duplicate `.desktop` entries across desktop environments.

### Novità nella versione 1.7.1 (IT)
- **Schermata GT3 in diretta (`/gt3`) e Schermata Ibrida (`/hybrid`):** barre visive laterali dello spotter, distacchi in tempo reale davanti e dietro, rilevamento automatico della classe vettura (`LMGT3` / `Hypercar`), 4 icone di stato dinamiche (luci, pioggia, tergicristalli, temperatura motore), banner delle bandiere FIA, 3 barre pedali affiancate (frizione, freno, acceleratore) e strategia sosta carburante/gomme.
- **Analizzatore Giri (`/laps`) e Cronometraggio (`/timing`):** registrazione automatica dei giri completati con lettura continua dalla cronologia di sessione, grafico dell'andamento tempi, calcolo del giro ideale (S1+S2+S3), indice di consistenza ed esportazione in formato CSV.
- **Supporto nativo multi-volante USB HID (zero driver esterni):** gestione automatica dei LED contagiri e delle bandiere per **PXN VD10 / GT ONE** (con supporto nativo accettato anche nel kernel Linux), **Logitech (G29 / G920 / G923 / G Pro)**, **Fanatec (CSL / ClubSport / Podium)**, **Moza Racing** e **Simagic**.
- **Schermo esterno Arduino e Arduino UNO Q 2.0:** protocollo seriale binario a 19 byte con verifica XOR a 115200 baud, supporto nativo UDP sulla porta `20779` per Arduino UNO Q 2.0, scansione automatica delle porte seriali nella finestra principale e grafica 480x320 ILI9488 pronta nello sketch `arduino/OpenSimWheel_Display/OpenSimWheel_Display.ino`.
- **Installatore pulito a icona singola:** pulizia automatica delle voci duplicate nel menu delle applicazioni e aggiornamento della memoria grafica del desktop.

### Neuheiten in Version 1.7.1 (DE)
- **Live-GT3-Anzeige (`/gt3`) & Hybrid-Anzeige (`/hybrid`):** seitliche visuelle Spotter-Balken, Echtzeit-Abstände nach vorn und hinten, automatische Fahrzeugklassenerkennung (`LMGT3` / `Hypercar`), 4 dynamische Statussymbole (Licht, Regen, Scheibenwischer, Motortemperatur), FIA-Flaggenbanner, 3 nebeneinanderliegende Pedalbalken (Kupplung, Bremse, Gas) sowie Boxenstrategie für Kraftstoff und Reifen.
- **Rundenanalyse (`/laps`) & Live-Zeitnahme (`/timing`):** automatische Aufzeichnung abgeschlossener Runden mit direkter Sitzungsverlaufs-Anzeige, Rundenzeit-Diagramm, theoretischer Idealrunde (S1+S2+S3), Konstanzwert und CSV-Export.
- **Native Multi-Lenkrad-USB-HID-Unterstützung (ohne externe Treiber):** automatische Drehzahl-LED- und Flaggensteuerung für **PXN VD10 / GT ONE** (zusätzlich zur nativen Linux-Kernel-Unterstützung), **Logitech (G29 / G920 / G923 / G Pro)**, **Fanatec (CSL / ClubSport / Podium)**, **Moza Racing** und **Simagic**.
- **Externes Arduino-Display & Arduino UNO Q 2.0:** binäres 19-Byte-Seriellprotokoll mit XOR-Prüfsumme bei 115200 Baud, native UDP-Unterstützung auf Port `20779` für Arduino UNO Q 2.0, automatischer Seriellport-Scanner im Hauptfenster und 480x320-ILI9488-Grafik in `arduino/OpenSimWheel_Display/OpenSimWheel_Display.ino`.
- **Sauberes Einzel-Icon-Installationsprogramm:** automatische Bereinigung doppelter Anwendungsmenü-Einträge und Aktualisierung des Desktop-Caches.

### Nouveautés de la version 1.7.1 (FR)
- **Tableau de bord GT3 en direct (`/gt3`) et Hybride (`/hybrid`) :** barres latérales visuelles du spotter, écarts en temps réel devant/derrière, détection automatique de la catégorie (`LMGT3` / `Hypercar`), 4 icônes d'état dynamiques (phares, pluie, essuie-glaces, température moteur), bannière des drapeaux FIA, 3 barres de pédales côte à côte (embrayage, frein, accélérateur) et stratégie carburant/pneus.
- **Analyseur de tours (`/laps`) et Chronométrage (`/timing`) :** enregistrement automatique des tours complétés avec lecture continue de l'historique de session, graphique d'allure, calcul du tour idéal (S1+S2+S3), régularité et exportation CSV.
- **Prise en charge native USB HID multi-volants (sans pilotes externes) :** gestion automatique des LED de régime et des drapeaux pour **PXN VD10 / GT ONE** (avec prise en charge native intégrée au noyau Linux), **Logitech (G29 / G920 / G923 / G Pro)**, **Fanatec (CSL / ClubSport / Podium)**, **Moza Racing** et **Simagic**.
- **Écran externe Arduino et Arduino UNO Q 2.0 :** protocole série binaire de 19 octets avec contrôle XOR à 115200 bauds, prise en charge UDP native sur le port `20779` pour Arduino UNO Q 2.0, détection automatique des ports série dans l'interface principale et affichage 480x320 ILI9488 prêt dans `arduino/OpenSimWheel_Display/OpenSimWheel_Display.ino`.
- **Installateur propre à icône unique :** suppression automatique des entrées en double dans le menu des applications et mise à jour du cache du bureau.

### Novedades en la versión 1.7.1 (ES)
- **Panel GT3 en vivo (`/gt3`) y Panel Híbrido (`/hybrid`):** barras visuales laterales de spotter, diferencias en tiempo real delante y detrás, detección automática de categoría (`LMGT3` / `Hypercar`), 4 iconos de estado dinámicos (luces, lluvia, limpiaparabrisas, temperatura del motor), aviso de banderas FIA, 3 barras de pedales juntas (embrague, freno, acelerador) y estrategia de combustible y neumáticos.
- **Analizador de vueltas (`/laps`) y Cronometraje (`/timing`):** registro automático de vueltas completadas con lectura continua del historial de sesión, gráfico de ritmo, cálculo de vuelta ideal (S1+S2+S3), porcentaje de consistencia y exportación CSV.
- **Soporte nativo USB HID multivolante (sin controladores externos):** gestión automática de LED de revoluciones y banderas para **PXN VD10 / GT ONE** (junto con el soporte nativo integrado en el kernel Linux), **Logitech (G29 / G920 / G923 / G Pro)**, **Fanatec (CSL / ClubSport / Podium)**, **Moza Racing** y **Simagic**.
- **Pantalla externa Arduino y Arduino UNO Q 2.0:** protocolo serie binario de 19 bytes con verificación XOR a 115200 baudios, soporte nativo UDP en el puerto `20779` para Arduino UNO Q 2.0, escáner automático de puertos serie en la ventana principal y gráficos 480x320 ILI9488 listos en `arduino/OpenSimWheel_Display/OpenSimWheel_Display.ino`.
- **Instalador limpio de icono único:** limpieza automática de entradas duplicadas en el menú de aplicaciones y actualización de la caché del escritorio.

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

| Setup Wizard & Open Source Notice | Pit-Wall Launcher (Dear ImGui) |
| :---: | :---: |
| ![Setup Wizard & Open Source Notice](docs/images/setup_wizard.png) | ![Pit-Wall Launcher (Dear ImGui)](docs/images/pitwall_launcher.png) |

| Pit-Wall Live Status (Battery / ERS / KERS) | Web Live Dash & Telemetry |
| :---: | :---: |
| ![Pit-Wall Live Status (Battery / ERS / KERS)](docs/images/pitwall_live.png) | ![Web Live Dash & Telemetry](docs/images/web_livedash.png) |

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

🏎️ Thrustmaster SF1000 Display for Linux

Language / Lingua / Sprache / Idioma / Langue:
🇬🇧 English | 🇮🇹 Italiano | 🇩🇪 Deutsch | 🇪🇸 Español | 🇫🇷 Français

📸 Preview / Anteprima


🇬🇧 English


The Story Behind This Project

Hi! I'm a sim racer in my mid-50s, and I love PC and console gaming—especially sim racing. I used to race with a Thrustmaster SF1000 wheel (which I've now retired), and on Linux, its built-in display just refused to work. On Windows, you have plenty of options that simply aren't available on Linux. Since I really wanted to see my display light up and work properly, I started searching forums for solutions. Every guide pointed to Wine and SimHub—which I love on Windows—but since it isn't native to Linux, getting it to run smoothly can give you a real headache. So, I decided to start writing a few lines of code on my own just to get the screen working. Eventually, I hit a wall—it was getting too difficult—so I asked AI for help to get past that hurdle. From there, I built this release, which I want to share with you—headache-free! Today I race with a PXN VD10 wheelbase and a GT-ONE wheel, and I'm glad to have helped Oleg Makarenko (JacKeTUs) by providing the hardware parameters for this wheelbase so it could be supported in the Linux kernel (hid-universal-pidff / linux-steering-wheels). Since my SF1000 is now retired, I'm leaving this project in the hands of the community—if you have any feedback, I’d be happy to hear it.

🇮🇹 Italiano


La storia dietro questo progetto

Ciao! Sono un simracer di circa 56 anni e amo i giochi su PC e console, in particolare il simracing. Avevo un volante Thrustmaster SF1000 (che ora ho messo a riposo), e su Linux il suo display non ne voleva sapere di funzionare. Su Windows hai molte scelte che qui su Linux non hai, così, volendo vedere il mio display accendersi e funzionare come si deve, ho iniziato a cercare guide e post su come farlo andare. Tutti portavano a Wine e SimHub — che adoro su Windows, ma non essendo nativo su Linux ti fa venire il mal di testa se non funziona bene. Così ho deciso di iniziare a scrivere qualche riga di codice per conto mio per far accendere lo schermo. A un certo punto mi sono bloccato perché era troppo difficile, così ho chiesto aiuto all'IA per superare lo scoglio. Da lì ho costruito questa release che voglio condividere con voi, senza mal di testa! Oggi corro con una base PXN VD10 e volante GT-ONE, e mi fa piacere aver contribuito fornendo a Oleg Makarenko (JacKeTUs) i parametri di questa base volante per il supporto nel kernel Linux (hid-universal-pidff / linux-steering-wheels). Ora che il mio SF1000 è a riposo, lascio questo progetto alla community: se avete dei feedback ne sarò davvero contento.

🇩🇪 Deutsch


Die Geschichte hinter diesem Projekt

Hallo! Ich bin ein Simracer Mitte 50 und liebe PC- und Konsolenspiele – vor allem Simracing. Ich hatte ein Thrustmaster SF1000 Lenkrad (das ich inzwischen in den Ruhestand geschickt habe), aber unter Linux wollte das integrierte Display einfach nicht funktionieren. Unter Windows hat man viele Möglichkeiten, die es unter Linux schlichtweg nicht gibt. Da ich mein Display unbedingt leuchten und richtig funktionieren sehen wollte, habe ich in Foren nach Lösungen gesucht. Alle Anleitungen führten zu Wine und SimHub – auf Windows liebe ich es, aber da es nicht nativ für Linux ist, bereitet einem die Einrichtung echte Kopfschmerzen. Also beschloss ich, selbst ein paar Zeilen Code zu schreiben, um das Display zum Laufen zu bringen. Irgendwann kam ich nicht mehr weiter, weil es zu schwierig wurde, und bat eine KI um Hilfe, um diese Hürde zu überwinden. Daraus ist dieses Release entstanden, das ich nun mit euch teilen möchte – ganz ohne Kopfschmerzen! Heute fahre ich mit einer PXN VD10 Wheelbase und einem GT-ONE Lenkrad und freue mich, dass ich Oleg Makarenko (JacKeTUs) die Hardware-Parameter dieser Base für die Unterstützung im Linux-Kernel (hid-universal-pidff / linux-steering-wheels) beisteuern konnte. Da mein SF1000 nun im Ruhestand ist, übergebe ich dieses Projekt an die Community – über euer Feedback würde ich mich sehr freuen.

🇪🇸 Español


La historia detrás de este proyecto

¡Hola! Soy un simracer de unos 56 años y me encantan los videojuegos de PC y consola, especialmente el simracing. Tenía un volante Thrustmaster SF1000 (que ahora he jubilado), y en Linux su pantalla simplemente se negaba a funcionar. En Windows tienes muchas opciones que aquí en Linux no existen. Como tenía muchas ganas de ver mi pantalla encenderse y funcionar como es debido, empecé a buscar publicaciones sobre cómo hacerla andar. Todas las guías llevaban a Wine y SimHub —que me encanta en Windows, pero al no ser nativo en Linux, te da dolor de cabeza si no va fino—. Así que decidí empezar a escribir algunas líneas de código por mi cuenta para ver funcionar mi pantalla. Al final me quedé atascado porque era demasiado difícil, así que pedí ayuda a la IA para superar ese obstáculo. A partir de ahí construí esta versión (release) que quiero compartir con ustedes, ¡sin dolores de cabeza! Hoy corro con una base PXN VD10 y un volante GT-ONE, y me alegra haber colaborado facilitando a Oleg Makarenko (JacKeTUs) los parámetros de esta base para su soporte en el kernel de Linux (hid-universal-pidff / linux-steering-wheels). Ahora que mi SF1000 está descansando, dejo este proyecto en manos de la comunidad: si tienen algún comentario o feedback, estaré encantado de leerlo.

🇫🇷 Français


L'histoire derrière ce projet

Salut ! Je suis un simracer d'environ 56 ans et j'adore les jeux sur PC et console, en particulier le simracing. J'avais un volant Thrustmaster SF1000 (que j'ai maintenant mis au repos), et sous Linux, son écran refusait tout simplement de fonctionner. Sous Windows, on a plein de choix qu'on n'a pas ici sous Linux. Comme je voulais vraiment voir mon écran s'allumer et fonctionner comme il se doit, j'ai commencé à chercher des posts pour le faire marcher. Toutes les pistes menaient à Wine et SimHub — que j'adore sous Windows, mais comme il n'est pas natif sur Linux, ça donne vite mal à la tête quand ça ne tourne pas rond. J'ai donc décidé d'écrire quelques lignes de code par moi-même pour faire fonctionner l'écran. J'ai fini par bloquer car c'était trop difficile, alors j'ai demandé de l'aide à l'IA pour franchir cet obstacle. À partir de là, j'ai créé cette release que je veux partager avec vous, sans prise de tête ! Aujourd'hui, je roule avec une base PXN VD10 et un volant GT-ONE, et je suis content d'avoir aidé Oleg Makarenko (JacKeTUs) en lui fournissant les paramètres de cette base pour son support dans le noyau Linux (hid-universal-pidff / linux-steering-wheels). Maintenant que mon SF1000 est au repos, je laisse ce projet à la communauté : si vous avez des retours, j'en serai ravi.
