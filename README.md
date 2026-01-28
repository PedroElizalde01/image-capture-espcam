# ESP32-CAM Servo Synchronized Capture

This project implements **only the acquisition stage** for a 3D reconstruction pipeline. An ESP32-CAM drives a servo on GPIO 13 and provides HTTP endpoints for synchronized capture. A Windows host runs a Python CLI that steps the servo from 0° to 180° (inclusive), captures exactly N fresh JPEG frames, and saves them to `frames/` with deterministic names plus metadata.

## Overview
- ESP32 firmware:
  - Servo control on GPIO 13
  - HTTP endpoints: `/health`, `/servo`, `/jpg`, `/stream`
  - Always starts servo at 0° on boot and at capture session start
- Host Python CLI:
  - Computes evenly spaced angles from 0° to 180°
  - For each step: set angle -> wait settle_ms -> fetch `/jpg` -> save
  - Writes `frames/metadata.json` with capture details

## Wiring Notes
- Servo signal **GPIO 13**
- **Common ground** between ESP32-CAM and servo power
- Use **external 5V** for the servo (do not power servo from the ESP32-CAM 5V pin)
- Signal wire to GPIO 13; V+ to 5V external; GND shared

## Firmware Endpoints
- `GET /health`  
  Returns JSON with IP, uptime, and camera status.

- `GET /servo?angle=0..180`  
  Returns JSON: `{"ok":true,"angle":90}`

- `GET /jpg`  
  Returns a freshly captured JPEG frame (single image).

- `GET /stream`  
  MJPEG preview stream (optional for debug).

### Example Calls
```powershell
Invoke-WebRequest http://ESP_IP/health
Invoke-WebRequest "http://ESP_IP/servo?angle=90"
Invoke-WebRequest http://ESP_IP/jpg -OutFile test.jpg
```

## Windows Setup (PowerShell)
```powershell
cd D:\projects\repo\host
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
```

## Run Capture
```powershell
cd D:\projects\repo
.\scripts\run_capture.ps1 -BaseUrl http://ESP_IP -NumImages 61 -SettleMs 450 -OutDir frames
```

### Expected Output
```
frames/
  frame_0000_angle_000.jpg
  frame_0001_angle_003.jpg
  ...
  frame_0060_angle_180.jpg
  metadata.json
```

## Quickstart (Copy/Paste)
```powershell
cd D:\projects\repo\host
python -m venv .venv
.\.venv\Scripts\Activate.ps1
pip install -r requirements.txt
cd ..
.\scripts\run_capture.ps1 -BaseUrl http://ESP_IP -NumImages 61 -SettleMs 450 -OutDir frames
```

