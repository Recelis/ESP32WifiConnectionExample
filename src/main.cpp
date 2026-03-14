/*
 * ESP32 WiFi Provisioning Portal
 * 
 * This sketch creates an access point with a web server that allows
 * users to input WiFi credentials. Once configured, the ESP32 will
 * connect to the specified WiFi network.
 * 
 * Default AP Credentials:
 * SSID: ESP32-Setup
 * Password: 12345678
 * 
 * Connect to the AP and navigate to 192.168.4.1 to configure WiFi.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// Access Point credentials
const char* ap_ssid = "ESP32-Setup";
const char* ap_password = "12345678";

// Web server on port 80
WebServer server(80);

// Preferences for storing WiFi credentials
Preferences preferences;

// Status variables
bool wifiConnected = false;
String savedSSID = "";
String savedPassword = "";

// HTML page for WiFi configuration
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 WiFi Setup</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 0;
            padding: 20px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
        }
        .container {
            max-width: 400px;
            margin: 0 auto;
            background: white;
            padding: 30px;
            border-radius: 10px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.3);
        }
        h1 {
            color: #333;
            text-align: center;
            margin-bottom: 30px;
        }
        .form-group {
            margin-bottom: 20px;
        }
        label {
            display: block;
            margin-bottom: 8px;
            color: #555;
            font-weight: bold;
        }
        input[type="text"], input[type="password"] {
            width: 100%;
            padding: 12px;
            border: 2px solid #ddd;
            border-radius: 5px;
            font-size: 16px;
            box-sizing: border-box;
            transition: border-color 0.3s;
        }
        input[type="text"]:focus, input[type="password"]:focus {
            border-color: #667eea;
            outline: none;
        }
        button {
            width: 100%;
            padding: 15px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            border: none;
            border-radius: 5px;
            font-size: 18px;
            cursor: pointer;
            transition: transform 0.2s, box-shadow 0.2s;
        }
        button:hover {
            transform: translateY(-2px);
            box-shadow: 0 5px 20px rgba(102, 126, 234, 0.4);
        }
        .status {
            text-align: center;
            padding: 15px;
            border-radius: 5px;
            margin-bottom: 20px;
        }
        .status.connected {
            background: #d4edda;
            color: #155724;
        }
        .status.disconnected {
            background: #f8d7da;
            color: #721c24;
        }
        .networks {
            margin-bottom: 20px;
        }
        .network-item {
            padding: 10px;
            background: #f8f9fa;
            margin: 5px 0;
            border-radius: 5px;
            cursor: pointer;
            transition: background 0.2s;
        }
        .network-item:hover {
            background: #e9ecef;
        }
        .signal {
            float: right;
            color: #666;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>🔧 ESP32 WiFi Setup</h1>
        <div class="status %STATUS_CLASS%">
            %STATUS_MESSAGE%
        </div>
        <div class="networks">
            <label>Available Networks:</label>
            %NETWORK_LIST%
        </div>
        <form action="/connect" method="POST">
            <div class="form-group">
                <label for="ssid">WiFi Network Name (SSID):</label>
                <input type="text" id="ssid" name="ssid" placeholder="Enter WiFi name" required>
            </div>
            <div class="form-group">
                <label for="password">WiFi Password:</label>
                <input type="password" id="password" name="password" placeholder="Enter WiFi password">
            </div>
            <button type="submit">Connect to WiFi</button>
        </form>
    </div>
    <script>
        // Click on network to fill SSID
        document.querySelectorAll('.network-item').forEach(item => {
            item.addEventListener('click', function() {
                document.getElementById('ssid').value = this.getAttribute('data-ssid');
            });
        });
    </script>
</body>
</html>
)rawliteral";

// Success page HTML
const char* successPage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>Connected!</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 0;
            padding: 20px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
        }
        .container {
            max-width: 400px;
            margin: 0 auto;
            background: white;
            padding: 30px;
            border-radius: 10px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.3);
            text-align: center;
        }
        h1 { color: #28a745; }
        p { color: #555; line-height: 1.6; }
        .ip { font-size: 24px; color: #667eea; font-weight: bold; }
    </style>
</head>
<body>
    <div class="container">
        <h1>✅ Connected!</h1>
        <p>Successfully connected to WiFi network.</p>
        <p>ESP32 IP Address:</p>
        <p class="ip">%IP_ADDRESS%</p>
        <p>The access point will remain active for 30 seconds, then the ESP32 will restart in station mode only.</p>
    </div>
</body>
</html>
)rawliteral";

// Failure page HTML
const char* failurePage = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <meta http-equiv="refresh" content="3;url=/">
    <title>Connection Failed</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            margin: 0;
            padding: 20px;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            min-height: 100vh;
        }
        .container {
            max-width: 400px;
            margin: 0 auto;
            background: white;
            padding: 30px;
            border-radius: 10px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.3);
            text-align: center;
        }
        h1 { color: #dc3545; }
        p { color: #555; }
    </style>
</head>
<body>
    <div class="container">
        <h1>❌ Connection Failed</h1>
        <p>Could not connect to the WiFi network.</p>
        <p>Please check your credentials and try again.</p>
        <p>Redirecting back...</p>
    </div>
</body>
</html>
)rawliteral";

// Scan for available WiFi networks
String scanNetworks() {
    String networkList = "";
    int n = WiFi.scanNetworks();
    
    if (n == 0) {
        networkList = "<p>No networks found</p>";
    } else {
        for (int i = 0; i < n; ++i) {
            int rssi = WiFi.RSSI(i);
            String signalStrength;
            if (rssi > -50) signalStrength = "████";
            else if (rssi > -60) signalStrength = "███░";
            else if (rssi > -70) signalStrength = "██░░";
            else signalStrength = "█░░░";
            
            networkList += "<div class='network-item' data-ssid='" + WiFi.SSID(i) + "'>";
            networkList += WiFi.SSID(i);
            networkList += "<span class='signal'>" + signalStrength + " (" + String(rssi) + " dBm)</span>";
            networkList += "</div>";
        }
    }
    WiFi.scanDelete();
    return networkList;
}

// Handle root page
void handleRoot() {
    String page = String(htmlPage);
    
    // Update status
    if (wifiConnected) {
        page.replace("%STATUS_CLASS%", "connected");
        page.replace("%STATUS_MESSAGE%", "Connected to: " + savedSSID + "<br>IP: " + WiFi.localIP().toString());
    } else {
        page.replace("%STATUS_CLASS%", "disconnected");
        page.replace("%STATUS_MESSAGE%", "Not connected to any WiFi network");
    }
    
    // Scan and list networks
    page.replace("%NETWORK_LIST%", scanNetworks());
    
    server.send(200, "text/html", page);
}

// Handle WiFi connection request
void handleConnect() {
    String ssid = server.arg("ssid");
    String password = server.arg("password");
    
    Serial.println("Attempting to connect to: " + ssid);
    
    // Attempt to connect
    WiFi.begin(ssid.c_str(), password.c_str());
    
    // Wait for connection (timeout after 15 seconds)
    int timeout = 30; // 30 * 500ms = 15 seconds
    while (WiFi.status() != WL_CONNECTED && timeout > 0) {
        delay(500);
        Serial.print(".");
        timeout--;
    }
    Serial.println();
    
    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        savedSSID = ssid;
        savedPassword = password;
        
        // Save credentials to flash
        preferences.begin("wifi", false);
        preferences.putString("ssid", ssid);
        preferences.putString("password", password);
        preferences.end();
        
        Serial.println("Connected to WiFi!");
        Serial.print("IP Address: ");
        Serial.println(WiFi.localIP());
        
        String page = String(successPage);
        page.replace("%IP_ADDRESS%", WiFi.localIP().toString());
        server.send(200, "text/html", page);
        
        // Schedule restart after 30 seconds
        delay(30000);
        ESP.restart();
    } else {
        Serial.println("Connection failed!");
        server.send(200, "text/html", failurePage);
    }
}

// Handle 404
void handleNotFound() {
    server.sendHeader("Location", "/");
    server.send(302, "text/plain", "");
}

// Try to connect with saved credentials
bool tryStoredCredentials() {
    preferences.begin("wifi", true);
    savedSSID = preferences.getString("ssid", "");
    savedPassword = preferences.getString("password", "");
    preferences.end();
    
    if (savedSSID.length() > 0) {
        Serial.println("Found stored credentials. Attempting to connect to: " + savedSSID);
        WiFi.begin(savedSSID.c_str(), savedPassword.c_str());
        
        int timeout = 20; // 10 seconds
        while (WiFi.status() != WL_CONNECTED && timeout > 0) {
            delay(500);
            Serial.print(".");
            timeout--;
        }
        Serial.println();
        
        if (WiFi.status() == WL_CONNECTED) {
            Serial.println("Connected using stored credentials!");
            Serial.print("IP Address: ");
            Serial.println(WiFi.localIP());
            return true;
        }
    }
    return false;
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n\n=== ESP32 WiFi Provisioning Portal ===\n");
    
    // Try to connect with stored credentials first
    WiFi.mode(WIFI_STA);
    if (tryStoredCredentials()) {
        wifiConnected = true;
        // Still start AP for reconfiguration
        Serial.println("Starting AP mode for potential reconfiguration...");
    }
    
    // Set up Access Point
    WiFi.mode(WIFI_AP_STA); // Both AP and Station mode
    WiFi.softAP(ap_ssid, ap_password);
    
    Serial.println("Access Point started!");
    Serial.print("AP SSID: ");
    Serial.println(ap_ssid);
    Serial.print("AP Password: ");
    Serial.println(ap_password);
    Serial.print("AP IP Address: ");
    Serial.println(WiFi.softAPIP());
    Serial.println("\nConnect to the AP and navigate to http://192.168.4.1");
    
    // Set up web server routes
    server.on("/", handleRoot);
    server.on("/connect", HTTP_POST, handleConnect);
    server.onNotFound(handleNotFound);
    
    // Start web server
    server.begin();
    Serial.println("Web server started!");
}

void loop() {
    server.handleClient();
    
    // You can add your main application code here
    // The web server will continue to run in the background
}
