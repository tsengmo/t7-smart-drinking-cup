/*
 * T7 智慧秤重杯墊：飲水量自動紀錄
 * 115智慧雨林人才培育計畫｜STEM專題
 * 零件：ESP32 + HX711 + 荷重元 + 0.96"OLED(I2C)
 * 原理：杯子放回杯墊時若變輕，減輕的重量＝喝掉的飲水量(1g≈1ml)
 */
#include <HX711.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <PubSubClient.h>

// ===== 必改設定 =====
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS="YOUR_WIFI_PASSWORD";
const char* MQTT_IP = "broker.emqx.io"; // 公開 MQTT broker，儀表板/APK/EXE 訂閱同一個；原區網 broker 為 192.168.0.100
const char* DEVICE_ID = "cup01";          // 杯墊編號＝長輩代號

// ===== 腳位 =====
HX711 scale(32, 33);                      // DT=32, SCK=33
Adafruit_SSD1306 oled(128, 64, &Wire, -1); // SDA=21, SCL=22

WiFiClient net;
PubSubClient mqtt(net);

float drink = 0;   // 當日累計(ml)
float lastW = 0;
float zero  = 0;

// 遠端指令：清空今日
void onMsg(char*, byte* p, unsigned int l) {
  if (l == 5 && memcmp(p, "reset", 5) == 0) {
    drink = 0;
    lastW = scale.get_units(10) - zero;
    Serial.println("已歸零");
  }
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);   // 不亮就改 0x3D
  oled.setTextSize(1);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  while (WiFi.status() != WL_CONNECTED) delay(300);
  Serial.println("WiFi 連線成功");

  scale.set_scale(2280.0f);           // 感度；數字不準時依說明書校準
  zero = scale.get_units(20);         // 空載歸零
  mqtt.setServer(MQTT_IP, 1883);
  mqtt.setCallback(onMsg);
}

void loop() {
  // MQTT 保持連線
  if (!mqtt.connected()) {
    delay(1000);
    mqtt.connect(DEVICE_ID);
    mqtt.subscribe((String("t7/cmd/") + DEVICE_ID).c_str());
  }
  mqtt.loop();

  float w = scale.get_units(10) - zero;     // 目前重量(g)
  if (w > 50) {                             // 杯子在杯墊上
    if (w < lastW - 5) drink += lastW - w;  // 放回來變輕5g以上＝喝掉的
    lastW = w;
  }

  // 每10秒上傳一次
  static unsigned long t = 0;
  if (millis() - t > 10000) {
    t = millis();
    if (mqtt.connected())
      mqtt.publish((String("t7/drink/") + DEVICE_ID).c_str(),
                   (String("{\"ml\":") + String(drink, 0) + "}").c_str());
  }

  // OLED 顯示
  oled.clearDisplay();
  oled.setCursor(0, 0);   oled.print("ID: ");         oled.println(DEVICE_ID);
  oled.setCursor(0, 16);  oled.print("Now(g): ");     oled.print(w, 0);
  oled.setCursor(0, 32);  oled.print("Drink(ml): ");  oled.println(drink, 0);
  oled.display();
  delay(200);
}
