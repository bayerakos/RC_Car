#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include "config.h"
#include "motor_control.h"
#include "web_server.h"

WebServer server(80);
WebSocketsServer webSocket(81);

// HTML Weboldal mobilos gombokkal
const char WEB_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>ESP32 XTRC Car</title>
  <style>
    body {
      font-family: Arial;
      text-align: center;
      background: #222;
      color: #fff;
      margin: 0;
      padding: 10px;
      display: flex;
      flex-direction: column;
      height: 100vh;
      box-sizing: border-box;
      overflow: hidden;
    }
    /* Kamera keret */
    .camera-container {
      width: 100%;
      height: 55vh;
      background: #000;
      border: 3px solid #333;
      border-radius: 12px;
      display: flex;
      justify-content: center;
      align-items: center;
      position: relative;
      overflow: hidden;
      margin-bottom: 10px;
    }
    .camera-placeholder {
      color: #7f8fa6;
      font-size: 16px;
      text-align: center;
    }
    /* Vezérlő keret */
    .controls-container {
      display: flex;
      justify-content: space-between;
      align-items: center;
      flex: 1;
      padding: 0 10px;
    }

    /* Csoportok elrendezése */
    .control-group {
      display: flex;
      gap: 15px;
    }

    .drive-group {
      flex-direction: row; /* Gáz és fék egymás mellett*/
      gap: 15px;
    }

    /* Gombok */
    .btn {
      font-size: 20px;
      font-weight: bold;
      padding: 15px 30px;
      cursor: pointer;
      background: #ff4757;
      color: white;
      border: none;
      border-radius: 12px;
      box-shadow: 0 4px #c23616;
      user-select: none;
      -webkit-user-select: none;
    }
    .btn:active {
      background: #e84118;
      box-shadow: 0 2px #c23616;
      transform: translateY(2px);
    }

    /* STOP / KÖZÉP gomb középen */
    .btn-stop {
      background: #f1c40f;
      color: #000;
      box-shadow: 0 4px #d4ac0d;
    }
    .btn-stop:active {
      background: #d4ac0d;
    }
  </style>
</head>
<body>

  <!--Kamera kép keret -->
  <div class="camera-container">
    <!-- z ESP32-CAM stream, pl: <img src="http://<IP>/stream" class="camera-feed"> -->
    <div class="camera-placeholder">
      Kamera Helye<br><span style="font-size: 12px; color:#535c68;">(ESP32-CAM MJPEG Stream)</span>
    </div>
  </div>

  <!-- Alatta: Vezérlők  -->
  <div class="controls-container">
    
    <!-- BAL OLDAL: Kormányzás (Balra / Jobbra) -->
    <div class="control-group">
      <button class="btn" 
        onmousedown="sendWs('left_on')" onmouseup="sendWs('left_off')" 
        ontouchstart="sendWs('left_on')" ontouchend="sendWs('left_off')">Left</button>
      
      <button class="btn" 
        onmousedown="sendWs('right_on')" onmouseup="sendWs('right_off')" 
        ontouchstart="sendWs('right_on')" ontouchend="sendWs('right_off')">Right</button>
    </div>

    <!-- KÖZÉPEN: STOP gomb -->
    <div>
      <button class="btn btn-stop" onclick="sendWs('center')">STOP</button>
    </div>

    <!-- JOBB OLDAL: Gáz és Fék -->
    <div class="control-group drive-group">
      <button class="btn" 
        onmousedown="sendWs('backward_on')" onmouseup="sendWs('backward_off')" 
        ontouchstart="sendWs('backward_on')" ontouchend="sendWs('backward_off')">Backward</button>

      <button class="btn" 
        onmousedown="sendWs('forward_on')" onmouseup="sendWs('forward_off')" 
        ontouchstart="sendWs('forward_on')" ontouchend="sendWs('forward_off')">Forward</button>
      
    </div>

  </div>

  <script>
    var websock = new WebSocket('ws://' + window.location.hostname + ':81/'); 

    websock.onopen = function(e) { console.log('WebSocket kapcsolat létrejött'); };
    websock.onclose = function(e) { console.log('WebSocket kapcsolat megszakadt'); };
    websock.onerror = function(error) { console.log('WebSocket hiba: ', error); };

    function sendWs(command) {
      if(websock.readyState === WebSocket.OPEN) {
        websock.send(command);
      }
    }
  </script>
</body>
</html>
)rawliteral";

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
    if (type == WStype_CONNECTED) {
        Serial.println("Kliens csatlakozott a WebSockethez!");
    }
    else if (type == WStype_TEXT) {
        String msg = String((char*)(payload));
        msg.trim();

        // Hajtás
        if (msg == "forward_on") {
            moveForward();
            Serial.println("Forward");
        } 
        else if (msg == "backward_on") {
            moveBackward();
            Serial.println("Backward");
        } 
        else if (msg == "forward_off" || msg == "backward_off") {
            stopDrive();
        }
        
        // Kormány
        else if (msg == "left_on") {
            int current = readSmoothedPot();
            if (current > minPot) {
                digitalWrite(BIN1, HIGH);
                digitalWrite(BIN2, LOW);
                analogWrite(PWMB, 160);
                Serial.println("Left");
            }
        } 
        else if (msg == "right_on") {
            int current = readSmoothedPot();
            if (current < maxPot) {
                digitalWrite(BIN1, LOW);
                digitalWrite(BIN2, HIGH);
                analogWrite(PWMB, 160);
                Serial.println("Right");
            }
        } 
        else if (msg == "left_off" || msg == "right_off") {
            stopSteering();
        } 
        else if (msg == "center") {
            steerCenter();
        }
    }
}

void handleRoot() { 
    server.send(200, "text/html", WEB_PAGE); 
}

void initWebServer() {
    Serial.println("Wi-Fi AP indítása...");
    WiFi.softAP(WIFI_SSID, WIFI_PASS);
    
    Serial.print("Webszerver IP cím: ");
    Serial.println(WiFi.softAPIP());

    server.on("/", handleRoot);
    server.begin();

    webSocket.begin();
    webSocket.onEvent(webSocketEvent);

    Serial.println("Webszerver elindult!");
}

void handleWebServerClient() {
    server.handleClient();
    webSocket.loop();
}