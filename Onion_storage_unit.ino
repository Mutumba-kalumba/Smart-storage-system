#define BLYNK_PRINT Serial

#define BLYNK_TEMPLATE_ID "TMPL3rpZY-PAq"
#define BLYNK_TEMPLATE_NAME "ESP8266 TEST"
#define BLYNK_AUTH_TOKEN "eYxRJXUMqtcwQI8uCP3AYwqAMRU-8cJe"

#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

char ssid[] = "Tutu";
char pass[] = "Akende03";


#define DHTPIN D4
#define DHTTYPE DHT22

#define MQ135_PIN A0
#define RELAY_PIN D5

#define SERVO1_PIN D6
#define SERVO2_PIN D7


#define GAS_CLEAN_MAX 315
#define TEMP_LIMIT 30.0
#define HUM_LIMIT 85.0


DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo servo1;
Servo servo2;

BlynkTimer timer;


float lastTemp = 0;
float lastHum = 0;
int lastGas = 0;

bool alertSent = false;        
String lastAlertMessage = "";  
bool dangerActive = false;


void controlVentilation(float temp, float hum, int gasValue) {

  bool danger = false;
  String reason = "";

  
  if (gasValue > GAS_CLEAN_MAX) {
    danger = true;
    reason = "Gas above 315";
    if (!alertSent) {
      Blynk.logEvent("gas_alert", "Gas level above safe limit");
      alertSent = true;
    }
  }
  else if (temp > TEMP_LIMIT) {
    danger = true;
    reason = "Temp above 30C";
    if (!alertSent) {
      Blynk.logEvent("temperature_alert", "Temperature above 30°C");
      alertSent = true;
    }
  }
  else if (hum > HUM_LIMIT) {
    danger = true;
    reason = "Humidity above 85%";
    if (!alertSent) {
      Blynk.logEvent("humidity_alert", "Humidity above 85%");
      alertSent = true;
    }
  }

  if (danger) {
    digitalWrite(RELAY_PIN, LOW);   
    servo1.write(0);                
    servo2.write(150);

    Blynk.virtualWrite(V3, "ON");
    Blynk.virtualWrite(V4, "OPEN");

    if (lastAlertMessage != reason) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print(reason);
      lcd.setCursor(0, 1);
      lcd.print("Fan ON Vent OPEN");
      lastAlertMessage = reason;
    }
    dangerActive = true;
  }
  
  else {
    digitalWrite(RELAY_PIN, HIGH);  
    servo1.write(150);
    servo2.write(0);

    Blynk.virtualWrite(V3, "OFF");
    Blynk.virtualWrite(V4, "CLOSED");

    
    alertSent = false;

    
    if (!dangerActive) {
      lcd.setCursor(0, 0);
      lcd.print("T:");
      lcd.print(temp, 1);
      lcd.print("C H:");
      lcd.print(hum, 1);
      lcd.print("%    ");

      lcd.setCursor(0, 1);
      lcd.print("Gas:");
      lcd.print(gasValue);
      lcd.print("        ");
    }
    dangerActive = false;
  }
}


void readSensors() {

  lastHum = dht.readHumidity();
  lastTemp = dht.readTemperature();
  lastGas = analogRead(MQ135_PIN);

  Serial.println("------------------");
  Serial.print("Temp: "); Serial.print(lastTemp); Serial.println(" C");
  Serial.print("Humidity: "); Serial.print(lastHum); Serial.println(" %");
  Serial.print("Gas: "); Serial.println(lastGas);

  controlVentilation(lastTemp, lastHum, lastGas);

  
  Blynk.virtualWrite(V0, lastTemp);
  Blynk.virtualWrite(V1, lastHum);
  Blynk.virtualWrite(V2, lastGas);
}


void setup() {
  Serial.begin(9600);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  

  dht.begin();

  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("Onion Storage");
  lcd.setCursor(0, 1);
  lcd.print("System Booting");
  delay(2000);
  lcd.clear();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(3000L, readSensors);
}


void loop() {
  Blynk.run();
  timer.run();
}
