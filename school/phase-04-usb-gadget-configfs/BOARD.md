# Phase 4 — USB-C Gadget Engineering (`configfs`, NCM Shell, FunctionFS, HID, Storage) (BOARD)

> **Status:** Not Started (`0/14`) · **Current Lab:** Lab 4.1 (`usb_ncm.c` -> `ping 10.0.0.1`!) ·
> **Updated:** 2026-12-29
> **CRITICAL SAFETY:** Broken physical Volume Up/Down keys -> **STRICTLY `fastboot boot` (RAM-only)!**
> **NEVER** run `fastboot flash boot` or `fastboot flash recovery`!

---

## Phase 4 Roadmap (8 Labs + `4.B` + `4.C` = 14 Checkboxes)

| Step | What You'll Build / Prove |
|---|---|
| **4.B** | Zoom out: `UART`/`I2C`/`SPI`/`PCIe`/`USB` buses + Unix `TTY`/`PTY` line disciplines |
| **Lab 4.1** | Live **USB CDC-NCM** Ethernet (`a600000.dwc3`) -> **`ping 10.0.0.1`** from Arch laptop! |
| **Lab 4.2** | Pure-C TCP remote shell **`sweetsh`** (upload & run ARM64 binaries in RAM in `< 1s`!) |
| **Lab 4.3** | Live HTTP/1.1 kernel telemetry dashboard (port `8080`, zero libraries!) **`[sweetos repo]`** |
| **Lab 4.4** | Cross-compile static `musl` + `BusyBox` (optional `dropbear` SSH) |
| **Lab 4.5** | Composite USB gadget: NCM + HID Keyboard/Mouse (`F_HID`, `/dev/hidg0`) |
| **Lab 4.6** | Virtual USB flash drive (`F_MASS_STORAGE`) + incoherency failure mode |
| **Lab 4.7** | Miniature `adbd` over FunctionFS (`F_FS`) `[ADVANCED]` |
| **Lab 4.8** | Bonus gadgets (`F_MIDI`, `F_UAC2`, `F_UVC`) `[OPTIONAL]` |
| **4.C** | *(BSP Career Drill)* Reading datasheet register maps (RO/RW/W1C/RMW) + `I2C`/`SPI`/`UART` |

---

## Big Picture — Turning Your USB-C Cable Into an Ethernet Cable (Zero Android!)

In **Phase 3**, our ~3 KiB SweetOS PID 1 could only talk back by blinking SOS on the camera torch
because `PM6150` wiped `ramoops` on reset. In **Phase 4**, we give SweetOS a **real high-speed
network link straight over the USB-C cable already plugged into your Arch laptop**:

```text
  [ Arch Laptop (USB Host) ]  <==== USB-C cable ====>  [ sweetin (a600000.dwc3 Gadget) ]
     cdc_ncm driver                                      SweetOS pure-C PID 1!
     10.0.0.2/24                                         1. mount configfs -> /sys/kernel/config
         |                                               2. mkdir/write/symlink usb_gadget/sweetos
         +------------ ping / nc / curl ---------------->3. write "a600000.dwc3" -> UDC!
                                                         4. ioctl SIOCSIFADDR -> usb0 = 10.0.0.1/24
```

*Why **CDC-NCM** instead of USB Serial (`ACM`)?*
Because in `sweetin`'s prebuilt `4.14` config, `CONFIG_USB_CONFIGFS_ACM=n`, while
**`CONFIG_USB_CONFIGFS_NCM=y`** — standard USB-IF Ethernet-over-USB, natively supported by Arch
Linux's `cdc_ncm` driver with **zero extra host drivers**!

---

## Current Experiment — Lab 4.1 (`usb_ncm.c` -> `ping 10.0.0.1`) `[SAFE-RAM]`

### (a) How Linux `configfs` Lets You Invent a USB Device With `mkdir` + `write` + `symlink`!
Mounting `configfs` at `/sys/kernel/config` exposes a virtual folder where **creating files
builds real USB descriptors in kernel RAM**:
```text
  /sys/kernel/config/usb_gadget/sweetos/
    |-- idVendor  ("0x1d6b" — Linux Foundation test VID)
    |-- idProduct ("0x0104" — Multifunction Composite Gadget)
    |-- bcdDevice ("0x0100")  /  bcdUSB ("0x0200")
    |-- strings/0x409/{serialnumber, manufacturer, product}
    |-- functions/ncm.usb0/{dev_addr, host_addr}
    |-- configs/c.1/{MaxPower="250", strings/0x409/configuration="NCM"}
    |-- configs/c.1/ncm.usb0  ->  ../../functions/ncm.usb0   (symlink binds function to config!)
    +-- UDC  ("a600000.dwc3")  <-- writing this IMMEDIATELY enumerates on Arch laptop!
```
Once `usb0` appears, pure-C socket `ioctl()`s (`SIOCSIFFLAGS`, `SIOCSIFADDR`, `SIOCSIFNETMASK`)
bring `usb0` up at **`10.0.0.1/24`** — without needing `ip` or `ifconfig`!

### (b) Prediction Box `[PENDING]`
1. On `sweetin`, **before** PID 1 writes `"a600000.dwc3"` into `UDC`, does your Arch laptop see
   any USB device or network interface at all?
2. Why do `dev_addr` (`02:11:22:33:44:55`) and `host_addr` (`02:11:22:33:44:56`) start with **`02`**
   (binary `0000_0010`) instead of `00` or `01`?
3. When we plug `devscan --apply` into SweetOS PID 1 alongside `usb_ncm`, why should we still keep
   a tiny torch blink ("heartbeat") while bringing up `usb0`?

---

## Live Discoveries & Gotchas
*(Will record our very first `ping 10.0.0.1` RTT right here!)*

## Q&A (Confusions Cleared Up)
*(Will grow as questions come up!)*

## Key Takeaways (Updated as Phase 4 Progresses)
*(Will distill each lab's proof right here!)*
