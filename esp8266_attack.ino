//ESP8266 CODE
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

const char* ssid = "12345";
const char* password = "12345678";

// ESP32 Receiver IP (Update this whenever ESP32 IP changes)
IPAddress targetIP(10, 68, 109, 122);  
const int udpPort = 8080;

WiFiUDP udp;

// Modes
bool udpFlood = false;
bool httpFlood = false;

WiFiServer server(80);

//  HTML PAGE 
String buildPage() {
  String statusText = "NORMAL";
  String statusColor = "green";

  if (udpFlood || httpFlood) {
    statusText = "ATTACK";
    statusColor = "red";
  }

  String page = "<html><head>";
  page += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  page += "<style>";
  page += "body{font-family:Arial;text-align:center;background:#f6f6f6;padding:20px;}";
  page += ".title{font-size:28px;font-weight:bold;margin-bottom:10px;}";
  page += ".sub{font-size:20px;color:#444;margin-bottom:20px;}";
  page += ".btn{display:block;width:80%;margin:10px auto;padding:15px;";
  page += "font-size:20px;border-radius:10px;color:white;text-decoration:none;}";
  page += ".normal{background:#2dbb4f;} .udp{background:#bb2d2d;} .http{background:#7a0000;}";
  page += ".status{font-size:22px;margin-top:15px;}";
  page += ".dot{height:18px;width:18px;background:" + statusColor + ";border-radius:50%;display:inline-block;}";
  page += "</style></head><body>";

  page += "<div class='title'>Network IDS Traffic Generator</div>";
  page += "<div class='sub'>Amrita Vishwavidyapeetham</div>";

  page += "<p class='sub'>Developed By:<br>Dhanush<br>Ajay<br>Ramu</p>";

  page += "<div class='status'>Status: " + statusText + " <span class='dot'></span></div>";
  page += "<p class='sub'>ESP8266 IP: " + WiFi.localIP().toString() + "</p>";

  page += "<a class='btn normal' href='/normal'>Normal Mode</a>";
  page += "<a class='btn udp' href='/udp'>UDP Flood Attack</a>";
  page += "<a class='btn http' href='/http'>HTTP Flood Attack</a>";

  page += "</body></html>";
  return page;
}

//  SEND UDP PACKET 
void sendUDPPacket() {
  udp.beginPacket(targetIP, udpPort);
  udp.print("Hello IDS");
  udp.endPacket();
}

//  SEND HTTP PACKET 
void sendHTTPPacket() {
  WiFiClient client;
  client.connect(targetIP, 80);
  client.println("GET /attack HTTP/1.1");
  client.println();
  client.stop();
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);

  Serial.println("Connecting...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  Serial.print("ESP8266 IP: ");
  Serial.println(WiFi.localIP());

  server.begin();
  udp.begin(udpPort);
}

void loop() {
  // Handle Web Client
  WiFiClient client = server.available();
  if (client) {
    String request = client.readStringUntil('\r');
    client.flush();

    if (request.indexOf("/normal") != -1) {
      udpFlood = false;
      httpFlood = false;
    }
    if (request.indexOf("/udp") != -1) {
      udpFlood = true;
      httpFlood = false;
    }
    if (request.indexOf("/http") != -1) {
      udpFlood = false;
      httpFlood = true;
    }

    client.print(buildPage());
    client.stop();
  }

  // UDP Flood Mode
  if (udpFlood) {
    for (int i = 0; i < 50; i++)
      sendUDPPacket();
  }

  // HTTP Flood Mode
  if (httpFlood) {
    for (int i = 0; i < 50; i++)
      sendHTTPPacket();
  }

  delay(10);  // smooth
}