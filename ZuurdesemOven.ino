#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h> // Nodig voor de log() berekening

#define SCREEN_WIDTH 128 // OLED display breedte in pixels
#define SCREEN_HEIGHT 32 // OLED display hoogte in pixels

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Pinnen
const int ntcPin = A0; // Spanningsdeler NTC (aan GND)
const int potPin = A1; // Potmeter voor gewenste temperatuur

// --- KALIBRATIE & NTC INSTELLINGEN ---
const float vasteWeerstand   = 10000.0; // Meet je 10k weerstand na met multimeter voor extra nauwkeurigheid
const float ntcNominaal      = 10000.0; // Weerstand van NTC bij 25°C (meestal 10000 ohm)
const float tempNominaal     = 25.0;    // Nominale temperatuur (25°C)
const float bCoefficient     = 3950.0;  // B-waarde van de NTC (standaard 3950, soms 3435 of 3977)
const float kalibratieOffset = 0.0;     // Pas dit aan (+/- graden) om gelijk te trekken met een referentie-thermometer

void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  
  display.clearDisplay();
  display.setTextSize(2);              // 16 pixels hoog per regel (past 2x op 32px)
  display.setTextColor(WHITE, BLACK);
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

  // Voorkom delen door nul bij losse draad
  if (gemiddeldeADC >= 1022.0) gemiddeldeADC = 1022.0;
  if (gemiddeldeADC <= 1.0)    gemiddeldeADC = 1.0;

  // 3. Bereken de actuele weerstand van de NTC
  // Schakeling: +5V --- [10k] --- A0 --- [NTC] --- GND
  float weerstandNTC = vasteWeerstand / ((1023.0 / gemiddeldeADC) - 1.0);

  // 4. Reken weerstand om naar temperatuur via B-parameter formule
  float steinhart;
  steinhart = weerstandNTC / ntcNominaal;          // (R / R0)
  steinhart = log(steinhart);                      // ln(R / R0)
  steinhart /= bCoefficient;                       // 1/B * ln(R / R0)
  steinhart += 1.0 / (tempNominaal + 273.15);      // + (1 / T0 in Kelvin)
  steinhart = 1.0 / steinhart;                     // Inverteer naar Kelvin
  float gemetenTemp = steinhart - 273.15;          // Omrekenen naar Celsius

  // Pas de kalibratie-offset toe
  gemetenTemp += kalibratieOffset;

  // 5. Toon op OLED display
  display.clearDisplay();

  // Bovenste regel: Ingestelde temperatuur (bijv. "Set: 22.5°")
  display.setCursor(0, 0);
  display.print("Set: ");
  display.print(ingesteldeTemp, 1);
  display.print((char)247); // Graden-symbool (°)

  // Onderste regel: Gemeten temperatuur (bijv. "Temp:21.8°")
  display.setCursor(0, 16);
  display.print("Temp:");
  display.print(gemetenTemp, 1);
  display.print((char)247); // Graden-symbool (°)

  display.display();
  
  delay(100);
}
