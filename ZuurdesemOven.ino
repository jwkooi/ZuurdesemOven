#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>
#include <RBDdimmer.h> // Zorg dat de RBDdimmer library via ZIP is geïnstalleerd

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- PINNEN ---
const int ntcPin    = A0; // Spanningsdeler NTC (aan GND)
const int potPin    = A1; // Potmeter voor gewenste temperatuur
const int zcPin     = 2;  // Zero-Cross pin van dimmer (verplicht D2 op Nano)
const int dimmerPin = 3;  // PSM pin van dimmer

// Initialiseer de dimmer
dimmerLamp dimmer(dimmerPin);

// --- KALIBRATIE & NTC INSTELLINGEN ---
const float vasteWeerstand   = 10000.0;
const float ntcNominaal      = 10000.0;
const float tempNominaal     = 25.0;
const float bCoefficient     = 3950.0;
const float kalibratieOffset = 0.0;

// --- TEMPERATUURREGELING (P-REGELAAR) ---
// Bepaalt hoe agressief de lampen dimmen vlak bij het doel.
// Bij Kp = 35.0: als het 2°C te koud is -> 70% vermogen; 0.5°C te koud -> 17% vermogen.
const float Kp = 35.0; 

void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE, BLACK);

  // Start de dimmer in normale modus op 0% vermogen
  dimmer.begin(NORMAL_MODE, ON);
  dimmer.setPower(0);
}

void loop() {
  // 1. Lees potmeter uit (A1) -> schaal naar 15.0 - 30.0 °C
  int ruwePot = analogRead(potPin);
  float ingesteldeTemp = 15.0 + (ruwePot / 1023.0) * 15.0;

  // 2. Lees NTC uit (A0) met gemiddelde van 10 samples
  long totaalNTC = 0;
  for (int i = 0; i < 10; i++) {
    totaalNTC += analogRead(ntcPin);
    delay(2);
  }
  float gemiddeldeADC = totaalNTC / 10.0;

  if (gemiddeldeADC >= 1022.0) gemiddeldeADC = 1022.0;
  if (gemiddeldeADC <= 1.0)    gemiddeldeADC = 1.0;

  // 3. Bereken de actuele weerstand en temperatuur van de NTC
  float weerstandNTC = vasteWeerstand / ((1023.0 / gemiddeldeADC) - 1.0);

  float steinhart;
  steinhart = weerstandNTC / ntcNominaal;
  steinhart = log(steinhart);
  steinhart /= bCoefficient;
  steinhart += 1.0 / (tempNominaal + 273.15);
  steinhart = 1.0 / steinhart;
  float gemetenTemp = (steinhart - 273.15) + kalibratieOffset;

  // 4. Bereken het benodigde lampvermogen (0% tot 100%)
  float verschil = ingesteldeTemp - gemetenTemp;
  int vermogen = 0;

  if (verschil > 0) {
    vermogen = (int)(verschil * Kp);
    // Begrens het vermogen tussen 0% en 100%
    if (vermogen > 100) vermogen = 100;
    if (vermogen < 10)  vermogen = 0; // Voorkom zwak flikkeren onder 10%
  } else {
    vermogen = 0; // Doeltemperatuur bereikt of overschreden: lampen uit
  }

  // Stuur het berekende vermogen naar de dimmer
  dimmer.setPower(vermogen);

  // 5. Toon op OLED display
  display.clearDisplay();

  // Bovenste regel: Ingestelde temperatuur
  display.setCursor(0, 0);
  display.print("Set:");
  display.print(ingesteldeTemp, 1);
  display.print((char)247);
  display.print("C");

  // Onderste regel: Gemeten temperatuur
  display.setCursor(0, 16);
  display.print("Tmp:");
  display.print(gemetenTemp, 1);
  display.print((char)247);
  display.print("C");

  display.display();
  
  delay(150);
}
