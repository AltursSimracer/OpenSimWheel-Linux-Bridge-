# OpenSimWheel Linux Bridge — Riepilogo & Roadmap Prossima Release

## Completato (Release Attuale)
- Nuove Live Dash: Alfa Cockpit (/alfa), Classic 60/70 (/classic), Pit Wall Timing (/timing) con Battle Radar, Stint Analyzer (/laps) con grafico SVG ed export CSV.
- Navigazione rapida unificata tra tutte le 6 pagine web (incluse GT3 e Hybrid).
- Server C++ (web_server.cpp) e finestra ImGui (racing_gui.cpp) aggiornati a 720x640 con selettore completo.
- SHA256SUMS.txt aggiornato e Golden Vault sigillato.

## Prossima Release (In Programma)
1. Integrazione Arduino (USB Seriale /dev/ttyACM*):
   - Invio telemetria C++ -> Arduino (RPM, Marcia, Velocità, Bandiere, Riserva).
   - Supporto strisce LED WS2812B (Shift Lights) + display 7-segmenti/OLED per marcia.
   - Selettore porta seriale e test hardware nella GUI ImGui.
2. Nuove Dashboard Web:
   - Dash Formula 1 (volante F1 con ERS/DRS e delta live).
   - Dash Rally / WRC (marcia gigante e temperature).
   - Grafico telemetria pedali (Gas/Freno/Frizione) e sterzo in tempo reale.
3. Gestione Dati:
   - Esportazione automatica dei giri a fine sessione nella cartella logs/.
