# RemotePad

RemotePad lets you use a phone as a wireless mouse, keyboard, and screen viewer for a Windows PC. Open its control page in your phone's browser; no phone app is required.

## Choose a connection mode

| Mode | What you need | How it connects |
| --- | --- | --- |
| **Direct Wi-Fi** (recommended) | PC and phone on the same private Wi-Fi network | Phone connects directly to the Windows receiver. No ESP32 is used. |
| **ESP32 USB serial** | ESP32 DevKit, USB data cable, and phone | Phone connects to the ESP32's Wi-Fi; ESP32 connects to the Windows receiver over USB. |

Both modes use the same control page and support the bilingual interface. Tap **Türkçe** or **English** to switch languages. The selection is saved in your browser.

**Important:** In ESP32 mode, uploading the sketch only starts the ESP32's Wi-Fi page. You must also start the Windows receiver on the PC and select the ESP32's COM port. If either part is missing, the page can say **Waiting for Windows**.

## Features

- Mouse movement, clicks, drag lock, and vertical or horizontal scrolling
- On-screen keyboard, shortcuts, window controls, and macros
- Optional clipboard and PC status panel
- On-demand screen preview with adjustable quality
- Light and dark themes
- Unicode text input, including Turkish characters

## Requirements

- Windows 10 or 11
- Python 3.10 or later
- A phone with a recent browser
- For Direct Wi-Fi: a private Wi-Fi network shared by the PC and phone
- For ESP32 USB serial: an ESP32 DevKit and a USB cable that supports data
- For ESP32 setup: Arduino IDE

## 1. Install the Windows receiver

1. Download the repository ZIP from GitHub and extract it. Keep the extracted folder structure intact.
2. Open the `remotepad` folder.
3. Double-click `install.bat` and wait for it to finish. This creates a `.venv` folder and installs the required Python packages.

If Windows asks about Python or the firewall, allow the receiver on **private networks only**. Keep the receiver window open while using RemotePad.

## 2. Start RemotePad

### Option A: Direct Wi-Fi

Use this option if your PC and phone are connected to the same home Wi-Fi network. You do not need to upload an Arduino sketch for this mode.

1. On the PC, open Command Prompt or PowerShell and run `ipconfig`.
2. Find the active Wi-Fi adapter and note its **IPv4 Address**, such as `192.168.1.20`.
3. Double-click `start_direct.bat` on the PC. Enter the IPv4 address when prompted. Leave the receiver window open.
4. If Windows Firewall asks, allow access on private networks.
5. On your phone, open the **full URL printed in the receiver window**. Do not type only the PC's IP address. Keep the URL private because it contains an access token.
6. Confirm the page says **Windows connected**. Tap **Start screen preview** to view the PC screen.

Guest Wi-Fi networks and VPNs can block communication between devices. If the phone cannot connect, check that both devices are on the same regular Wi-Fi network.

You can also start this mode from PowerShell in the project folder:

```powershell
\.venv\Scripts\python.exe Windows\remote_pad.py --lan-host 192.168.1.20 --screen
```

Replace `192.168.1.20` with the PC's IPv4 address, then open the full URL printed in the terminal.

### Option B: ESP32 USB serial

Use this option if you want the ESP32 to host the phone's control page. Complete every step in order: the phone page comes from the ESP32, while mouse and keyboard commands reach the PC through the Windows receiver.

1. Install Arduino IDE if it is not already installed. Add Espressif's ESP32 board support through Arduino IDE's Boards Manager.
2. Connect the ESP32 to the PC with a USB **data** cable. In Arduino IDE, select **ESP32 Dev Module** and the COM port for the connected ESP32.
3. Open `ESP32/RemotePad/RemotePad.ino`. Keep `web_page.h` in that exact same folder; both files are needed to compile the sketch.
4. In the sketch, change `AP_PASSWORD` to your own Wi-Fi password with at least eight characters.
5. Click **Upload** in Arduino IDE. Wait until the IDE reports **Done uploading**. This uploads the `.ino` firmware to the ESP32.
6. Close Arduino Serial Monitor. Keep the ESP32 connected to the PC over USB.
7. On the PC, double-click `start_esp32.bat` and enter the ESP32's COM port. **This starts the Windows receiver; the firmware upload in step 5 does not start it.** Leave this window open.
8. On your phone, connect to the Wi-Fi network named `RemotePad` using the password from step 4.
9. Open `http://192.168.4.1` in your phone's browser. The page should change from **Waiting for Windows** to **Windows connected**.

If your board is listed under a different name in Arduino IDE, select the matching ESP32 board. The USB cable must support data, not just charging. If the page still says **Waiting for Windows**, check that `start_esp32.bat` is still running, that you entered the correct COM port, and that Arduino Serial Monitor is closed.

## Using the controls

- Use the large touch area to move the mouse. Tap the click buttons for mouse clicks.
- Enable **drag lock** to hold the left mouse button while moving; disable it when finished.
- Scroll with two fingers or press and hold a scroll button.
- Open the keyboard, shortcuts, and window controls from the page.
- Start screen preview only when needed. Lower image quality can help on a slow Wi-Fi connection.
- Press **Ctrl+C** in the Windows receiver window to stop RemotePad. This also releases a held drag.

## Troubleshooting

### The page says “Waiting for Windows”

The phone has opened the page, but the Windows receiver has not connected yet. **Uploading `RemotePad.ino` is not enough.** In ESP32 mode, also run `start_esp32.bat`, enter the ESP32 COM port, and leave the receiver window open. In Direct Wi-Fi mode, run `start_direct.bat` on the PC and open the full URL it prints on the phone.

### The phone cannot open the page

- For Direct Wi-Fi, connect the PC and phone to the same non-guest network.
- For ESP32 mode, connect the phone to the `RemotePad` network and use `http://192.168.4.1`.
- Allow the receiver through Windows Firewall on private networks.

### The COM port is missing or busy

Close Arduino Serial Monitor and any other program using the ESP32. Check the port in Windows Device Manager and enter that COM number in `start_esp32.bat`.

### Screen preview is slow or blank

Start the receiver with the `--screen` option (the included `.bat` files already do this). Select **Economy** quality and move closer to the Wi-Fi access point. In ESP32 mode, screen preview travels over USB serial unless Wi-Fi streaming is configured in the sketch.

## Custom app shortcuts

`Windows/apps.json` is an example. To add your own apps, create `Windows/apps.local.json` and put the full `.exe` path there:

```json
{
  "APP1": "C:\\Program Files\\Example\\example.exe"
}
```

Then add an **App 1** shortcut on the control page. Use keys `APP1` through `APP8`. The local settings file is ignored by Git; do not publish personal paths or passwords.

## Privacy

RemotePad is intended for a trusted private network. The page and screen frames use HTTP and are not encrypted. Direct Wi-Fi mode uses a random access token for each session; keep the printed URL private. Do not expose RemotePad to the public internet or forward its ports.

Screen preview is available only when the receiver is started with `--screen` and you start the preview from the page. Frames are kept in memory.

## Project files

- `Windows/remote_pad.py` — Windows input receiver and serial mode
- `Windows/lan_mode.py` — direct Wi-Fi receiver
- `Windows/remote_page.html` — phone control page for Direct Wi-Fi
- `ESP32/RemotePad/RemotePad.ino` — ESP32 firmware
- `ESP32/RemotePad/web_page.h` — phone control page served by the ESP32
- `install.bat`, `start_direct.bat`, `start_esp32.bat` — Windows setup and launch scripts

## License

RemotePad is released under the MIT License. See [LICENSE](LICENSE).
