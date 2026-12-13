# Stacky AVR Bare-Metal Examples

Bare-metal C++11 firmware examples for AVR microcontrollers (default: **ATmega328P @ 16 MHz**) built directly against `avr-libc` and hardware registers without the Arduino SDK.

---

## Prerequisites

### Option 1: Native Linux (Ubuntu / Debian / Fedora)

1. **Install the AVR toolchain, `make`, and `avrdude`:**

   * **Ubuntu / Debian:**
     ```bash
     sudo apt update
     sudo apt install gcc-avr binutils-avr avr-libc avrdude make
     ```
   * **Fedora:**
     ```bash
     sudo dnf install avr-gcc-c++ avr-binutils avr-libc avrdude make
     ```

2. **Grant serial port permissions** (avoids running `make flash` with `sudo`):
   ```bash
   sudo usermod -aG dialout $USER
   ```
   Log out and log back in (or reboot) for the group change to take effect.

3. **Connect your board or USB-to-Serial adapter** (e.g., FT232, CH340, or Arduino Uno/Nano) and verify its device node:
   ```bash
   ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null
   ```

---

### Option 2: Windows via WSL 2 (Ubuntu / Debian)

1. **Inside WSL**, install the AVR toolchain, `make`, and `avrdude`:
   ```bash
   sudo apt update
   sudo apt install gcc-avr binutils-avr avr-libc avrdude make
   sudo usermod -aG dialout $USER
   ```
   Restart WSL from **Windows PowerShell** so the `dialout` group membership takes effect:
   ```powershell
   wsl --shutdown
   ```

2. **On Windows**, install **`usbipd-win`** to pass USB serial adapters into WSL 2. Open **PowerShell as Administrator** and run:
   ```powershell
   winget install --interactive --exact dorssel.usbipd-win
   ```

3. **Map the USB serial port into WSL** (run in **Windows PowerShell as Administrator**):
   1. List connected USB devices and find the `BUSID` of your USB-to-Serial adapter or Arduino (e.g., `1-4`):
      ```powershell
      usbipd list
      ```
   2. Bind the device (required once per physical USB port/device):
      ```powershell
      usbipd bind --busid 1-4
      ```
   3. Attach the device to WSL (repeat after unplugging or rebooting):
      ```powershell
      usbipd attach --wsl --busid 1-4
      ```

4. **Verify inside WSL** that the serial device is mounted:
   ```bash
   ls /dev/ttyUSB* /dev/ttyACM* 2>/dev/null
   ```
   *(FT232 and CH340 adapters typically appear as `/dev/ttyUSB0`; native USB boards like Arduino Uno R3/Mega appear as `/dev/ttyACM0`).*

---

## Building and Flashing

Navigate to the `examples/` directory before running `make`.

### 1. View Available Commands
Running `make` with no arguments displays usage instructions:
```bash
make
```

### 2. Compile an Example
Compile any `example<N>.cpp` file (e.g., `example1.cpp`) into `../build/firmware.hex` and display Flash/SRAM usage:
```bash
make example1
```
*(This automatically cleans previous artifacts, compiles `example1.cpp`, generates `../build/firmware.hex`, and prints the memory footprint via `avr-size`).*

### 3. Flash to the Microcontroller
Upload the compiled `../build/firmware.hex` to the target MCU:
```bash
make flash
```

### 4. Clean Build Artifacts
Remove compiled `.o`, `.elf`, and `.hex` files from `../build`:
```bash
make clean
```

---

## Overriding Target Configuration

Default settings in the `Makefile`:
* `MCU = atmega328p`
* `F_CPU = 16000000UL`
* `PORT = /dev/ttyUSB0`
* `BAUD = 115200`

You can override any parameter directly on the command line:

* **Arduino Pro Mini (5V, 16 MHz)** — uses `57600` baud bootloader:
  ```bash
  make flash PORT=/dev/ttyUSB0 BAUD=57600
  ```
* **Arduino Pro Mini (3.3V, 8 MHz):**
  ```bash
  make example1 F_CPU=8000000UL
  make flash PORT=/dev/ttyUSB0 BAUD=57600
  ```
* **Arduino Uno / Mega (`ttyACM0`):**
  ```bash
  make flash PORT=/dev/ttyACM0 BAUD=115200
  ```
* **Arduino Mega 2560 (`atmega2560`):**
  ```bash
  make example1 MCU=atmega2560
  make flash MCU=atmega2560 PORT=/dev/ttyACM0
  ```

---

## Troubleshooting

* **`avrdude: stk500_recv(): programmer is not responding` / `not in sync: resp=0x00`:**
  * **Wrong baud rate:** Switch `BAUD=57600` (Pro Mini / older Nano) vs. `BAUD=115200` (Uno / newer Nano).
  * **TX/RX swapped:** Ensure adapter `TXD` connects to MCU `RXD (PD0)` and adapter `RXD` connects to MCU `TXD (PD1)`.
  * **Auto-reset (`DTR`):** Ensure the adapter's `DTR` pin connects to MCU `RESET` through a `100 nF (0.1 µF)` capacitor. If `DTR` is not wired, hold the board's **Reset** button and release it the moment `avrdude` starts syncing.
* **`Permission denied` on `/dev/ttyUSB0`:**
  * Confirm your user is in the `dialout` group (`groups $USER`) and restart your login session (or run `wsl --shutdown` on Windows).
* **USB device disappears in WSL after board reset:**
  * Some USB-to-Serial bridges momentarily re-enumerate on reset. Re-run `usbipd attach --wsl --busid <BUSID>` in PowerShell (or add `--auto-attach` when attaching: `usbipd attach --wsl --auto-attach --busid <BUSID>`).

---

## Hardware Schematic

The following schematic shows an **Arduino Pro Mini (5 V, 16 MHz)** powered from a USB socket. Eight LEDs are connected to digital pins **D0–D7**, each through its own **200 Ω current-limiting resistor**. The LED cathodes share the common ground with the Pro Mini.

![Arduino Pro Mini with eight LEDs](schematic.svg)

> **Note:** D0 and D1 are also the UART RX/TX pins. The USB socket in this schematic provides power only; its D+ and D− data lines are not connected. Check the ATmega328P I/O and aggregate current limits when driving multiple LEDs simultaneously.
