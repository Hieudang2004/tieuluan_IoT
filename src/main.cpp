#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <DHT.h>

// ===== WIFI =====
const char *ssid = "Wokwi-GUEST";
const char *password = "";

// ===== MQTT =====
const char *mqtt_server = "e1f32af1b94a4fa585dbd0f8b68d61dc.s1.eu.hivemq.cloud";
const int mqtt_port = 8883;

const char *mqtt_username = "hiucoe";
const char *mqtt_password = "@Hieu131204";

WiFiClientSecure espClient;
PubSubClient client(espClient);

// ===== DHT22 =====
#define DHTPIN 14
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// ===== LED (ACTIVE HIGH) =====
#define LED_DEN 21
bool ledState = false;

// ===== OLED =====
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// ===== TIMER =====
unsigned long lastPublish = 0;
const long interval = 10000;

// ===== BIẾN LƯU GIÁ TRỊ =====
float temp = 0;
float humi = 0;

// ===== MQTT CALLBACK =====
void callback(char *topic, byte *payload, unsigned int length)
{
  String msg = "";

  for (int i = 0; i < length; i++)
    msg += (char)payload[i];

  Serial.print("Nhan du lieu: ");
  Serial.println(msg);

  if (String(topic) == "iot/led")
  {
    if (msg == "ON")
    {
      ledState = true;
      digitalWrite(LED_DEN, HIGH); // bật đèn
    }
    else if (msg == "OFF")
    {
      ledState = false;
      digitalWrite(LED_DEN, LOW); // tắt đèn
    }
  }
}

// ===== WIFI =====
void setup_wifi()
{
  Serial.println("Dang ket noi WiFi...");
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nDa ket noi WiFi");
}

// ===== MQTT CONNECT (1 LẦN) =====
void connectMQTT()
{
  Serial.print("Dang ket noi MQTT...");

  String clientId = "ESP32-" + String(random(0xffff), HEX);

  if (client.connect(clientId.c_str(), mqtt_username, mqtt_password))
  {
    Serial.println("Thanh cong");
    client.subscribe("iot/led");
  }
  else
  {
    Serial.print("That bai, rc=");
    Serial.println(client.state());
  }
}

// ===== SETUP =====
void setup()
{
  Serial.begin(115200);

  pinMode(LED_DEN, OUTPUT);
  digitalWrite(LED_DEN, LOW); // tắt ban đầu (ACTIVE HIGH)

  dht.begin();

  Wire.begin(22, 23);
  u8g2.begin();

  setup_wifi();

  espClient.setInsecure();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);

  connectMQTT();

  // Đọc lần đầu để OLED không hiện 0
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && !isnan(h))
  {
    temp = t;
    humi = h;
  }
}

// ===== LOOP =====
void loop()
{
  client.loop();

  // ===== GỬI DỮ LIỆU MỖI 60 GIÂY =====
  if (millis() - lastPublish >= interval)
  {
    lastPublish = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (!isnan(t) && !isnan(h))
    {
      temp = t;
      humi = h;

      String payload = "{";
      payload += "\"temp\":" + String(temp) + ",";
      payload += "\"humi\":" + String(humi);
      payload += "}";

      client.publish("iot/data", payload.c_str());

      Serial.println("Da publish du lieu");
    }
    else
    {
      Serial.println("Loi doc DHT!");
    }
  }

  // ===== OLED =====
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);

  u8g2.drawStr(0, 12, "IOT CAY TRONG");

  u8g2.drawStr(0, 28, "Nhiet do:");
  u8g2.setCursor(80, 28);
  u8g2.print(temp);
  u8g2.print("C");

  u8g2.drawStr(0, 44, "Do am:");
  u8g2.setCursor(80, 44);
  u8g2.print(humi);
  u8g2.print("%");

  u8g2.drawStr(0, 60, "Den:");
  u8g2.setCursor(80, 60);
  u8g2.print(ledState ? "ON" : "OFF");

  u8g2.sendBuffer();

  // ===== SERIAL =====
  Serial.print("Temp: ");     
  Serial.print(temp);
  Serial.print(" | Humi: ");
  Serial.print(humi);
  Serial.print(" | Den: ");
  Serial.println(ledState ? "ON" : "OFF");

  delay(10000);
}