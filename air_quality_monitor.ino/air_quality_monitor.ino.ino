
#include <ESP8266WiFi.h>
#include <ThingSpeak.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// WiFi Credentials
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ThingSpeak Configuration
unsigned long channelID = YOUR_CHANNEL_ID;
const char* writeAPIKey = "YOUR_WRITE_API_KEY";

// Sensor Pins
#define DHTPIN D4
#define DHTTYPE DHT11

#define MQ2_PIN D5
#define MQ135_PIN A0

// Initialize Sensors
DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);

// WiFi Client
WiFiClient client;

void setup() {
  Serial.begin(115200);

  pinMode(MQ2_PIN, INPUT);

  dht.begin();

  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Air Monitoring");
  lcd.setCursor(0, 1);
  lcd.print("System Starting");

  delay(2000);

  // Connect WiFi
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected!");

  ThingSpeak.begin(client);

  lcd.clear();
  lcd.print("WiFi Connected");
  delay(1500);
}

void loop() {

  // Read Sensors
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();

  int mq135Value = analogRead(MQ135_PIN);
  int mq2Value = digitalRead(MQ2_PIN);

  // Check DHT11
  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("DHT11 Sensor Error");
    delay(2000);
    return;
  }

  // Display on Serial Monitor
  Serial.println("----- Air Quality -----");

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("MQ135 Value: ");
  Serial.println(mq135Value);

  Serial.print("MQ2 Status: ");
  Serial.println(mq2Value);

  // LCD Display
  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Temp:");
  lcd.print(temperature, 1);
  lcd.print("C");

  lcd.setCursor(0, 1);
  lcd.print("Hum:");
  lcd.print(humidity, 0);
  lcd.print("%");

  delay(2000);

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("Air:");
  lcd.print(mq135Value);

  lcd.setCursor(0, 1);

  if (mq2Value == LOW) {
    lcd.print("Gas Detected!");
  } else {
    lcd.print("Gas Not Detected");
  }

  // Upload to ThingSpeak
  if (WiFi.status() == WL_CONNECTED) {

    ThingSpeak.setField(1, mq135Value);
    ThingSpeak.setField(2, mq2Value);
    ThingSpeak.setField(3, temperature);
    ThingSpeak.setField(4, humidity);

    int response = ThingSpeak.writeFields(
      channelID, writeAPIKey
    );

    if (response == 200) {
      Serial.println("ThingSpeak Upload Successful!");
    } else {
      Serial.print("Upload Failed. Error: ");
      Serial.println(response);
    }
  }

  delay(20000);
}
