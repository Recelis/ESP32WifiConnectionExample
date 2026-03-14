# ESP32 WiFi Provisioning Portal

A user-friendly WiFi provisioning system for ESP32 that creates a captive portal allowing users to configure WiFi credentials through a web interface.

## Features

- **Access Point Mode**: Creates a WiFi hotspot for initial configuration
- **Web-Based Setup**: Beautiful, responsive web interface for entering WiFi credentials
- **Network Scanning**: Displays available WiFi networks with signal strength indicators
- **Persistent Storage**: Saves WiFi credentials to flash memory using Preferences library
- **Auto-Reconnect**: Automatically connects to saved network on boot
- **Dual Mode**: Runs as both Access Point and Station simultaneously

## Getting Started

### Hardware Requirements

- ESP32 development board
- USB cable for programming

### Software Requirements

- [PlatformIO](https://platformio.org/) (VS Code extension recommended)
- Or Arduino IDE with ESP32 board support

### Installation

1. Clone or download this repository
2. Open the project in PlatformIO
3. Build and upload to your ESP32:
   ```bash
   pio run -t upload
   ```
4. Open Serial Monitor (115200 baud):
   ```bash
   pio device monitor
   ```

## Usage

### Initial Setup

1. Power on the ESP32
2. Connect to the WiFi network:
   - **SSID**: `ESP32-Setup`
   - **Password**: `12345678`
3. Open a browser and navigate to `http://192.168.4.1`
4. Select your WiFi network from the list or enter the SSID manually
5. Enter the WiFi password and click "Connect to WiFi"
6. Upon successful connection, the ESP32's IP address will be displayed

### After Configuration

- Credentials are stored in non-volatile flash memory
- On subsequent boots, the ESP32 automatically connects to the saved network
- The Access Point remains active for reconfiguration if needed

## Default Access Point Credentials

| Setting | Value |
|---------|-------|
| SSID | `ESP32-Setup` |
| Password | `12345678` |
| IP Address | `192.168.4.1` |

## Project Structure

```
├── platformio.ini      # PlatformIO configuration
├── README.md           # This file
└── src/
    └── main.cpp        # Main application code
```

## Customization

### Change AP Credentials

Edit these lines in `main.cpp`:
```cpp
const char* ap_ssid = "ESP32-Setup";
const char* ap_password = "12345678";
```

### Add Your Application Code

Add your main application logic in the `loop()` function:
```cpp
void loop() {
    server.handleClient();
    // Your code here
}
```

## Libraries Used

All libraries are included in the ESP32 Arduino framework:
- `WiFi.h` - WiFi connectivity
- `WebServer.h` - HTTP web server
- `Preferences.h` - Non-volatile storage

## License

MIT License - Feel free to use and modify for your projects.
