#include "esp_camera.h"
#include <WiFi.h>
#include <WebServer.h>
#include <WiFiClient.h>
#include <BluetoothSerial.h>

// Camera pins for AI-Thinker module
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

// Replace with your WiFi credentials
const char* ssid = "Your_SSID";
const char* password = "Your_PASSWORD";

// Motor control pins
const int ENA = 14;  // PWM pin for speed
const int IN1 = 12;  // Left motor control
const int IN2 = 13;  // Left motor control
const int IN3 = 15;  // Right motor control
const int IN4 = 2;   // Right motor control

int speedVal = 255; // Default max speed
bool powerOn = true;
bool fullScreen = false;
String currentFilter = "none";
BluetoothSerial SerialBT;
WebServer server(80);

// HTML page with video stream and controls
const char* html_page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32-CAM Spy Car</title>
    <style>
        body { font-family: Arial; text-align: center; margin: 0; padding: 0; background-color: #f5f5f5; }
        .container { max-width: 1000px; margin: 0 auto; padding: 20px; }
        .video-container { margin: 20px 0; background: #000; padding: 10px; border-radius: 5px; }
        img { max-width: 100%; height: auto; }
        .controls { margin: 20px 0; }
        .btn {
            background-color: #4CAF50;
            border: none;
            color: white;
            padding: 15px 32px;
            text-align: center;
            text-decoration: none;
            display: inline-block;
            font-size: 16px;
            margin: 4px 2px;
            cursor: pointer;
            border-radius: 5px;
        }
        .btn-stop { background-color: #f44336; }
        .btn-speed { background-color: #2196F3; width: 60px; }
        .btn-power { background-color: #ff9800; }
        .btn-fullscreen { background-color: #673ab7; }
        .btn-filter { background-color: #607d8b; }
        .btn:hover { opacity: 0.8; }
        .speed-controls { margin: 15px 0; }
        .tab { overflow: hidden; border: 1px solid #ccc; background-color: #f1f1f1; border-radius: 5px 5px 0 0; }
        .tab button { background-color: inherit; float: left; border: none; outline: none; cursor: pointer; padding: 14px 16px; transition: 0.3s; }
        .tab button:hover { background-color: #ddd; }
        .tab button.active { background-color: #4CAF50; color: white; }
        .tabcontent { display: none; padding: 20px; border: 1px solid #ccc; border-top: none; border-radius: 0 0 5px 5px; background-color: white; }
        .filter-options { margin: 15px 0; }
        .status { margin: 15px 0; font-weight: bold; }
        .fullscreen { position: fixed; top: 0; left: 0; width: 100%; height: 100%; z-index: 9999; background: black; padding: 0; margin: 0; }
        .fullscreen img { width: 100%; height: 100%; object-fit: contain; }
        .fullscreen-btn { position: fixed; top: 10px; right: 10px; z-index: 10000; }
    </style>
</head>
<body>
    <div class="container">
        <h1>ESP32-CAM Spy Car Control</h1>
        
        <div class="status">
            Power: <span id="powerStatus">ON</span> | 
            Bluetooth: <span id="btStatus">Ready</span> | 
            Filter: <span id="filterStatus">None</span>
        </div>
        
        <div class="tab">
            <button class="tablinks active" onclick="openTab(event, 'VideoTab')">Video</button>
            <button class="tablinks" onclick="openTab(event, 'ControlsTab')">Controls</button>
            <button class="tablinks" onclick="openTab(event, 'SettingsTab')">Settings</button>
        </div>
        
        <div id="VideoTab" class="tabcontent" style="display: block;">
            <div class="video-container">
                <img src="/stream" id="video" alt="Video Stream">
            </div>
            <div>
                <button class="btn btn-power" onclick="togglePower()">POWER OFF</button>
                <button class="btn btn-fullscreen" onclick="toggleFullscreen()">FULLSCREEN</button>
            </div>
        </div>
        
        <div id="ControlsTab" class="tabcontent">
            <div class="controls">
                <div>
                    <button class="btn" onclick="sendCommand('G')">↖</button>
                    <button class="btn" onclick="sendCommand('F')">↑</button>
                    <button class="btn" onclick="sendCommand('I')">↗</button>
                </div>
                <div>
                    <button class="btn" onclick="sendCommand('L')">←</button>
                    <button class="btn btn-stop" onclick="sendCommand('S')">STOP</button>
                    <button class="btn" onclick="sendCommand('R')">→</button>
                </div>
                <div>
                    <button class="btn" onclick="sendCommand('H')">↙</button>
                    <button class="btn" onclick="sendCommand('B')">↓</button>
                    <button class="btn" onclick="sendCommand('J')">↘</button>
                </div>
            </div>
            
            <div class="speed-controls">
                <h3>Speed Control</h3>
                <button class="btn-speed" onclick="sendCommand('0')">0</button>
                <button class="btn-speed" onclick="sendCommand('1')">1</button>
                <button class="btn-speed" onclick="sendCommand('2')">2</button>
                <button class="btn-speed" onclick="sendCommand('3')">3</button>
                <button class="btn-speed" onclick="sendCommand('4')">4</button>
                <button class="btn-speed" onclick="sendCommand('5')">5</button>
                <button class="btn-speed" onclick="sendCommand('6')">6</button>
                <button class="btn-speed" onclick="sendCommand('7')">7</button>
                <button class="btn-speed" onclick="sendCommand('8')">8</button>
                <button class="btn-speed" onclick="sendCommand('9')">9</button>
                <button class="btn-speed" onclick="sendCommand('q')">MAX</button>
            </div>
            
            <div>
                <button class="btn btn-stop" onclick="sendCommand('D')">EMERGENCY STOP</button>
            </div>
        </div>
        
        <div id="SettingsTab" class="tabcontent">
            <div class="filter-options">
                <h3>Video Filters</h3>
                <button class="btn btn-filter" onclick="setFilter('none')">None</button>
                <button class="btn btn-filter" onclick="setFilter('grayscale')">Grayscale</button>
                <button class="btn btn-filter" onclick="setFilter('sepia')">Sepia</button>
                <button class="btn btn-filter" onclick="setFilter('negative')">Negative</button>
                <button class="btn btn-filter" onclick="setFilter('red')">Red Tint</button>
                <button class="btn btn-filter" onclick="setFilter('green')">Green Tint</button>
                <button class="btn btn-filter" onclick="setFilter('blue')">Blue Tint</button>
            </div>
            
            <div>
                <h3>Bluetooth Control</h3>
                <p>Connect to "ESP32-SPYCAM" from any Bluetooth RC app</p>
                <p>Available commands:</p>
                <ul style="text-align: left;">
                    <li>F - Forward</li>
                    <li>B - Backward</li>
                    <li>L - Left</li>
                    <li>R - Right</li>
                    <li>G - Forward Left</li>
                    <li>I - Forward Right</li>
                    <li>H - Back Left</li>
                    <li>J - Back Right</li>
                    <li>S - Stop</li>
                    <li>D - Emergency Stop</li>
                    <li>0-9 - Speed levels</li>
                    <li>q - Max speed</li>
                </ul>
            </div>
        </div>
    </div>
    
    <script>
        // Tab functionality
        function openTab(evt, tabName) {
            var i, tabcontent, tablinks;
            tabcontent = document.getElementsByClassName("tabcontent");
            for (i = 0; i < tabcontent.length; i++) {
                tabcontent[i].style.display = "none";
            }
            tablinks = document.getElementsByClassName("tablinks");
            for (i = 0; i < tablinks.length; i++) {
                tablinks[i].className = tablinks[i].className.replace(" active", "");
            }
            document.getElementById(tabName).style.display = "block";
            evt.currentTarget.className += " active";
        }
        
        // Auto-refresh the video stream
        document.addEventListener('DOMContentLoaded', function() {
            var video = document.getElementById('video');
            function updateImage() {
                if(document.getElementById('powerStatus').textContent === 'ON') {
                    video.src = "/stream?filter=" + document.getElementById('filterStatus').textContent.toLowerCase() + "&" + new Date().getTime();
                }
                setTimeout(updateImage, 100);
            }
            updateImage();
        });
        
        function sendCommand(cmd) {
            var xhr = new XMLHttpRequest();
            xhr.open("GET", "/control?cmd=" + cmd, true);
            xhr.send();
        }
        
        function setFilter(filter) {
            document.getElementById('filterStatus').textContent = filter.charAt(0).toUpperCase() + filter.slice(1);
            var xhr = new XMLHttpRequest();
            xhr.open("GET", "/filter?name=" + filter, true);
            xhr.send();
        }
        
        function togglePower() {
            var btn = document.querySelector('.btn-power');
            var status = document.getElementById('powerStatus');
            if(status.textContent === 'ON') {
                status.textContent = 'OFF';
                btn.textContent = 'POWER ON';
                sendCommand('P');
            } else {
                status.textContent = 'ON';
                btn.textContent = 'POWER OFF';
                sendCommand('P');
            }
        }
        
        function toggleFullscreen() {
            if(!fullScreen) {
                var fsDiv = document.createElement('div');
                fsDiv.className = 'fullscreen';
                fsDiv.id = 'fullscreenDiv';
                
                var img = document.getElementById('video').cloneNode();
                img.src = "/stream?filter=" + document.getElementById('filterStatus').textContent.toLowerCase() + "&" + new Date().getTime();
                
                var closeBtn = document.createElement('button');
                closeBtn.className = 'btn btn-fullscreen fullscreen-btn';
                closeBtn.textContent = 'EXIT FULLSCREEN';
                closeBtn.onclick = toggleFullscreen;
                
                fsDiv.appendChild(img);
                fsDiv.appendChild(closeBtn);
                document.body.appendChild(fsDiv);
                
                // Update the image in fullscreen
                setInterval(function() {
                    if(document.getElementById('powerStatus').textContent === 'ON') {
                        img.src = "/stream?filter=" + document.getElementById('filterStatus').textContent.toLowerCase() + "&" + new Date().getTime();
                    }
                }, 100);
                
                fullScreen = true;
            } else {
                document.body.removeChild(document.getElementById('fullscreenDiv'));
                fullScreen = false;
            }
        }
        
        // Check Bluetooth status periodically
        setInterval(function() {
            fetch('/btstatus')
                .then(response => response.text())
                .then(data => {
                    document.getElementById('btStatus').textContent = data;
                });
        }, 5000);
    </script>
</body>
</html>
)rawliteral";

void startCameraServer();
void handleRoot();
void handleStream();
void handleControl();
void handleFilter();
void handleBTStatus();
void handleNotFound();

void setup() {
    Serial.begin(115200);
    SerialBT.begin("ESP32-SPYCAM");
    Serial.println("Bluetooth Started. Waiting for commands...");

    // Motor pins
    pinMode(ENA, OUTPUT);
    pinMode(IN1, OUTPUT);
    pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT);
    pinMode(IN4, OUTPUT);

    // Connect to WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("");
    Serial.println("WiFi connected");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    // Camera config
    camera_config_t config;
    config.ledc_channel = LEDC_CHANNEL_0;
    config.ledc_timer = LEDC_TIMER_0;
    config.pin_d0 = Y2_GPIO_NUM;
    config.pin_d1 = Y3_GPIO_NUM;
    config.pin_d2 = Y4_GPIO_NUM;
    config.pin_d3 = Y5_GPIO_NUM;
    config.pin_d4 = Y6_GPIO_NUM;
    config.pin_d5 = Y7_GPIO_NUM;
    config.pin_d6 = Y8_GPIO_NUM;
    config.pin_d7 = Y9_GPIO_NUM;
    config.pin_xclk = XCLK_GPIO_NUM;
    config.pin_pclk = PCLK_GPIO_NUM;
    config.pin_vsync = VSYNC_GPIO_NUM;
    config.pin_href = HREF_GPIO_NUM;
    config.pin_sscb_sda = SIOD_GPIO_NUM;
    config.pin_sscb_scl = SIOC_GPIO_NUM;
    config.pin_pwdn = PWDN_GPIO_NUM;
    config.pin_reset = RESET_GPIO_NUM;
    config.xclk_freq_hz = 20000000;
    config.pixel_format = PIXFORMAT_JPEG;

    if(psramFound()){
        config.frame_size = FRAMESIZE_VGA;
        config.jpeg_quality = 10;
        config.fb_count = 2;
    } else {
        config.frame_size = FRAMESIZE_CIF;
        config.jpeg_quality = 12;
        config.fb_count = 1;
    }

    // Camera init
    esp_err_t err = esp_camera_init(&config);
    if (err != ESP_OK) {
        Serial.printf("Camera init failed with error 0x%x", err);
        return;
    }

    // Start web server
    server.on("/", HTTP_GET, handleRoot);
    server.on("/stream", HTTP_GET, handleStream);
    server.on("/control", HTTP_GET, handleControl);
    server.on("/filter", HTTP_GET, handleFilter);
    server.on("/btstatus", HTTP_GET, handleBTStatus);
    server.onNotFound(handleNotFound);
    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
    
    if (SerialBT.available()) {
        char cmd = SerialBT.read();
        Serial.println(cmd);
        handleCommand(cmd);
    }
}

void handleRoot() {
    server.send(200, "text/html", html_page);
}

void handleStream() {
    WiFiClient client = server.client();
    String response = "HTTP/1.1 200 OK\r\n";
    response += "Content-Type: image/jpeg\r\n";
    response += "Connection: close\r\n\r\n";
    server.sendContent(response);

    if (!powerOn) {
        // Send blank image when power is off
        client.write((const uint8_t*)0, 0);
        return;
    }

    camera_fb_t *fb = NULL;
    fb = esp_camera_fb_get();
    if (!fb) {
        Serial.println("Camera capture failed");
        return;
    }
    
    // Apply filter if specified
    if (server.hasArg("filter")) {
        String filter = server.arg("filter");
        if (filter != "none" && filter != currentFilter) {
            currentFilter = filter;
        }
    }
    
    client.write(fb->buf, fb->len);
    esp_camera_fb_return(fb);
}

void handleControl() {
    if (server.hasArg("cmd")) {
        char cmd = server.arg("cmd").charAt(0);
        handleCommand(cmd);
    }
    server.send(200, "text/plain", "OK");
}

void handleFilter() {
    if (server.hasArg("name")) {
        currentFilter = server.arg("name");
    }
    server.send(200, "text/plain", "OK");
}

void handleBTStatus() {
    String status = "Ready";
    if (SerialBT.hasClient()) {
        status = "Connected";
    }
    server.send(200, "text/plain", status);
}

void handleNotFound() {
    server.send(404, "text/plain", "Not Found");
}

void setSpeedFromChar(char val) {
    switch (val) {
        case '0': speedVal = 0; break;
        case '1': speedVal = 26; break;
        case '2': speedVal = 51; break;
        case '3': speedVal = 77; break;
        case '4': speedVal = 102; break;
        case '5': speedVal = 128; break;
        case '6': speedVal = 153; break;
        case '7': speedVal = 179; break;
        case '8': speedVal = 204; break;
        case '9': speedVal = 230; break;
        case 'q': speedVal = 255; break;
    }
}

void handleCommand(char cmd) {
    switch (cmd) {
        case 'F': forward(); break;
        case 'B': backward(); break;
        case 'L': left(); break;
        case 'R': right(); break;
        case 'G': forwardLeft(); break;
        case 'I': forwardRight(); break;
        case 'H': backLeft(); break;
        case 'J': backRight(); break;
        case 'S': stopMotors(); break;
        case 'D': stopAll(); break;
        case 'P': togglePower(); break;
        default: setSpeedFromChar(cmd); break;
    }
}

void togglePower() {
    powerOn = !powerOn;
    if (!powerOn) {
        stopAll();
    }
}

// Motor control functions
void forward() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
}

void backward() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
}

void left() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
}

void right() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
}

void forwardLeft() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
}

void forwardRight() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
}

void backLeft() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
}

void backRight() {
    if (!powerOn) return;
    analogWrite(ENA, speedVal);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
}

void stopMotors() {
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, LOW);
}

void stopAll() {
    stopMotors();
    speedVal = 0;
}