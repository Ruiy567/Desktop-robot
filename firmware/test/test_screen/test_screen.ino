// Affiche un texte sur l'écran ST7789 240x240 (module sans broche CS)

#include <Adafruit_GFX.h>     // dessin : texte, formes, couleurs
#include <Adafruit_ST7789.h>  // pilote de la puce de ton écran
#include <SPI.h>              // bus SPI de l'ESP32

#define TFT_DC  4             // broche Data/Command
#define TFT_RST 5             // broche Reset

// SCK (12) et MOSI (11) sont les broches SPI par défaut de l'ESP32-S3.
// -1 à la place du CS : ton module n'en a pas.
Adafruit_ST7789 tft = Adafruit_ST7789(-1, TFT_DC, TFT_RST);

void setup() {
  Serial.begin(115200);

  // Écran 240x240. Le mode SPI 3 est nécessaire pour les modules sans CS.
  tft.init(240, 240, SPI_MODE3);

  tft.fillScreen(ST77XX_BLACK);    // fond noir
  tft.setTextColor(ST77XX_WHITE);  // texte blanc
  tft.setTextSize(3);              // taille du texte
  tft.setCursor(20, 100);          // position (x, y) en pixels
  tft.println("Bonjour !");

  Serial.println("Ecran initialise");
}

void loop() {
  // Vide pour l'instant : l'écran garde ce qu'on lui a envoyé.
}