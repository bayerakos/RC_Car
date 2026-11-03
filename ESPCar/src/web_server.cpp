#include<WiFi.h>
#include<WebServer.h>
#include "config.h"
#include "motor_control.h"
#include "web_server.h"

WebServer server(80);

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
      <button class="btn btn-drive" onmousedown="fetch('/forward')" ontouchstart="fetch('/FORWARD')">Forward</button>
    </div>
    <div>
      <button class="btn" onmousedown="fetch('/left')" ontouchstart="fetch('/left')">LEFT</button>
      <button class="btn" onmousedown="fetch('/right')" ontouchstart="fetch('/right')">RIGHT</button>
    </div>
    <div>
      <button class="btn btn-drive" onmousedown="fetch('/backward')" ontouchstart="fetch('/backward')">Backward</button>
    </div>
    <br>
    <div>
      <button class="btn" style="background:#f1c40f; color:#000;" onmousedown="fetch('/center')" ontouchstart="fetch('/center')">STOP</button>
    </div>
  </div>
</body>
</html>
)rawliteral";


void handleRoot() 
{ 
    server.send(200, "text/html", WEB_PAGE); 

}
void handleForward() 
{ 
    moveForward(); server.send(200, "text/plain", "Forward"); 
}
void handleBackward() 
{ 
    moveBackward(); server.send(200, "text/plain", "Backward");
}
void handleLeft() 
{ 
    steerLeft(); server.send(200, "text/plain", "Left"); 
}
void handleRight() 
{ 
    steerRight(); server.send(200, "text/plain", "Right"); 
}
void handleCenter() 
{ 
    steerCenter(); server.send(200, "text/plain", "Center"); 
}

void initWebServer() 
{
    Serial.println("Wi-Fi AP indítása...");
    WiFi.softAP(WIFI_SSID, WIFI_PASS);
    
    Serial.print("Webszerver IP cím: ");
    Serial.println(WiFi.softAPIP());

    server.on("/", handleRoot);
    server.on("/forward", handleForward);
    server.on("/backward", handleBackward);
    server.on("/left", handleLeft);
    server.on("/right", handleRight);
    server.on("/center", handleCenter);

    server.begin();
    Serial.println("Webszerver elindult!");
}

void handleWebServerClient() 
{
    server.handleClient();
}