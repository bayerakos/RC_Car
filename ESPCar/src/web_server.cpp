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
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>ESP32 XTRC Car</title>
  <style>
    body { font-family: Arial; text-align: center; background: #222; color: #fff; margin: 0; padding: 20px; }
    h1 { color: #00d2d3; }
    .btn { font-size: 20px; padding: 15px 30px; margin: 10px; cursor: pointer; background: #ff4757; color: white; border: none; border-radius: 8px; box-shadow: 0 4px #c23616; }
    .btn:active { background: #e84118; box-shadow: 0 2px #c23616; transform: translateY(2px); }
    .btn-drive { background: #2ed573; box-shadow: 0 4px #26af5f; }
    .btn-drive:active { background: #26af5f; }
    .container { max-width: 400px; margin: auto; background: #333; padding: 20px; border-radius: 12px; box-shadow: 0 8px 16px rgba(0,0,0,0.5); }
  </style>
</head>
<body>
  <div class="container">
    <h1>XTRC Control</h1>
    <p>Use the buttons to control the car:</p>
    
    <div>
      <button class="btn btn-drive" 
        onmousedown="sendWs('forward_on')" onmouseup="sendWs('forward_off')" 
        ontouchstart="sendWs('forward_on')" ontouchend="sendWs('forward_off')"
      >Forward</button>
    </div>
    <div>
      <button class="btn" 
        onmousedown="sendWs('left_on')" onmouseup="sendWs('left_off')" 
        ontouchstart="sendWs('left_on')" ontouchend="sendWs('left_off')"
      >LEFT</button>
      <button class="btn" 
        onmousedown="sendWs('right_on')" onmouseup="sendWs('right_off')" 
        ontouchstart="sendWs('right_on')" ontouchend="sendWs('right_off')"
      >RIGHT</button>
    </div>
    <div>
      <button class="btn btn-drive" 
        onmousedown="sendWs('backward_on')" onmouseup="sendWs('backward_off')" 
        ontouchstart="sendWs('backward_on')" ontouchend="sendWs('backward_off')"
      >Backward</button>
    </div>
    <br>
    <div>
      <button class="btn" style="background:#f1c40f; color:#000;" onclick="sendWs('center')">STOP</button>
    </div>
  </div>

  <script>
    // Automatikus csatlakozás websocket szerverhez (Kettősponttal a port előtt!)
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
        } 
        else if (msg == "backward_on") {
            moveBackward();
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
            }
        } 
        else if (msg == "right_on") {
            int current = readSmoothedPot();
            if (current < maxPot) {
                digitalWrite(BIN1, LOW);
                digitalWrite(BIN2, HIGH);
                analogWrite(PWMB, 160);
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