#include <UOS.h>
#include <ESP8266WiFi.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char* ssidAP = "ESP8266_AP";
const char* passwordAP = "12345678";

const char* ssidSTA = "xxxx"; // wifi ที่เชื่อมเป็น Server 
const char* passwordSTA = "xxxx";

long value = 0;
static unsigned long last = 0;

WiFiServer serverAP(81);
WiFiClient wifiUser = serverAP.available();

AsyncWebServer server(80);
AsyncEventSource events("/events");

// 🔹 ย้ายออกมาวางตรงนี้
const char htmlPage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>  <!-- บอกว่าเป็นเอกสาร HTML5 -->
<html>
<head>
  <meta charset="utf-8"> <!-- ให้เว็บแสดงภาษาไทยได้ -->
  <title>⚠️ESP01s-WebServer⚠️</title> <!-- ชื่อแท็บบนเบราว์เซอร์ -->
  <style>
    body { font-family: sans-serif; text-align: center; }
    h1 { color: #2196F3; } /* สีฟ้า */
  </style>
</head>
<body>
  <h1>RGB</h1> <!-- หัวข้อใหญ่ -->

  <p>
    R : <input type="number" id="r" name="r" min="0" max="100" value="0"><br>
    G : <input type="number" id="g" name="g" min="0" max="100" value="0"><br>
    B : <input type="number" id="b" name="b" min="0" max="100" value="0"><br>
    <button onclick="RGB_btn()">💾 Save RGB</button>
  </p>

  <script>
  function RGB_btn() { 
    const t1 = document.getElementById("r").value;
    const t2 = document.getElementById("g").value;
    const t3 = document.getElementById("b").value;

    fetch(`/RGB?t1=${encodeURIComponent(t1)}&t2=${encodeURIComponent(t2)}&t3=${encodeURIComponent(t3)}`)
      .then(res => res.text())
      .then(txt => console.log("ESP reply:", txt))
      .catch(err => console.error(err));
  }
  </script>

</body>
</html>
)rawliteral";

void setup() {
  p.b(115200, 0);
  // E.begin(1024);

  WiFi.mode(WIFI_AP_STA); // สำคัญ ต้องตั้งโหมด AP+STA
  WiFi.begin(ssidSTA, passwordSTA);

  Serial.print("\nConnecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected!");
  p.text("IP : http://", WiFi.localIP(), "/\n");

  // สร้าง WiFi Access Point
  WiFi.softAP(ssidAP, passwordAP);
  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  // ✅ หน้าเว็บ /RGB
  server.on("/RGB", HTTP_GET, [](AsyncWebServerRequest *request) {
    int R=0, G=0, B=0;
    if(request->hasParam("t1") && request->hasParam("t2") && request->hasParam("t3")) {
      R = request->getParam("t1")->value().toInt();
      G = request->getParam("t2")->value().toInt();
      B = request->getParam("t3")->value().toInt();

      char msg[20];
      snprintf(msg, sizeof(msg), "%d,%d,%d", R, G, B);
      Serial.println(msg);

      // ✅ ส่งไปยัง TCP client ด้วยถ้าเชื่อมอยู่
      if (wifiUser && wifiUser.connected()) {
        wifiUser.println(msg);
      }

      request->send(200, "text/plain", "OK RGB!");
    } else {
      request->send(400, "text/plain", "Missing parameters");
    }
  });

  // ✅ เรียกใช้ได้ตามปกติ
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send_P(200, "text/html", htmlPage);
  });

  server.addHandler(&events);
  server.begin();
  serverAP.begin();
}

void loop() {
  // ✅ รอ client ใหม่เชื่อมเข้ามาทาง TCP
  if (!wifiUser || !wifiUser.connected()) {
    wifiUser = serverAP.available();
    if (wifiUser) {
      // Serial.println("TCP client connected!");
    }
  }

  // ✅ อ่านข้อมูลกลับจาก client (เช่น ESP32)
  if (wifiUser && wifiUser.available()) {
    String line = wifiUser.readStringUntil('\n');
    // Serial.print("From ESP32: ");
    // Serial.println(line);
  }
}
