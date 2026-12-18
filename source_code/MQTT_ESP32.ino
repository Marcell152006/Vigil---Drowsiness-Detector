
#include <WiFi.h>
#include <PubSubClient.h>

// WiFi Raspberry Pi
const char* WIFI_SSID = "Drowsiness-System";
const char* WIFI_PASSWORD = "";

// MQTT Raspberry Pi
const char* MQTT_SERVER = "10.42.0.1";
const int MQTT_PORT = 1883;

const char* MQTT_TOPIC = "car/hazard";

// LED hazard
#define LED_LEFT  19
#define LED_RIGHT 20

WiFiClient espClient;
PubSubClient mqtt(espClient);

bool hazardActive = false;
bool ledState = false;

unsigned long previousMillis = 0;
const unsigned long blinkInterval = 500;

// Menerima pesan MQTT
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;

  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("MQTT Message: ");
  Serial.println(message);

  if (message == "ON") {
    hazardActive = true;
    Serial.println("HAZARD ON");
  }
  else if (message == "OFF") {
    hazardActive = false;
    ledState = false;

    digitalWrite(LED_LEFT, LOW);
    digitalWrite(LED_RIGHT, LOW);

    Serial.println("HAZARD OFF");
  }
}

// Koneksi WiFi
void connectWiFi() {
  Serial.print("Connecting to WiFi");

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");
  Serial.print("ESP32 IP: ");
  Serial.println(WiFi.localIP());
}

// Koneksi MQTT
void reconnectMQTT() {
  while (!mqtt.connected()) {
    Serial.print("Connecting to MQTT...");

    String clientId = "ESP32-Hazard-";
    clientId += String((uint32_t)ESP.getEfuseMac(), HEX);

    if (mqtt.connect(clientId.c_str())) {
      Serial.println("Connected!");

      mqtt.subscribe(MQTT_TOPIC);
      Serial.println("Subscribed to car/hazard");
    }
    else {
      Serial.print("Failed, state: ");
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(LED_LEFT, OUTPUT);
  pinMode(LED_RIGHT, OUTPUT);

  digitalWrite(LED_LEFT, LOW);
  digitalWrite(LED_RIGHT, LOW);

  connectWiFi();

  mqtt.setServer(MQTT_SERVER, MQTT_PORT);
  mqtt.setCallback(mqttCallback);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqtt.connected()) {
    reconnectMQTT();
  }

  mqtt.loop();

  // Blink hazard tanpa delay
  if (hazardActive) {
    unsigned long currentMillis = millis();

    if (currentMillis - previousMillis >= blinkInterval) {
      previousMillis = currentMillis;

      ledState = !ledState;

      digitalWrite(LED_LEFT, ledState);
      digitalWrite(LED_RIGHT, ledState);
    }
  }
}
