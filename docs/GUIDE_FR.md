# Guide Utilisateur — OpenSimWheel Hub v1.7.0 (Linux & Windows)
> **Nouveautés v1.7.0 :** Mode **`AUTO` (Détection automatique des 7 simulateurs)** pour **LMU, ACC, AC, ACE, RRRE, rF2 et PMR**, configuration automatique silencieuse des préfixes Proton dans `avvia_cpp.sh`, lecture RAM native **100 % sans plugin** sur **LMU** et **rF2**, et tuile dynamique **`DRS → MAP`** sur le Live Dash.

Pont de télémétrie multiplateforme **100 % natif C++20** à **100Hz** (avec régulation adaptative anti-saccade Wi-Fi) pour **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, **Assetto Corsa Competizione (ACC)**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom Racing Experience (RRRE)** et **Project Motor Racing (PMR)**.

Envoie la télémétrie en temps réel (**régime moteur, LED de changement de rapport, vitesses, vitesse, carburant et tours restants, Batterie / ERS / KERS SoC avec état Deploy/Regen, TC, ABS, répartition de freinage/Bias, drapeaux FIA, températures des pneus/IMO 3 zones, pressions, usure et temps au tour/secteur**) vers :
- **Volants avec écran Wi-Fi/UDP & écrans DDU** compatibles avec le standard UDP F1 2020/2023 (`port 20777` — y compris Thrustmaster SF1000, volants custom ESP32/VoCore et applications mobile/tablette comme SimHub, SimDashboard, DashPanel, RS Dash).
- **Volants & LED USB HID** (sortie HID native sous Linux & Windows, y compris PXN GT One / VD10).
- **Arduino & MCU Série** (y compris le firmware dédié d'affichage Pit-Wall Wi-Fi/UDP + TFT Arduino UNO Q dans `arduino/OpenSimWheel_UNO_Q`).
- **Web Live Dash + PitWall Timing intégrés** (`http://<IP-DU-PC>:8080` et `/timing`), accessibles depuis le navigateur de n'importe quel PC, tablette ou smartphone sans matériel supplémentaire.
- **Web Live Dash Hybrid & GT3 (`http://<VOTRE_IP_PC>:8080/hybrid` et `/gt3`) :** Tableau de bord haute lisibilité incluant l’état hybride **DRS / ERS / KERS**, pressions/usure des pneus, électronique et temps au tour centrés, idéal pour les écrans dédiés de 7 pouces.

---

## 1. Installation & Désinstallation sous Linux
1. Exécutez **`./installer.sh`** dans le terminal (ou double-cliquez sur **`Installa_OpenSimWheel.desktop`**).
2. Sélectionnez les simulateurs installés sur votre PC : pour **rF2** et **LMU**, l'installateur active automatiquement la lecture native de la RAM Linux (`kernel.yama.ptrace_scope = 0`) sans aucun plugin DLL externe.
3. Le programme s'installe dans `~/.local/share/OpenSimWheel`, crée `~/.config/OpenSimWheel/osw_bridge.ini` (ainsi que `config.ini` pour le moteur C++20) et ajoute **OpenSimWheel Hub** à votre menu d'applications et sur le Bureau.
4. Pour désinstaller tout en conservant vos paramètres, exécutez `~/.local/share/OpenSimWheel/uninstaller.sh` (ou `./uninstaller.sh --purge` pour supprimer également `~/.config/OpenSimWheel`).

### Lancement du Cœur Natif C++20 (`./avvia_cpp.sh`)
Vous pouvez lancer le cœur déterministe **C++20** avec l'interface légère **Dear ImGui Motorsport Pit-Wall** (~0,1 % de CPU au repos) via `./avvia_cpp.sh` :
1. **Détection automatique :** Laissez les champs IP/Port vides dans la fenêtre de démarrage (ou utilisez les valeurs pré-remplies détectées automatiquement) pour lier l'IP LAN/Wi-Fi locale de votre PC et le port actif du simulateur (`0.0.0.0`).
2. **Routage de sortie modulaire :** Choisissez dans le menu déroulant d'envoyer la télémétrie vers toutes les sorties (**Auto / Toutes**), uniquement vers le **Web Live Dash**, un **Périphérique UDP**, un **Volant/LED USB HID** ou un **MCU Série**.

---

## 2. Configuration par Simulateur (Linux / Proton)

### Le Mans Ultimate (LMU) & rFactor 2 (rF2) — 100 % Natif (Sans Plugins)
1. **Aucun plugin externe requis :** Ne placez aucun fichier `.dll` dans le dossier `Plugins/` du jeu (évite les plantages au démarrage sous Proton 9.0 / GE-Proton). Le pont lit le moteur, les rapports, l'énergie hybride (Batterie/ERS) et les données IMO/usure/pression des 4 roues directement via la mémoire native du noyau Linux (`process_vm_readv`) et l'API REST locale (`5397` / `6397`).
2. Dans les **Propriétés Steam** :
   - Sous **Compatibilité**, sélectionnez **`Proton 9.0`** ou **`Proton Experimental`** pour rF2, et **`GE-Proton`** / **`Proton Experimental`** pour LMU.
   - Sous **Contrôleur**, sélectionnez **Désactiver Steam Input**.
3. Dans le menu en jeu **Controls -> Force Feedback**, activez **Invert Force Feedback** si vous utilisez un volant Thrustmaster.
4. Lancez le jeu, ouvrez **OpenSimWheel Hub**, sélectionnez **LMU** ou **RF2** et cliquez sur **Démarrer Télémétrie** (ou **OK**).

### Assetto Corsa Competizione (ACC)
1. Lancez ACC au moins une fois sur Steam pour initialiser son préfixe Proton (`AppID 805550`).
2. Exécutez une seule fois **`./scripts/setup_acc_proton.sh`** (ou sélectionnez **ACC** lors de l'installation) pour configurer le transfert de la mémoire partagée dans le préfixe Proton d'ACC (ports `9000`/`9001`).
3. Lancez ACC, ouvrez **OpenSimWheel Hub**, sélectionnez **ACC (Assetto Corsa Competizione)** et démarrez la télémétrie.

### Assetto Corsa (AC)
1. Lancez le jeu au moins une fois sur Steam pour initialiser son préfixe Proton (`AppID 244210`).
2. Exécutez une seule fois **`./scripts/setup_ac_proton.sh`** (port interne `9003`, avec libération automatique de `mmap` lors du retour au menu).
3. Lancez AC, ouvrez **OpenSimWheel Hub**, sélectionnez **AC (Assetto Corsa)** et démarrez la télémétrie.

### Assetto Corsa EVO (ACE)
1. Lancez le jeu au moins une fois sur Steam pour initialiser son préfixe Proton (`AppID 3058630`).
2. Exécutez une seule fois **`./scripts/setup_ace_proton.sh`** (port interne `9005`, lecteur natif `Local\acevo_pmf_*` avec détection automatique du rupteur réel du moteur).
3. Lancez ACE, ouvrez **OpenSimWheel Hub**, sélectionnez **ACE (Assetto Corsa EVO)** et démarrez la télémétrie.

### RaceRoom Racing Experience (RRRE)
1. Lancez le jeu au moins une fois sur Steam pour initialiser son préfixe Proton (`AppID 211500`).
2. Exécutez une seule fois **`./scripts/setup_rrre_proton.sh`** (port interne `9007`, lecteur natif `Local\$R3E`).
3. **Conseils pour les volants sous Linux :**
   - Dans **Propriétés Steam pour RaceRoom -> Contrôleur**, sélectionnez **Désactiver Steam Input** et définissez les options de lancement sur `SDL_JOYSTICK_HIDAPI=1 PROTON_ENABLE_HIDRAW=1 %command%`.
4. Lancez RaceRoom, ouvrez **OpenSimWheel Hub**, sélectionnez **RRRE (RaceRoom)** et démarrez la télémétrie.

### Project Motor Racing (PMR)
1. Activez la sortie télémétrie UDP dans les paramètres de PMR sur le port **`7576`** (ou `5606`).
2. Ouvrez **OpenSimWheel Hub**, sélectionnez **PMR (Project Motor Racing)** et démarrez la télémétrie.

---

## 3. Support Natif sous Windows 10/11 (Cœur C++20 + GUI Motorsport)

**OpenSimWheel Hub** fonctionne nativement sous **Windows 10/11** en utilisant exactement le même moteur C++20 et l'interface légère Dear ImGui Pit-Wall (aucun Python ni Proton requis) :
1. Ouvrez **PowerShell** et exécutez `install_windows.ps1` (installe automatiquement Git, CMake, Visual Studio Build Tools, compile le moteur C++20 et lance `opensimwheel_hub.exe`).
2. **Mémoire Partagée Native Directe :** Lit la télémétrie directement depuis **LMU, rF2, ACC, AC, ACE, RRRE et PMR** sous Windows sans aucun plugin externe.
3. Vérifiez l'IP détectée automatiquement de votre PC, renseignez l'IP/port UDP cible (`20777`) ou le port série `COM` dans le lanceur (enregistrés automatiquement dans `config.ini`), choisissez votre simulateur et cliquez sur **Démarrer Télémétrie**.

---

## 4. Auto-Sniffer Intelligent, Configuration Centrale & Web Live Dash
- **Auto-Sniffer & Auto-Réparation :** Au démarrage, OpenSimWheel détecte automatiquement l'adresse IP LAN/Wi-Fi locale de votre PC, scanne le réseau pour trouver les volants à écran UDP ou tablettes compatibles, valide `config.ini` et répare les scripts SHM Proton si nécessaire.
- **Configuration Centrale (`config.ini` & `osw_bridge.ini`) :** Les paramètres réseau, préférences de langue et ports des simulateurs (`[SIM_RF2]`, `[SIM_LMU]`, `[SIM_ACC]`, `[SIM_AC]`, `[SIM_ACE]`, `[SIM_RRRE]`, `[SIM_PMR]`) sont enregistrés automatiquement et peuvent être étendus directement.
- **Web Live Dash (`http://<IP_DE_VOTRE_PC>:8080`) :** Affiche LED de changement de rapport, vitesse engagée, vitesse, état Batterie/ERS/KERS, TC, ABS, répartition de freinage, drapeaux FIA actifs, consommation de carburant et température des pneus (commutable entre **MEDIA** et **IMO**).
- **PitWall Timing (`http://<IP_DE_VOTRE_PC>:8080/timing`) :** Vue plein écran de chronométrage avec position, tour, temps actuel/dernier/meilleur et les 3 secteurs (`S1 / S2 / S3`), optimisée pour tablettes et smartphones.

---

## 5. Optimisation Optionnelle du Noyau Linux (Mémoire Partagée Proton & IPC)

Lors de l'installation sous Linux (`./installer.sh`), il vous est proposé d'appliquer un profil optionnel de mémoire partagée du noyau (`/etc/sysctl.d/99-opensimwheel-shm.conf`) :
- `kernel.shmmax = 2147483648` et `kernel.shmall = 524288` : garantit des tampons `/dev/shm` suffisants pour la télémétrie 100Hz.
- `kernel.yama.ptrace_scope = 0` : permet aux ponts de télémétrie externes d'accéder à la mémoire partagée exposée par Wine/Proton sur les distributions ayant des restrictions IPC strictes (ex. Ubuntu/Debian).

> **Note :** Si vous utilisez déjà un noyau optimisé pour le jeu (ex. CachyOS, Liquorix) ou préférez ne pas modifier `sysctl`, vous pouvez choisir **Non**. S'il est activé, `./uninstaller.sh` supprime automatiquement `/etc/sysctl.d/99-opensimwheel-shm.conf`.

---

## Live Delta à 3 Modes & Predicted Lap Continu (Web Live Dash)

Le tableau de bord hybride (`/hybrid`) intègre un moteur **Live Delta à 100Hz** (`DeltaTracker`) offrant au pilote une visibilité totale en piste :

- **Changement de Référence en Temps Réel :** Touchez l'encadré **Delta** en haut au centre (sur tablette/iPad) ou appuyez sur la touche **`D`** du clavier pour basculer entre les 3 références simultanées :
  1. **`VS SESSION BEST` (`1/3`) :** Comparaison instantanée avec le meilleur tour valide de la session en cours.
  2. **`VS LAST LAP` (`2/3`) :** Comparaison instantanée avec le dernier tour valide effectué.
  3. **`VS EXTERNAL REF` (`3/3`) :** Comparaison avec le record enregistré sur disque (`references/`) pour la combinaison circuit + voiture actuelle, actif dès le premier virage du Tour 1.
- **États Explicites pour les Tours Non Calculés :** Au lieu d'afficher un `0.000` trompeur, le tableau de bord indique clairement pourquoi le delta est suspendu :
  - `GIRO 1 (REG. REF)` : Premier tour en cours, enregistrement de la trace de référence.
  - `GIRO INVALIDATO` : Coupure de piste détectée ; ce tour ne mettra pas à jour le Best Lap.
  - `PIT LANE` : Voiture dans la voie des stands.
  - `NESSUN REF CARICATO` : Aucune référence externe enregistrée pour ce circuit/voiture.
- **Predicted Lap Continu :** Le temps au tour prévu (`PREDICTED LAP`) se met à jour chaque centième de seconde. Si un tour est invalidé, il continue de défiler en **jaune** pour ne jamais perdre votre repère de rythme.
