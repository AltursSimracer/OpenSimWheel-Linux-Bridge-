# Guía de Usuario — OpenSimWheel Hub v1.7.0 (Linux y Windows)
> **Novedades v1.7.0:** Modo **`AUTO` (Detección automática de los 7 simuladores)** para **LMU, ACC, AC, ACE, RRRE, rF2 y PMR**, autoconfiguración silenciosa de prefijos Proton en `avvia_cpp.sh`, lectura nativa de RAM **100 % sin plugins** en **LMU** y **rF2**, y bloque dinámico **`DRS → MAP`** en el Live Dash.

Puente de telemetría multiplataforma **100 % nativo en C++20** a **100Hz** (con ajuste adaptativo anti-tartamudeo para Wi-Fi) para **Le Mans Ultimate (LMU)**, **rFactor 2 (rF2)**, **Assetto Corsa Competizione (ACC)**, **Assetto Corsa (AC)**, **Assetto Corsa EVO (ACE)**, **RaceRoom Racing Experience (RRRE)** y **Project Motor Racing (PMR)**.

Envía telemetría en tiempo real (**RPM, LED de cambio, marchas, velocidad, combustible y vueltas restantes, Batería / ERS / KERS SoC con estado Deploy/Regen, TC, ABS, reparto de frenada/Bias, banderas FIA, temperaturas de neumáticos/IMO de 3 zonas, presiones, desgaste y tiempos por vuelta/sector**) a:
- **Volantes con pantalla Wi-Fi/UDP y pantallas DDU** compatibles con el estándar UDP F1 2020/2023 (`puerto 20777` — incluyendo Thrustmaster SF1000, volantes custom ESP32/VoCore y apps para móvil/tablet como SimHub, SimDashboard, DashPanel, RS Dash).
- **Volantes y LED USB HID** (salida HID nativa en Linux y Windows, incluyendo PXN GT One / VD10).
- **Arduino y MCU Serie** (incluyendo firmware dedicado para pantalla Pit-Wall Wi-Fi/UDP + TFT Arduino UNO Q en `arduino/OpenSimWheel_UNO_Q`).
- **Web Live Dash + PitWall Timing integrados** (`http://<IP-DEL-PC>:8080` y `/timing`), accesibles desde el navegador de cualquier PC, tablet o smartphone sin hardware adicional.
- **Web Live Dash Hybrid & GT3 (`http://<TU_IP_PC>:8080/hybrid` y `/gt3`):** Panel de alta visibilidad con estado híbrido **DRS / ERS / KERS**, presiones/desgaste de neumáticos, electrónica y tiempos por vuelta centrados, ideal para pantallas dedicadas de 7 pulgadas.

---

## 1. Instalación y Desinstalación en Linux
1. Ejecuta **`./installer.sh`** en la terminal (o haz doble clic en **`Installa_OpenSimWheel.desktop`**).
2. Selecciona los simuladores instalados en tu PC: para **rF2** y **LMU**, el instalador habilita automáticamente la lectura nativa de RAM en Linux (`kernel.yama.ptrace_scope = 0`) sin necesidad de plugins DLL externos.
3. El programa se instala en `~/.local/share/OpenSimWheel`, crea `~/.config/OpenSimWheel/osw_bridge.ini` (y `config.ini` para el motor C++20) y añade **OpenSimWheel Hub** a tu menú de aplicaciones y al Escritorio.
4. Para desinstalar conservando la configuración, ejecuta `~/.local/share/OpenSimWheel/uninstaller.sh` (o `./uninstaller.sh --purge` para borrar también `~/.config/OpenSimWheel`).

### Ejecución del Núcleo Nativo C++20 (`./avvia_cpp.sh`)
Puedes iniciar el núcleo determinista **C++20** con la interfaz ligera **Dear ImGui Motorsport Pit-Wall** (~0,1 % de CPU en reposo) mediante `./avvia_cpp.sh`:
1. **Detección automática:** Deja vacíos los campos de IP/Puerto en el diálogo de inicio (o utiliza los valores detectados automáticamente) para enlazar la IP LAN/Wi-Fi local de tu PC y el puerto activo del simulador (`0.0.0.0`).
2. **Enrutamiento de salida modular:** Selecciona en el menú desplegable si deseas enviar la telemetría a todas las salidas (**Auto / Todas**), solo al **Web Live Dash**, a un **Dispositivo UDP**, a un **Volante/LED USB HID** o a una **MCU Serie**.

---

