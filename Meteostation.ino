#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>
#include <WiFiManager.h> 

String apiKey = "fe004823516183c429297030e93eca67";
String city1 = "Senj,HR";
String city2 = "Seia,PT";

LiquidCrystal_I2C lcd(0x26, 16, 2);

// Empty drop (< 30%)
byte dropEmpty[8] = {0b00100,0b00100,0b01010,0b01010,0b10001,0b10001,0b10001,0b011110}; // ID 1
// Half of drop (30-60%)
byte dropMid[8]   = {0b00100,0b00100,0b01010,0b01010,0b10001,0b11111,0b11111,0b01110}; // ID 2
// Degree symbol
byte degree[8]    = {0b00110,0b01001,0b01001,0b00110,0b00000,0b00000,0b00000,0b00000}; // ID 3
// More than half of drop (60-85%)
byte dropHigh[8]  = {0b00100,0b00100,0b01010,0b01110,0b11111,0b11111,0b11111,0b01110}; // ID 4
// Full drop (> 85%)
byte dropFull[8]  = {0b00100,0b00100,0b01110,0b01110,0b11111,0b11111,0b11111,0b01110}; // ID 5

void setup() {
  Serial.begin(115200);
  lcd.init();
  lcd.backlight();

  lcd.createChar(1, dropEmpty);
  lcd.createChar(2, dropMid);
  lcd.createChar(3, degree);
  lcd.createChar(4, dropHigh);
  lcd.createChar(5, dropFull);
  lcd.setCursor(0, 0);

  lcd.print("WiFi Config...");
  
  WiFiManager wm;
  if(!wm.autoConnect("Meteo-Setup")) {
    lcd.clear();
    lcd.print("Setup Failed");
    delay(3000);
    ESP.restart();
  }

  lcd.clear();
  lcd.print("Connected!");
  delay(1500);
}

void displayWeather(String cityName, int row, String label) {
  WiFiClient client;
  HTTPClient http;
  String url = "http://api.openweathermap.org/data/2.5/weather?q=" + cityName + "&appid=" + apiKey + "&units=metric";
  
  http.begin(client, url);
  int httpCode = http.GET();
  
  if (httpCode > 0) {
    JsonDocument doc;
    deserializeJson(doc, http.getString());
    float t = doc["main"]["temp"];
    int h = doc["main"]["humidity"];
    
    lcd.setCursor(0, row);

    lcd.print(label + ": ");
    
    // Temperature output
    lcd.print(t > 0 ? "+" : "");
    lcd.print(t, 1);
    lcd.write(3); // Degree symbol
    lcd.print(" ");
    
    // Display drop icon based on humidity levels
    if (h < 30) {
      lcd.write(1); // Empty
    } else if (h < 60) {
      lcd.write(2); // Filled at the bottom
    } else if (h < 85) {
      lcd.write(4); // Filled above middle
    } else {
      lcd.write(5); // Full
    }
    
    // Trailing spaces are needed to clear old values if the new ones are shorter
    lcd.print(String(h) + "%  "); 
  }
  http.end();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    displayWeather(city1, 0, "Sen");
    displayWeather(city2, 1, "Sei");
  } else {
    lcd.clear();
    lcd.print("WiFi Lost");
  }
  delay(600000); // Wait 10 minutes
}