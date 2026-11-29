#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128 // OLED display width, in pixels
#define SCREEN_HEIGHT 32 // OLED display height, in pixels

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

const int sensorPin = A0; // De analoge input pin

void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }
  
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE, BLACK);
}

void loop() {
  // 1. Lees de ruwe waarde uit (0 - 1023)
  int ruweWaarde = analogRead(sensorPin);
  
  // 2. Reken om naar spanning (0.00 - 5.00 Volt)
  float spanning = ruweWaarde * (5.0 / 1023.0);

  // 3. Toon op het display
  display.clearDisplay();      // Maakt het scherm eerst helemaal schoon
  display.setCursor(0, 0);     // Zet cursor linksboven
  display.println("Spanning:");
  
  display.print(spanning, 2);  // Toont de spanning met 2 decimalen
  display.println(" V");
  
  display.display();           // Ververs het scherm
  
  delay(500);                  // Wacht een halve seconde voor de volgende meting
}
