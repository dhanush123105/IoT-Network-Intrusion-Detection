//ESP32 CODE
#include <WiFi.h>
#include <WiFiUdp.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);


// HARDWARE PINS

#define LED_RED 5
#define BUZZER 18


// WIFI SETTINGS

const char* ssid = "12345";
const char* password = "12345678";

WiFiUDP udp;
WiFiServer server(80);


// IDS VARIABLES

unsigned long lastPacketTime = 0;
int udpCount = 0;
int httpCount = 0;

String trafficStatus = "IDLE";

int graphLevel = 0;       // graph height
int graphHistory[30];     // sliding graph buffer
int graphIndex = 0;


// SETUP

void setup() {
  Serial.begin(115200);

  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  WiFi.begin(ssid, password);
  Serial.print("Connecting");

  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }

  Serial.println("\nConnected!");
  server.begin();
  udp.begin(8080);

  // OLED setup
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED FAILED!");
    while (1);
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.setCursor(0,0);
  display.println("ESP32 IDS READY");
  display.display();
  delay(1000);
}


// DRAW GRAPH

void drawGraph() {
  for (int i = 0; i < 30; i++) {
    int barHeight = graphHistory[(graphIndex + i) % 30];
    display.drawLine(98 + i, 63, 98 + i, 63 - barHeight, WHITE);
  }
}


// MAIN LOOP

void loop() {


  // 1. UDP PACKET DETECTION
  
  int udpSize = udp.parsePacket();
  if (udpSize) {
    char packet[255];
    udp.read(packet, 255);
    udpCount++;
    lastPacketTime = millis();
  }

 
  // 2. HTTP DETECTION
 
  WiFiClient client = server.available();
  if (client) {
    httpCount++;
    String req = client.readStringUntil('\r');
    lastPacketTime = millis();
  }

  
  // 3. DETERMINE TRAFFIC STATUS
  
  if (httpCount > 10) {
    trafficStatus = "HTTP FLOOD";
  }
  else if (udpCount > 20) {
    trafficStatus = "UDP FLOOD";
  }
  else if (udpCount > 0 || httpCount > 0) {
    trafficStatus = "NORMAL";
  }
  else {
    trafficStatus = "IDLE";
  }

 
  // 4. LED + BUZZER ALERT
  
  if (trafficStatus == "HTTP FLOOD" || trafficStatus == "UDP FLOOD") {
    digitalWrite(LED_RED, HIGH);
    tone(BUZZER, 1000); // beep
  } else {
    digitalWrite(LED_RED, LOW);
    noTone(BUZZER);
  }

  
  // 5. GRAPH LOGIC
  
  graphLevel = udpCount + httpCount;
  if (graphLevel > 40) graphLevel = 40;
  graphHistory[graphIndex] = graphLevel;
  graphIndex = (graphIndex + 1) % 30;


  // 6. OLED DISPLAY
 
  display.clearDisplay();
  display.setCursor(0,0);
  display.setTextSize(1);
  
  display.println("ESP32 IDS MONITOR");
  display.println("-------------------");
  display.print("UDP: ");
  display.println(udpCount);
  display.print("HTTP: ");
  display.println(httpCount);

  display.print("STATUS: ");
  display.println(trafficStatus);

  // Draw small graph on right side
  drawGraph();

  display.display();

  // RESET COUNTERS EVERY SECOND

  if (millis() - lastPacketTime > 1000) {
    udpCount = 0;
    httpCount = 0;
  }

  delay(10);
}