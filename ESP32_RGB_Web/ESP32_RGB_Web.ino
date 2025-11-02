#include <WiFi.h>
#include <Adafruit_NeoPixel.h>

#define PIN 48
#define NUMPIXELS 1

Adafruit_NeoPixel pixel(NUMPIXELS, PIN, NEO_GRB + NEO_KHZ800);

const char* ssid = "ESP8266_AP";
const char* password = "12345678";
const char* host = "192.168.4.1";  // IP ของ ESP8266 AP

WiFiClient client;

int r, g, b;

void setup() {
  Serial.begin(115200);
  Serial.println();

  pixel.begin();
  pixel.setPixelColor(0, pixel.Color(0, 0, 0));
  pixel.show();

  // เชื่อมต่อกับ WiFi ที่ ESP8266 สร้างไว้
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to ESP8266 AP");
  Serial.print("My IP: ");
  Serial.println(WiFi.localIP());

  // เชื่อมต่อไปยัง Server ที่ ESP8266
  if (client.connect(host, 81)) {
    Serial.println("Connected to ESP8266 server");
  } else {
    Serial.println("Connection failed");
  }
}

void loop() {
  if (client.connected()) {
    client.println("ESP32_OK");
    // Serial.println("Sent: Hello from ESP32");

    delay(500);

    // รับข้อมูลตอบกลับ
    while (client.available()) {
      String data = client.readStringUntil('\n');

      // แยกข้อมูลเป็นตัวเลข R,G,B
      sscanf(data.c_str(), "%d,%d,%d", &r, &g, &b);
      // เปลี่ยนสีไฟ
      pixel.setPixelColor(0, pixel.Color(r, g, b));
      pixel.show();

      // msg.trim();
      // Serial.print("From ESP8266: ");
      // Serial.println(data);
    }

    delay(100);
  } else {
    // Serial.println("Disconnected from server");
    delay(100);
  }
}
