#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>


const char* WIFI_SSID     = "Wokwi-GUEST";   
const char* WIFI_PASSWORD = "";


const char* INFLUX_HOST   = "eu-central-1-1.aws.cloud2.influxdata.com";
const char* INFLUX_ORG    = "Strathmore_University";
const char* INFLUX_BUCKET = "iot-lab";
const char* INFLUX_TOKEN  = "y4HKG7BbfKSI-eFEEfFdkfHdCHCpwkFzesVzvTJRDlOR-OiQ-31W3qnMQB5gwNY5-h2jK-7CxZFqhzTccmhWIg==";


#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

#define MQ5_PIN 34

LiquidCrystal_I2C lcd(0x27, 16, 2);  
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL = 10000; // 10s

void connectWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(300);
    Serial.print(".");
  }
  lcd.clear();
  lcd.print("WiFi Connected");
  delay(1000);
}


float readGasPPM(int raw) {
  float voltage = raw * (3.3 / 4095.0);
  if (voltage <= 0.0) voltage = 0.01; 
  float RS = (3.3 - voltage) / voltage;   
  float R0 = 10.0;                        
  float ratio = RS / R0;
  float ppm = 1000 * pow(ratio, -1.5);    
  return ppm;
}

void sendToInflux(float temp, float hum, float gas) {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();   

  HTTPClient http;
  String url = String("https://") + INFLUX_HOST +
               "/api/v2/write?org=" + INFLUX_ORG +
               "&bucket=" + INFLUX_BUCKET + "&precision=s";

Serial.println("Request URL: " + url);

  http.begin(client, url);
  http.addHeader("Authorization", String("Token ") + INFLUX_TOKEN);
  http.addHeader("Content-Type", "text/plain; charset=utf-8");
  http.addHeader("Accept", "application/json");

  
  String payload = "sensor_data,device=esp32_lab ";
  payload += "temperature=" + String(temp, 2) + ",";
  payload += "humidity=" + String(hum, 2) + ",";
  payload += "gas_ppm=" + String(gas, 2);

  int httpCode = http.POST(payload);
  Serial.printf("Influx write HTTP %d\n", httpCode);
  if (httpCode < 0) {
    Serial.println(http.errorToString(httpCode));
  } else if (httpCode != 204) {
    Serial.println(http.getString());  
  }
  http.end();
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  connectWiFi();
}

void loop() {
  float temp = dht.readTemperature();
  float hum  = dht.readHumidity();
  int gasRaw = analogRead(MQ5_PIN);
  float gasPPM = readGasPPM(gasRaw);

  if (!isnan(temp) && !isnan(hum)) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("T:"); lcd.print(temp, 1);
    lcd.print("C H:"); lcd.print(hum, 0); lcd.print("%");
    lcd.setCursor(0, 1);
    lcd.print("Gas: "); lcd.print(gasPPM, 0); lcd.print("ppm");
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("DHT read error");
  }

  if (millis() - lastSend > SEND_INTERVAL) {
    sendToInflux(temp, hum, gasPPM);
    lastSend = millis();
  }

  delay(2000);
}