## 2. Configuración por Simulador (Linux / Proton)

### Le Mans Ultimate (LMU) y rFactor 2 (rF2) — 100 % Nativo (Sin Plugins)
1. **No se requieren plugins externos:** No copies ningún archivo `.dll` en la carpeta `Plugins/` del juego (evita cierres al iniciar en Proton 9.0 / GE-Proton). El puente lee datos del motor, marchas, energía híbrida (Batería/ERS) y datos IMO/desgaste/presión de las 4 ruedas directamente a través de la memoria nativa del kernel de Linux (`process_vm_readv`) y la API REST local (`5397` / `6397`).
2. En las **Propiedades en Steam**:
   - En **Compatibilidad**, selecciona **`Proton 9.0`** o **`Proton Experimental`** para rF2, y **`GE-Proton`** / **`Proton Experimental`** para LMU.
   - En **Mando**, selecciona **Desactivar Steam Input**.
3. En el menú del juego **Controls -> Force Feedback**, activa **Invert Force Feedback** si usas un volante Thrustmaster.
4. Inicia el juego, abre **OpenSimWheel Hub**, selecciona **LMU** o **RF2** y haz clic en **Iniciar Telemetría** (o **OK**).

### Assetto Corsa Competizione (ACC)
1. Inicia ACC al menos una vez en Steam para inicializar su prefijo Proton (`AppID 805550`).
2. Ejecuta una sola vez **`./scripts/setup_acc_proton.sh`** (o selecciona **ACC** durante la instalación) para configurar el reenvío de memoria compartida dentro del prefijo Proton de ACC (puertos `9000`/`9001`).
3. Inicia ACC, abre **OpenSimWheel Hub**, selecciona **ACC (Assetto Corsa Competizione)** e inicia la telemetría.

### Assetto Corsa (AC)
1. Inicia el juego al menos una vez en Steam para inicializar su prefijo Proton (`AppID 244210`).
2. Ejecuta una sola vez **`./scripts/setup_ac_proton.sh`** (puerto interno `9003`, con liberación automática de `mmap` al volver al menú).
3. Inicia AC, abre **OpenSimWheel Hub**, selecciona **AC (Assetto Corsa)** e inicia la telemetría.

### Assetto Corsa EVO (ACE)
1. Inicia el juego al menos una vez en Steam para inicializar su prefijo Proton (`AppID 3058630`).
2. Ejecuta una sola vez **`./scripts/setup_ace_proton.sh`** (puerto interno `9005`, lector nativo `Local\acevo_pmf_*` con detección automática del limitador de revoluciones real del motor).
3. Inicia ACE, abre **OpenSimWheel Hub**, selecciona **ACE (Assetto Corsa EVO)** e inicia la telemetría.

### RaceRoom Racing Experience (RRRE)
1. Inicia el juego al menos una vez en Steam para inicializar su prefijo Proton (`AppID 211500`).
2. Ejecuta una sola vez **`./scripts/setup_rrre_proton.sh`** (puerto interno `9007`, lector nativo `Local\$R3E`).
3. **Consejos para volantes en Linux:**
   - En **Propiedades de Steam para RaceRoom -> Mando**, selecciona **Desactivar Steam Input** y establece las opciones de lanzamiento en `SDL_JOYSTICK_HIDAPI=1 PROTON_ENABLE_HIDRAW=1 %command%`.
4. Inicia RaceRoom, abre **OpenSimWheel Hub**, selecciona **RRRE (RaceRoom)** e inicia la telemetría.

### Project Motor Racing (PMR)
1. Activa la salida de telemetría UDP en los ajustes de PMR en el puerto **`7576`** (o `5606`).
2. Abre **OpenSimWheel Hub**, selecciona **PMR (Project Motor Racing)** e inicia la telemetría.

---

## 3. Soporte Nativo en Windows 10/11 (Núcleo C++20 + GUI Motorsport)

**OpenSimWheel Hub** funciona de forma nativa en **Windows 10/11** utilizando exactamente el mismo motor C++20 y la interfaz ligera Dear ImGui Pit-Wall (no requiere Python ni Proton):
1. Abre **PowerShell** y ejecuta `install_windows.ps1` (instala automáticamente Git, CMake, Visual Studio Build Tools, compila el motor C++20 e inicia `opensimwheel_hub.exe`).
2. **Memoria Compartida Nativa Directa:** Lee la telemetría directamente desde **LMU, rF2, ACC, AC, ACE, RRRE y PMR** en Windows sin necesidad de plugins externos.
3. Verifica la IP detectada automáticamente de tu PC, introduce la IP/puerto UDP de destino (`20777`) o el puerto serie `COM` en el lanzador (se guarda automáticamente en `config.ini`), selecciona tu simulador y haz clic en **Iniciar Telemetría**.

