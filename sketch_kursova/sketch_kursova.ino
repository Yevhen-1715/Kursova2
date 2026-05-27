#include <WiFi.h>
#include <HTTPClient.h>
#include <TinyGPSPlus.h>
#include <NewPing.h>

const char* ssid = "032";
const char* password = "deffi723723";

const char* serverUrl = "http://10.93.134.208:5000/data";

const int TRIG = 5;
const int ECHO = 18;
const int BUZZER_PIN = 19;

HardwareSerial gpsSerial(2);
TinyGPSPlus gps;
NewPing sonar(TRIG, ECHO, 400);

unsigned long lastBeepTime = 0;
unsigned long lastUpload = 0;

void setup() {
  Serial.begin(115200);
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);
  
  pinMode(BUZZER_PIN, OUTPUT); 

  WiFi.disconnect(true); 
  delay(1000);           
  WiFi.mode(WIFI_STA);   

  Serial.println("\nПочинаємо підключення до Wi-Fi...");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi підключено!");
  Serial.print("IP-адреса плати: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  int distance = sonar.ping_cm();

  if (distance == 0 || distance > 100) {
    noTone(BUZZER_PIN); 
  } 
  else if (distance <= 10) {
    tone(BUZZER_PIN, 1000); 
  } 
  else {
    int beepPause = (distance > 70) ? 800 : (distance > 50) ? 450 : (distance > 30) ? 250 : 90;
    
    if (millis() - lastBeepTime > beepPause) {
      lastBeepTime = millis();
      tone(BUZZER_PIN, 1000);
      delay(50); 
      noTone(BUZZER_PIN);
    }
  }

  if (WiFi.status() == WL_CONNECTED && (millis() - lastUpload > 500)) {
    lastUpload = millis();

    float lat = gps.location.isValid() ? gps.location.lat() : 0.0;
    float lng = gps.location.isValid() ? gps.location.lng() : 0.0;

    HTTPClient http;
    http.begin(serverUrl);
    http.setTimeout(200); 
    http.addHeader("Content-Type", "application/json");

    String json = "{\"distance\":" + String(distance) + 
                  ",\"lat\":" + String(lat, 6) + 
                  ",\"lng\":" + String(lng, 6) + "}";

    http.POST(json);
    http.end();
  }

  delay(10); 
}