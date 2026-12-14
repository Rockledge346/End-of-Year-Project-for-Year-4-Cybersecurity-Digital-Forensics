
#include <Wire.h>
#include <Adafruit_BMP085.h>
#include <WiFi.h>
#include <math.h>

// BMP180 connection pins
#define SDA_PIN 8
#define SCL_PIN 9

// Wi-Fi credentials - THIS MUST BE CHANGED BEFORE INITIALISING
const char* WIFI_SSID = "YOUR NETWORK NAME HERE";
const char* WIFI_PASSWORD = "YOUR NETWORK PASSWORD HERE";

// Raspberry Pi IP address - CHANGE THIS AS WELL
IPAddress piAddress(192, 168, ***, ***);

const uint16_t SERVER_PORT = 5000;

// Device Identification
const char* DEVICE_ID = "ESP32_S3";

Adafruit_BMP085 bmp;

uint32_t sequenceNumber = 0;

WiFiClient client;


void connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to Wi-Fi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("Wi-Fi connected");

  Serial.print("ESP32 IP address: ");
  Serial.println(WiFi.localIP());
}


void setup() {

  Serial.begin(115200);
  delay(1500);

  // Search for and initialise BMP180
  Wire.begin(SDA_PIN, SCL_PIN, 100000);

  if (!bmp.begin(BMP085_ULTRAHIGHRES, &Wire)) {
    Serial.println("BMP180 not detected....");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("BMP180 found and connected");

  // Connect to Wi-Fi
  connectWiFi();
}


void loop() {

  // Reconnect to Wi-Fi if disconnected
  if (WiFi.status() != WL_CONNECTED) {
    client.stop();
    connectWiFi();
  }

  // Connect to Raspberry Pi
  if (!client.connected()) {

    client.stop();

    Serial.println("Connecting to Raspberry Pi...");

    if (!client.connect(piAddress, SERVER_PORT)) {
      Serial.println("Connection to Raspberry Pi failed");
      delay(2000);
      return;
    }

    Serial.println("Connected to Raspberry Pi!");
  }

  // Read temperature
  float temperature = bmp.readTemperature();

  if (!isfinite(temperature)) {
    Serial.println("Invalid temperature reading");
    delay(2000);
    return;
  }

  // Convert to tenths of a degree
  int32_t temperatureScaled =
    (int32_t)lroundf(temperature * 10.0f);

  sequenceNumber++;

  // Create JSON telemetry data
  String payload = "{";

  payload += "\"device_id\":\"";
  payload += DEVICE_ID;
  payload += "\",";

  payload += "\"sequence_number\":";
  payload += String(sequenceNumber);
  payload += ",";

  payload += "\"elapsed_ms\":";
  payload += String(millis());
  payload += ",";

  payload += "\"temperature_scaled\":";
  payload += String(temperatureScaled);

  payload += "}";

  // Send this message to Raspberry Pi
  client.println(payload);

  // Local debugging output
  Serial.print("Sent telemetry: ");
  Serial.println(payload);

  delay(2000);
}