---

## 4. Auto-Sniffer Inteligente, Configuración Central y Web Live Dash
- **Auto-Sniffer y Autorreparación:** Al iniciar, OpenSimWheel detecta automáticamente la dirección IP LAN/Wi-Fi local de tu PC, escanea la red en busca de volantes con pantalla UDP o tablets compatibles, valida `config.ini` y repara los scripts SHM de Proton si es necesario.
- **Configuración Central (`config.ini` y `osw_bridge.ini`):** Los ajustes de red, preferencias de idioma y puertos de los simuladores (`[SIM_RF2]`, `[SIM_LMU]`, `[SIM_ACC]`, `[SIM_AC]`, `[SIM_ACE]`, `[SIM_RRRE]`, `[SIM_PMR]`) se guardan automáticamente y se pueden ampliar directamente.
- **Web Live Dash (`http://<IP_DE_TU_PC>:8080`):** Muestra LED de cambio, marcha, velocidad, estado de Batería/ERS/KERS, TC, ABS, reparto de frenada, banderas FIA activas, consumo de combustible y temperatura de neumáticos (conmutable entre **MEDIA** e **IMO**).
- **PitWall Timing (`http://<IP_DE_TU_PC>:8080/timing`):** Vista de cronometraje a pantalla completa con posición, vuelta, tiempos actual/último/mejor y los 3 sectores (`S1 / S2 / S3`), optimizada para tablets y smartphones.

---

## 5. Optimización Opcional del Kernel de Linux (Memoria Compartida Proton e IPC)

Durante la instalación en Linux (`./installer.sh`), se te preguntará si deseas aplicar un perfil opcional de memoria compartida del kernel (`/etc/sysctl.d/99-opensimwheel-shm.conf`):
- `kernel.shmmax = 2147483648` y `kernel.shmall = 524288`: garantiza búferes `/dev/shm` suficientes para telemetría a 100Hz.
- `kernel.yama.ptrace_scope = 0`: permite que los puentes de telemetría externos accedan a la memoria compartida expuesta por los procesos Wine/Proton en distribuciones con políticas IPC estrictas (ej. Ubuntu/Debian).

> **Nota:** Si ya usas un kernel optimizado para gaming (ej. CachyOS, Liquorix) o prefieres no modificar `sysctl`, puedes elegir **No** sin problema. Si se activa, `./uninstaller.sh` elimina automáticamente `/etc/sysctl.d/99-opensimwheel-shm.conf`.

---

## Live Delta de 3 Modos y Predicted Lap Continuo (Web Live Dash)

El panel híbrido (`/hybrid`) incorpora un motor **Live Delta a 100Hz** (`DeltaTracker`) diseñado para ofrecer al piloto total claridad en pista:

- **Cambio de Referencia en Tiempo Real:** Toca el recuadro **Delta** superior central (en tablet/iPad) o pulsa la tecla **`D`** en el teclado para alternar entre las 3 referencias simultáneas:
  1. **`VS SESSION BEST` (`1/3`):** Comparación instantánea frente a la mejor vuelta válida de la sesión actual.
  2. **`VS LAST LAP` (`2/3`):** Comparación instantánea frente a la vuelta válida anterior.
  3. **`VS EXTERNAL REF` (`3/3`):** Comparación frente al récord guardado en disco (`references/`) para la combinación actual de circuito y coche, activo desde la primera curva de la Vuelta 1.
- **Estados Explícitos para Vueltas No Calculadas:** En lugar de mostrar un `0.000` confuso, el panel indica claramente por qué el delta está en pausa:
  - `GIRO 1 (REG. REF)`: Primera vuelta en curso, grabando la referencia inicial.
  - `GIRO INVALIDATO`: Recorte de pista detectado; esta vuelta no sobrescribirá el Best Lap.
  - `PIT LANE`: Coche en el carril de boxes.
  - `NESSUN REF CARICATO`: Aún no hay ninguna referencia externa guardada para este circuito/coche.
- **Predicted Lap Continuo:** El tiempo de vuelta previsto (`PREDICTED LAP`) se actualiza cada centésima de segundo. Si una vuelta es invalidada, sigue avanzando en **amarillo** para no perder nunca la referencia de ritmo.
