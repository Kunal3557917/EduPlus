# Arduino Upload Troubleshooting Guide (macOS)

## The Error You Saw:
```text
Error: programmer is not responding
Warning: attempt 1 of 10: not in sync: resp=0x00
...
Error: unable to open port /dev/cu.debug-console for programmer arduino
Failed uploading: uploading error: exit status 1
```

---

## 🎯 The Immediate Fix (10 Seconds)

### Step 1: Change the Port in Arduino IDE
The port `/dev/cu.debug-console` is a **macOS internal system port**, NOT your Arduino board!
1. In Arduino IDE top menu bar, click: **Tools** → **Port**
2. Look at the list and **select your Arduino port instead**:
   - **For Genuine Arduino Uno:**
     Select `/dev/cu.usbmodem14101` (or similar `/dev/cu.usbmodemXXXX`)
   - **For Arduino Uno Clone (CH340 chip):**
     Select `/dev/cu.usbserial-XXXX` or `/dev/cu.wchusbserialXXXX`
3. ⚠️ **NEVER select:**
   - ❌ `/dev/cu.debug-console`
   - ❌ `/dev/cu.Bluetooth-Incoming-Port`
   - ❌ `/dev/tty.*`

4. Click the **Upload** button (`→`) again. It will upload in 3–5 seconds!

---

## ❓ What if your Arduino port is NOT listed in `Tools → Port`?

If you only see `/dev/cu.debug-console` and `/dev/cu.Bluetooth-Incoming-Port` in the menu:

### Fix A: The USB Cable Issue (Most Common!)
- Many thin USB cables are **charge-only** (they lack D+ and D- copper data lines).
- Try another USB cable (the standard blue Arduino USB cable or a known data cable).
- If you are using a Mac with USB-C ports, plug the Arduino into a multi-port adapter/dongle, or try a different USB port.

### Fix B: Install the CH340 Driver for macOS (For Clone Unos)
If your Arduino UNO has a rectangular chip near the USB connector with "CH340G" or "WCH" printed on it:
1. macOS needs the CH340 USB driver to recognize the board.
2. Download the official macOS CH340 driver from:
   `https://www.wch-ic.com/downloads/CH341SER_MAC_ZIP.html`
3. Run the installer and restart your Mac.
4. Plug in the Arduino, and `/dev/cu.usbserial-...` will now appear in **Tools → Port**.

### Fix C: Close Serial Monitor & Web Serial
- Serial ports can only be accessed by **one program at a time**.
- If you opened the **Serial Monitor** in Arduino IDE (magnifying glass in top right), **close it**.
- If you connected in the EduPulse web browser, click **Disconnect Arduino** in the browser before uploading in Arduino IDE.

### Fix D: Check Pins 0 and 1 (RX/TX)
- Make sure **nothing is plugged into Digital Pin 0 (RX) and Digital Pin 1 (TX)** on the Arduino UNO.
- Arduino UNO uses pins 0 and 1 to flash code through the USB programmer. If wires are connected there, the upload will fail with `resp=0x00`.

### Fix E: The Manual Reset Trick
If `avrdude` still says `programmer is not responding`:
1. Click **Upload** in Arduino IDE.
2. The instant the bottom status bar changes from "Compiling sketch..." to **"Uploading..."**, immediately press and release the **red RESET button** on the Arduino board once.
