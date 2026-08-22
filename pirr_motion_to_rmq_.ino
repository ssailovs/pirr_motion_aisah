#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>

// Definisi Pin
const int PIR_PIN = D5;
const int BUZZER_PIN = D1;
const int LED_PIN = D4;

// Konfigurasi WiFi
const char* WIFI_SSID = "LAB PSTI - IOT WIFI";
const char* WIFI_PASSWORD = "IOTCUYMANTAP2501.";

// Konfigurasi RabbitMQ (MQTT Plugin)
const char* MQTT_SERVER = "195.35.23.135";
const int MQTT_PORT = 1883;
const char* MQTT_USER = "/vh_farelfatur:farel_fatur";
const char* MQTT_PASS = "10102020";
const char* MQTT_TOPIC = "keamanan/pir";

// Konfigurasi Telegram Bot
const String BOT_TOKEN = "8705219042:AAEciy7UjbzKarDyrrGCsuqwk5dm7H9Pzy4"; // Contoh: 123456789:ABCdef...
const String CHAT_ID = "7489983471";     // Contoh: 987654321

WiFiClient espClient;
PubSubClient client(espClient);

int statusGerak = LOW;
int lastStatusGerak = -1;

void setupWiFi() {
  delay(10);
  Serial.println();
  Serial.print("Menghubungkan ke WiFi: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Terhubung! IP: " + WiFi.localIP().toString());
}

void reconnectMQTT() {
  while (!client.connected()) {
    Serial.print("Menghubungkan ke RabbitMQ MQTT...");
    String clientId = "ESP8266Client-" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str(), MQTT_USER, MQTT_PASS)) {
      Serial.println("TERHUBUNG!");
    } else {
      Serial.print("Gagal, rc=");
      Serial.print(client.state());
      Serial.println(" Coba lagi dalam 5 detik...");
      delay(5000);
    }
  }
}

// Fungsi untuk mengirim notifikasi ke Telegram
void sendTelegramMessage(String message) {
  WiFiClientSecure httpsClient;
  httpsClient.setInsecure(); // Mengabaikan verifikasi sertifikat SSL untuk kesederhanaan

  const char* host = "api.telegram.org";
  const int httpsPort = 443;

  if (!httpsClient.connect(host, httpsPort)) {
    Serial.println("[Telegram] Koneksi HTTPS ke Telegram gagal!");
    return;
  }

  String url = "/bot" + BOT_TOKEN + "/sendMessage?chat_id=" + CHAT_ID + "&text=" + message;
  
  httpsClient.print(String("GET ") + url + " HTTP/1.1\r\n" +
                   "Host: " + host + "\r\n" +
                   "Connection: close\r\n\r\n");

  Serial.println("[Telegram] Notifikasi berhasil dikirim.");
}

void setup() {
  Serial.begin(115200);

  pinMode(PIR_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(LED_PIN, LOW);

  setupWiFi();
  client.setServer(MQTT_SERVER, MQTT_PORT);

  Serial.println("Sistem Siap. Menunggu kalibrasi sensor PIR...");
  delay(10000);
}

void loop() {
  if (!client.connected()) {
    reconnectMQTT();
  }
  client.loop();

  statusGerak = digitalRead(PIR_PIN);

  if (statusGerak != lastStatusGerak) {
    if (statusGerak == HIGH) {
      digitalWrite(BUZZER_PIN, HIGH);
      digitalWrite(LED_PIN, HIGH);
      Serial.println("[GERAKAN TERDETEKSI] -> Publish to RMQ & Telegram");

      // 1. Kirim Payload ke RabbitMQ
      client.publish(MQTT_TOPIC, "{\"status\":\"motion_detected\", \"alert\":true}");

      // 2. Kirim Notifikasi ke Telegram
      sendTelegramMessage("%E2%9A%A0%EF%B8%8F%20*PERINGATAN!*%0AGerakan%20terdeteksi%20pada%20sensor%20PIR.");
    } else {
      digitalWrite(BUZZER_PIN, LOW);
      digitalWrite(LED_PIN, LOW);
      Serial.println("[AMAN] -> Publish to RMQ & Telegram");

      // 1. Kirim Payload ke RabbitMQ
      client.publish(MQTT_TOPIC, "{\"status\":\"clear\", \"alert\":false}");

      // 2. Kirim Notifikasi ke Telegram
      sendTelegramMessage("%E2%9C%85%20*AMAN*%0ATidak%20ada%20gerakan%20terdeteksi.");
    }
    lastStatusGerak = statusGerak;
  }

  delay(200);
}