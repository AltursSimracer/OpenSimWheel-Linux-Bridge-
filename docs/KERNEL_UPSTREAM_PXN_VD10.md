# PXN VD10 Direct Drive & GT ONE Steering Wheel — Linux Kernel & `hid-universal-pidff` Technical Documentation

## 1. Test Environment & Hardware Identification
- **Kernel:** `Linux 7.3.7-2-cachyos #1 SMP PREEMPT_DYNAMIC x86_64`
- **Wheelbase:** `PXN VD10` (`VID: 0x36e6`, `PID: 0x4003`)
- **Companion Button Box:** `PXN-CB1` (`VID: 0x36e6`, `PID: 0x8001`)
- **Kernel Driver Bound:** `hid-universal-pidff` (via `usbhid`)

### USB HID Interface Layout (`0003:36E6:4003`)
The wheelbase exposes 3 USB HID interfaces (`bInterfaceClass = 0x03`):
- **Interface 00 (`input0`):** Primary PID Force Feedback device + Steering axis & wheel buttons (`EV_FF` supported).
- **Interface 01 (`input1`):** Base mode & keep-alive control channel (63-byte OUT reports).
- **Interface 02 (`input2`):** Steering wheel telemetry & RGB LEDs channel for `PXN GT ONE` rim (64-byte OUT reports).

---

## 2. Force Feedback (`hid-universal-pidff`) Behavior Notes
1. **Primary Constant Force (`FF_CONSTANT`):** Works natively and smoothly out of the box via `hid-universal-pidff`.
2. **Conditional Effects (`FF_DAMPER`, `FF_FRICTION`, `FF_INERTIA`):**
   - Uploading continuous USB PID conditional effects (`FF_DAMPER` / `FF_FRICTION` / `FF_INERTIA`) on top of game telemetry introduces perceptible stepping/graininess during heavy braking and low-speed center oscillations on this wheelbase.
   - Pure `FF_CONSTANT` without host-injected USB PID conditional effects yields clean, linear 10 Nm torque delivery.
3. **USB Bus Reset Avoidance:**
   - Sending the base initialization/mode-switch report (`0x01 0xFD 0x0B`) periodically during gameplay triggers brief USB HID re-synchronization drops on the wheelbase (interrupting FFB torque for ~20–30 ms).
   - `0x01 0xFD 0x0B` must only be sent **once** at device open; periodic keep-alive must use only `0x01 0x81 0x02` (every 2000 ms).

---

## 3. Reverse-Engineered `PXN GT ONE` Rim HID Protocol (`input2` / `input1`)

### A. Initial Handshake (Once at Open)
1. **Base Control (`input1`, 63-byte report):**
   - `0x01 0xFD 0x0B` (zero-padded to 63 bytes) — enable telemetry/LED mode
   - Wait 25 ms
   - `0x01 0x81 0x02` (zero-padded to 63 bytes) — keep-alive heartbeat
2. **Rim LED Controller Unlock (`input2`, 64-byte report):**
   - `0xD2 0x01` (20 ms delay)
   - `0xD2 0x02 0x01` (20 ms delay)
   - `0xD0 0x03` (20 ms delay)

### B. Periodic Keep-Alive (Every 2000 ms)
- **Base Control (`input1`, 63-byte report):** `0x01 0x81 0x02` (do **not** resend `0x01 0xFD 0x0B` or `0xD2`/`0xD0`).

### C. 15-LED RPM Bar (`input2`, 64-byte report)
- Header: `buf[0] = 0xD1`, `buf[1] = 0x00` (start index), `buf[2] = 0x0F` (15 LEDs), `buf[3] = 0x01` (RPM bar target)
- Payload: `buf[4 + i*3 .. 6 + i*3]` = `R, G, B` (`0x00..0xFF`) for `i = 0..14`.

### D. 18 RGB Backlit Rim Buttons (`input2`, two 64-byte reports)
- **Bank 1 (Buttons 0..11):** `buf[0] = 0xD1`, `buf[1] = 0x00`, `buf[2] = 0x0C`, `buf[3] = 0x11`, followed by 12× `(R, G, B)` triplets at `buf[4..39]`.
- **Bank 2 (Buttons 12..17):** `buf[0] = 0xD1`, `buf[1] = 0x0C`, `buf[2] = 0x06`, `buf[3] = 0x11`, followed by 6× `(R, G, B)` triplets at `buf[4..21]`.

### E. Clean Shutdown (LED Off)
- Send zeroed RGB payloads on `0xD1 0x00 0x0F 0x01`, `0xD1 0x00 0x0C 0x11`, and `0xD1 0x0C 0x06 0x11` before closing `hidraw` handles so the rim LEDs turn off immediately without waiting for hardware timeout.

---

## 4. Ready-to-Send Upstream RFC / Report (`linux-input@vger.kernel.org`)

```text
Subject: [REPORT/DOCS] PXN VD10 Direct Drive (36e6:4003) & GT ONE rim HID/PIDFF findings on Linux 7.3

Hi linux-input / hid-universal-pidff maintainers,

We have been testing the PXN VD10 Direct Drive wheelbase (VID 0x36e6, PID 0x4003)
and PXN-CB1 button box (VID 0x36e6, PID 0x8001) on Linux 7.3.7 with hid-universal-pidff.

Key findings:
1. Force Feedback (input0):
   - hid-universal-pidff binds cleanly and drives FF_CONSTANT smoothly at full resolution.
   - Host-driven USB PID conditional effects (FF_DAMPER / FF_FRICTION / FF_INERTIA)
     cause noticeable torque stepping on this firmware; pure FF_CONSTANT is recommended.

2. Rim Telemetry & RGB LEDs (input1 / input2):
   - input1 (63-byte report) accepts 0x01 0xFD 0x0B once at init and 0x01 0x81 0x02
     every 2000 ms as keep-alive (re-sending 0x01 0xFD 0x0B mid-session causes brief
     FFB dropouts).
   - input2 (64-byte report) unlocks the GT ONE 15-LED RPM bar and 18 RGB buttons via
     0xD2 0x01 / 0xD2 0x02 0x01 / 0xD0 0x03, addressed via 0xD1 reports.

Full byte-level protocol documentation and udev rules are maintained in:
OpenSimWheel Linux Bridge (docs/KERNEL_UPSTREAM_PXN_VD10.md).

Best regards,
Alex
```
