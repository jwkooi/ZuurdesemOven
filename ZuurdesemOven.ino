#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display breedte in pixels
#define SCREEN_HEIGHT 32 // OLED display hoogte in pixels

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int ntcPin = A0; // Spanningsdeler NTC
const int potPin = A1; // Potmeter

void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  
  display.clearDisplay();
  display.setTextSize(2);              // Tekstgrootte 2 = 16 pixels hoog (precies 2 regels op 32px)
  display.setTextColor(WHITE, BLACK);  // Wist oude karakters achter de tekst
}

void loop() {
  // 1. Lees de potmeter uit (A1) en reken om naar gewenst bereik (bijv. 15.0 tot 30.0 graden)
  int ruwePot = analogRead(potPin);
  float ingesteldeWaarde = 15.0 + (ruwePot / 1023.0) * 15.0; // Bereik: 15.0 - 30.0

  // 2. Lees de NTC-spanningsdeler uit (A0) met een gemiddelde van 10 metingen voor stabiliteit
  long totaalNTC = 0;
  for (int i = 0; i < 10; i++) {
    totaalNTC += analogRead(ntcPin);
    delay(2);
  }
  float spanningNTC = (totaalNTC / 10.0) * (5.0 / 1023.0);

  // 3. Toon beide waarden op het OLED-display
  display.clearDisplay();

  // Bovenste regel (Y = 0): Potmeter waarde
  display.setCursor(0, 0);
  display.print("Set: ");
  display.print(ingesteldeWaarde, 1); // 1 decimaal (bijv. 21.5)

  // Onderste regel (Y = 16): NTC spanning
  display.setCursor(0, 16);
  display.print("NTC: ");
  display.print(spanningNTC, 2);      // 2 decimalen (bijv. 2.45)
  display.print("V");

  display.display();
  
  delay(100); // Korte vertraging zodat de potmeter soepel en live reageert
}
