#define BLYNK_TEMPLATE_ID "TM----------Zb"
#define BLYNK_TEMPLATE_NAME "IoT Smart Garden"

#include <LiquidCrystal_I2C.h>
#define BLYNK_PRINT Serial
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>

LiquidCrystal_I2C lcd(0x3F, 16, 2);

char auth[] = "vuv---------------------l_23";
char ssid[] = "B--V";
char pass[] = "1-----11";

DHT dht(D4, DHT11);
BlynkTimer timer;

// pins
#define SOIL_PIN A0
#define PIR_PIN D5
#define RELAY_PIN D1       // Relay IN
#define BUTTON_PIN D7
#define PUMP_LED D0        // Physical LED

#define V_RELAY V12
#define V_PUMP_LED V7

bool RELAY_ACTIVE_LOW = true; // MOST relay modules

int pumpState = 0; // 0=OFF, 1=ON
int lastBtn = HIGH;

//--------------------------

void setPump(bool on) {
  pumpState = on ? 1 : 0;

  // relay control
  if (RELAY_ACTIVE_LOW)
    digitalWrite(RELAY_PIN, pumpState ? LOW : HIGH);
  else
    digitalWrite(RELAY_PIN, pumpState ? HIGH : LOW);

  // physical LED
  digitalWrite(PUMP_LED, pumpState ? HIGH : LOW);

  // Blynk LED
  Blynk.virtualWrite(V_PUMP_LED, pumpState);

  Serial.println(pumpState ? "Pump ON" : "Pump OFF");
}

//--------------------------

void setup() {
  Serial.begin(9600);
  lcd.begin();
  lcd.backlight();

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(PUMP_LED, OUTPUT);

  setPump(false); // start OFF

  pinMode(PIR_PIN, INPUT);

  Blynk.begin(auth, ssid, pass, "blynk.cloud", 80);
  dht.begin();

  timer.setInterval(2000L, []() {
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    if (!isnan(h) && !isnan(t)) {
      Blynk.virtualWrite(V0, t);
      Blynk.virtualWrite(V1, h);
      lcd.setCursor(0,0);
      lcd.print("T:"); lcd.print(t);
      lcd.setCursor(8,0);
      lcd.print("H:"); lcd.print(h);
    }
  });

  timer.setInterval(1500L, []() {
    int value = analogRead(SOIL_PIN);
    value = map(value, 0, 1024, 0, 100);
    value = (value - 100) * -1;
    Blynk.virtualWrite(V3, value);

    lcd.setCursor(0,1);
    lcd.print("S:");
    lcd.print(value);
    lcd.print("  ");
  });

  timer.setInterval(200L, []() {
    int btn = digitalRead(BUTTON_PIN);
    if (btn == LOW && lastBtn == HIGH) {
      setPump(!pumpState);
      Blynk.virtualWrite(V_RELAY, pumpState);
    }
    lastBtn = btn;
  });
}

//--------------------------

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V_RELAY);
}

BLYNK_WRITE(V_RELAY) {
  int v = param.asInt();
  setPump(v);
}

//--------------------------

void loop() {
  Blynk.run();
  timer.run();
}
