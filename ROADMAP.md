# OpenSimWheel Linux Bridge — Riepilogo & Roadmap Sviluppi Futuri

## Completato (Release v1.7.1)
- **Trasparenza Open Source & Zero Sniffer:** Popup informativo in 5 lingue (`IT`, `EN`, `DE`, `FR`, `ES`) e garanzia privacy/sicurezza nell'intestazione del progetto (zero plugin esterni, solo lettura locale `/dev/shm`).
- **GUI Motorsport & Localizzazione 5 Lingue:** Font vettoriali TrueType nitidi, traduzione completa in 5 lingue del **Wizard Manettini Volante (`TC / BB / ABS / DRS`)**, di **Pit-Wall Launcher** e di **Pit-Wall Live**.
- **Dashboard Dedicata Display 7" (`1024x600`):** Nuova interfaccia touch ad alto contrasto (`web/dash_7inch.html`) con 3 modalità rapide (`TIMING + LAPS`, `SOLO TIMING`, `SOLO LAPS`).
- **Installer Universale Multi-Distro Linux:** Supporto automatico per **Fedora/Nobara**, **Debian/Ubuntu/Mint**, **Arch/Manjaro/SteamOS** e **openSUSE** con regole `udev` e permessi seriali (`dialout` / `uucp`).
- **Integrità & Sicurezza:** `SHA256SUMS.txt` verificato al 100% e **Golden Vault** AES-256 sigillato con PIN.

## In Lavorazione / Prossima Release (Hardware Expansion)
1. **Integrazione Arduino UNO Q 2.0 + Display SPI `480x320` (`ILI9488`) [IN LAVORAZIONE]:**
   - Visualizzazione telemetrica hardware a bassa latenza (marcia, RPM, bandiere FIA, Delta-T, gomme e parametri vettura) tramite collegamento seriale USB / UART e `BridgeUDP` (`20779`).
   - Ottimizzazione firmware dedicato per display SPI `480x320` (`ILI9488`) e selezione rapida della porta seriale nella GUI.
2. **Integrazione Microcontrollore ESP32 [IN LAVORAZIONE]:**
   - Supporto nativo per moduli telemetrici compatti **ESP32** su volanti DIY, DDU secondari e barre LED shift lights (`WS2812B`) via seriale USB o Wi-Fi UDP a bassa latenza.
3. **Nuove Dashboard Web & Analisi Dati:**
   - Nuovi layout dedicati (Formula / Open-Wheel e Rally/WRC) ed esportazione automatica dei log di sessione.
