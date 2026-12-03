# Cough & Loud-Event Detection

An educational IoT + audio-AI prototype built with Streamlit, Arduino Uno and Wokwi.

## What it does

- Live Arduino analog sound-intensity readings from A0.
- Automatic Wokwi RFC2217 bridge connection (`127.0.0.1:4000`).
- Automatic fallback to a physical Arduino USB serial port.
- Live ADC chart, threshold alerts and event history.
- Continuous browser microphone monitoring through WebRTC (after explicit browser permission).
- Manual browser recording and WAV/FLAC upload as fallback.
- Pretrained Audio Spectrogram Transformer (AST) audio classification.
- CSV export of event history.

## Important distinction

The Wokwi circuit uses a potentiometer as a controllable analog sound-level simulator. It does **not** simulate a microphone, sound waves or cough audio. It tests the analog sensor pipeline, threshold logic, serial transport and dashboard. Cough classification requires real audio from a microphone or uploaded audio file.

The analog value is an ADC reading (0–1023), not calibrated dB SPL.

## Requirements

- Windows 10/11, macOS or Linux.
- Python 3.10–3.12 recommended.
- VS Code.
- PlatformIO IDE extension.
- Wokwi Simulator extension and an activated Wokwi license for VS Code simulation.
- Internet access on first AST model run to download model weights.

## Run locally on Windows

Open PowerShell in the cloned project folder.

### 1. Create and activate a virtual environment

```powershell
py -3.12 -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install --upgrade pip
python -m pip install -r requirements.txt
```

If PowerShell blocks activation:

```powershell
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass
.\.venv\Scripts\Activate.ps1
```

### 2. Build the Arduino firmware

The PlatformIO source is already in `src/main.cpp`.

In VS Code, use **PlatformIO: Build**, or run:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\platformio.exe" run
```

The expected output files are:

```text
.pio/build/uno/firmware.hex
.pio/build/uno/firmware.elf
```

`pio run` may also work if the PlatformIO Scripts directory is on PATH.

### 3. Start Wokwi

1. Open the project folder in VS Code.
2. Ensure the Wokwi Simulator and PlatformIO IDE extensions are installed.
3. Confirm `wokwi.toml` points to `.pio/build/uno/firmware.hex` and `.pio/build/uno/firmware.elf`.
4. Open `diagram.json`.
5. Run **Wokwi: Start Simulator** from the Command Palette.
6. Keep the simulator tab visible and running. Wokwi pauses serial output if the simulator tab is hidden.

The simulator exposes the virtual serial port on TCP port 4000 using RFC2217.

### 4. Test the bridge before opening Streamlit (recommended)

With Wokwi running, use a second terminal in the activated virtual environment:

```powershell
python tools\test_wokwi_bridge.py
```

Expected output resembles:

```text
Connecting to Wokwi at 127.0.0.1:4000 ...
Connected. Waiting for serial lines:
millis,analog_value
100,180
200,180
300,420
```

The project uses a PySerial RFC2217 compatibility client that skips serial-parameter renegotiation. The simulated Arduino's UART rate is already set in firmware by `Serial.begin(9600)`. This addresses Wokwi bridge builds that accept TCP/RFC2217 but do not acknowledge PySerial's SET_BAUDRATE / SET_DATASIZE / SET_PARITY / SET_STOPSIZE requests.

### 5. Run Streamlit

```powershell
python -m streamlit run app.py
```

Leave Wokwi running and visible. In the app sidebar, enable **Try Wokwi simulator first**. The dashboard tries the Wokwi bridge first, then scans physical USB serial ports if the bridge is unavailable.

## Laptop microphone monitoring

The Microphone AI page includes a live WebRTC microphone monitor. Click **START** and approve the microphone permission prompt from your browser. The app then buffers audio into short 3-second windows and runs the pretrained Audio Spectrogram Transformer (AST) on each window. It reports the top AudioSet sound class, cough-like class confidence and microphone level in dBFS.

- The browser cannot grant microphone permission automatically; the user must approve it.
- Use `http://localhost:8501` for local development or an HTTPS deployment. Browsers generally block microphone access on insecure non-local origins.
- If permission was denied, use the browser's site settings (lock/tune icon near the address bar) to allow Microphone, then reload the app.
- Keep the Microphone AI page open and the stream started to continue monitoring.
- Live inference is CPU-intensive; the first result may take longer while the model downloads/loads.
- A cough-like prediction is not a medical diagnosis. The generic AudioSet model can miss coughs or produce false positives.
- Audio is processed by the running app for inference; this project does not implement audio recording to disk or remote storage.

