## Stato del progetto e limiti noti (v1.6.0)

Questo progetto è un hub telemetrico multipiattaforma (**C++20 & Python a 100Hz**) per Linux e Windows che invia la telemetria dei simulatori di guida ai display UDP dei volanti, periferiche USB HID, microcontrollori Arduino e alla Web Live Dash integrata. È stato scritto da un appassionato, con l'aiuto di un'AI, privilegiando prestazioni reali (~0.1% CPU in idle) e affidabilità in pista.

### Cosa funziona oggi
- **Telemetria completa (100Hz):** Velocità, marcia, giri motore e LED del cambio, livello di carburante *pit-stop-aware* e giri stimati, TC, ABS, Brake Bias, Bandiere FIA, temperature gomme a 3 zone (IMO), pressioni, usura e tempi sul giro/settore.
- **Live Delta a 3 modalità & Predicted Lap (`DeltaTracker`):** Calcolo istantaneo del delta con interpolazione lineare su distanza lungo il tracciato (**VS Session Best**, **VS Last Lap**, **VS External Ref** con salvataggio record su disco), gestione esplicita dei giri non calcolati (Giro 1, taglio pista, Pit Lane) e tempo previsto continuo.
- **Batteria / ERS / KERS:** Percentuale di carica e stato (`DEPLOY` / `REGEN` / `READY`) funzionanti nella GUI Dear ImGui, nei pacchetti UDP e nella Web Live Dash.
- **Simulatori supportati (7):** Le Mans Ultimate (LMU), rFactor 2 (rF2), Assetto Corsa Competizione (ACC), Assetto Corsa (AC), Assetto Corsa EVO (ACE), RaceRoom Racing Experience (RRRE) e Project Motor Racing (PMR).
- **Hardware testato:** PXN VD10 + volante GT One (USB HID), Thrustmaster T-GT II, SF1000 (firmware v9.15), T-LCM, Arduino UNO Q e tablet/iPad via Web Live Dash (`porta 8080`).
- **Sistema operativo:** CachyOS Linux (KDE Plasma) e Windows 10/11 nativo.

### Limiti noti / Aree aperte
- **Barra Batteria / ERS / KERS sul display fisico dell'SF1000:** I valori sono presenti e verificati nello stream UDP F1 2020/2023 (e funzionano nella GUI Dear ImGui e nella Web Live Dash), ma il display del volante SF1000 non renderizza la barra ERS in modalità UDP standard a causa di un limite firmware del volante stesso.
