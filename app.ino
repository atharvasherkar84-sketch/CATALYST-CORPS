#define BLYNK_TEMPLATE_ID "TMPL34w5vbiDg"
#define BLYNK_TEMPLATE_NAME "KrushiMitra"
#define BLYNK_AUTH_TOKEN "UNOttnXcWVltTcK1Hmj_DOnDRc25hZYQ"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>

char ssid[] = "vivo Y28e 5G";
char pass[] = "12345678";

#define MOISTURE_PIN 34
#define PH_PIN 35
#define N_PIN 32
#define P_PIN 33
#define K_PIN 25
#define DHTPIN 27
#define RELAY_PIN 26

DHT dht(DHTPIN, DHT11);
BlynkTimer timer;

int cropType = 0;
String cropName = "Wheat";

int dryThreshold = 2500;
int manualMotor = 0;   // 0 = AUTO , 1 = FORCE ON

// 🌾 Crop selector
BLYNK_WRITE(V9)
{
  cropType = param.asInt();
}

// 🚰 Manual motor button
BLYNK_WRITE(V12)
{
  manualMotor = param.asInt();
}

void updateCrop()
{
  switch (cropType)
  {
    case 0: cropName = "Wheat"; break;
    case 1: cropName = "Rice"; break;
    case 2: cropName = "Tomato"; break;
    case 3: cropName = "Cotton"; break;
  }
}

void sendData()
{
  updateCrop();

  int moistureRaw = analogRead(MOISTURE_PIN);

  int moisturePercent = map(moistureRaw, 4095, 1500, 0, 100);
  moisturePercent = constrain(moisturePercent, 0, 100);

  float voltage = analogRead(PH_PIN) * (3.3 / 4095.0);
  float pH = 7 + ((2.5 - voltage) / 0.18);

  int nitrogen = analogRead(N_PIN);
  int phosphorus = analogRead(P_PIN);
  int potassium = analogRead(K_PIN);
  float temperature = dht.readTemperature();

  // 🌱 SOIL HEALTH AI
  int soilHealth = 0;

  if (pH >= 6 && pH <= 7.5) soilHealth += 25;
  if (moisturePercent > 40 && moisturePercent < 80) soilHealth += 25;
  if (temperature < 35) soilHealth += 25;
  if (nitrogen > 1500 && phosphorus > 1500 && potassium > 1500)
    soilHealth += 25;

  // 💧 IRRIGATION AI (RECOMMENDATION ONLY)
  String irrigationAI;

  if (moistureRaw > dryThreshold)
    irrigationAI = "Soil Dry - Irrigation Needed";
  else
    irrigationAI = "Soil Moisture OK";

  // 🚰 MOTOR CONTROL (AUTO + MANUAL)

  String motorStatus;

  if (manualMotor == 1)
  {
    digitalWrite(RELAY_PIN, LOW);
    motorStatus = "Motor ON (Manual)";
  }
  else
  {
    if (moistureRaw > dryThreshold)
    {
      digitalWrite(RELAY_PIN, LOW);
      motorStatus = "Motor ON (Auto)";
    }
    else
    {
      digitalWrite(RELAY_PIN, HIGH);
      motorStatus = "Motor OFF";
    }
  }

  // 🧪 FERTILIZER AI
  String fertilizerAI = "NPK Balanced";

  if (nitrogen < 1500) fertilizerAI = "Add Urea";
  else if (phosphorus < 1500) fertilizerAI = "Add DAP";
  else if (potassium < 1500) fertilizerAI = "Add MOP";

  // 🌾 SUITABILITY
  String suitability;

  if (soilHealth > 75)
    suitability = cropName + " Highly Suitable";
  else if (soilHealth > 50)
    suitability = cropName + " Moderately Suitable";
  else
    suitability = cropName + " Not Suitable";

  // 📡 SEND TO BLYNK
  Blynk.virtualWrite(V0, moisturePercent);
  Blynk.virtualWrite(V1, pH);
  Blynk.virtualWrite(V2, nitrogen);
  Blynk.virtualWrite(V3, phosphorus);
  Blynk.virtualWrite(V4, potassium);
  Blynk.virtualWrite(V5, temperature);
  Blynk.virtualWrite(V6, irrigationAI);   // ✅ AI text preserved
  Blynk.virtualWrite(V7, fertilizerAI);
  Blynk.virtualWrite(V8, soilHealth);
  Blynk.virtualWrite(V10, motorStatus);
  Blynk.virtualWrite(V11, suitability);

  // SERIAL MONITOR
  Serial.println("------ LIVE DATA ------");
  Serial.print("Moisture %: "); Serial.println(moisturePercent);
  Serial.print("Irrigation AI: "); Serial.println(irrigationAI);
  Serial.print("Motor: "); Serial.println(motorStatus);
}

void setup()
{
  Serial.begin(9600);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);  // motor OFF at boot

  dht.begin();

  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);

  timer.setInterval(3000L, sendData);
}

void loop()
{
  Blynk.run();
  timer.run();
}