Manual browser recording and WAV/FLAC upload remain available as alternatives.

## Graphs

- **Arduino graph:** a time-series line chart with area fill. X-axis is recent samples, Y-axis is ADC input (0–1023), and the dashed horizontal line is the configured loudness threshold.
- **Microphone graph:** a time-series line chart of recent 3-second audio-window levels in dBFS with a loudness threshold line.

## Circuit and thresholds

| Part | Connection |
|---|---|
| Potentiometer VCC | Arduino 5V |
| Potentiometer GND | Arduino GND |
| Potentiometer SIG | Arduino A0 |
| Green LED | D5 |
| Yellow LED | D6 |
| Red LED | D7 |
| Buzzer | D8 and GND |

- 0–349: quiet (green LED)
- 350–699: moderate (yellow LED)
- 700–1023: loud (red LED + buzzer)

Move the potentiometer in Wokwi to change the simulated analog reading.

## Physical Arduino mode

Connect a real Arduino Uno with an analog sound sensor:
- Sensor AO → A0
- Sensor GND → GND
- Sensor VCC → module-rated supply (check the sensor module)

Upload `src/main.cpp` using PlatformIO or `arduino/sound_sensor.ino` using Arduino IDE. Close Arduino IDE Serial Monitor before running Streamlit. Disable **Try Wokwi simulator first** if you want to prioritize the physical USB board.

## Browser microphone permission

The app cannot grant itself access to a laptop microphone. The browser must show a permission prompt after the user clicks **START** in the live microphone component. Each person cloning the repository must grant permission in their own browser.

## GitHub and deployment behavior

This repository contains source code and circuit files; GitHub does not run the project merely because someone visits or clones the repository.

For the local Wokwi integration, each user must:
1. Clone the repository.
2. Install Python dependencies and VS Code extensions.
3. Build the firmware locally.
4. Activate their own Wokwi extension license.
5. Start the Wokwi simulator on their own computer.
6. Run Streamlit locally.

The address `127.0.0.1:4000` is local to the computer running Wokwi and Streamlit. A hosted Streamlit Cloud app cannot connect to a visitor's local Wokwi simulator. For a public hosted demo, the architecture must be changed to use a network-accessible broker/service (for example MQTT) and an internet-connected simulated or physical board.

## Troubleshooting

- **Port 4000 test fails:** start the Wokwi simulation and keep its simulator tab visible.
- **TCP works but serial parameter negotiation fails:** use this project's compatibility client; do not use plain `serial_for_url()` for the Wokwi bridge.
- **Bridge connects but no data:** inspect Wokwi Serial Monitor; confirm the firmware prints `millis,analog_value` at 9600 baud.
- **Port 4000 already in use:** close other Wokwi sessions or change `rfc2217ServerPort` and the URL in both `app.py` and `tools/test_wokwi_bridge.py`.
- **Physical Arduino not detected:** check Device Manager for its COM port and close other serial monitors.
- **AST first run is slow:** pretrained weights download on first classification and require internet access.

## Safety and scope

This is an educational prototype, not a medical diagnostic device. The analog sensor detects intensity changes only; it cannot identify coughs. Audio model predictions may be wrong and require human verification.
#   C o u g h - a n d - l o u d - e v e n t - d e t e c t o r  
 