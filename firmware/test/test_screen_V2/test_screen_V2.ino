// Deux yeux qui clignent à intervalles aléatoires

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

#define TFT_DC  4
#define TFT_RST 5

Adafruit_ST7789 tft = Adafruit_ST7789(-1, TFT_DC, TFT_RST);

// Canvas : une image 240x240 en mémoire, où on dessine avant d'afficher
GFXcanvas16 canvas(240, 240);

// Géométrie des yeux (en pixels)
const int EYE_W = 70;        // largeur d'un œil
const int EYE_H = 100;       // hauteur d'un œil ouvert
const int EYE_Y = 120;       // hauteur du centre des yeux
const int LEFT_X  = 65;      // position horizontale de l'œil gauche
const int RIGHT_X = 175;     // position horizontale de l'œil droit
const int RADIUS  = 25;      // arrondi des coins

const unsigned long BLINK_DURATION = 250;  // durée d'un clignement (ms)

// État du clignement
bool blinking = false;                   // est-on en train de cligner ?
unsigned long blinkStart = 0;            // heure du début du clignement
unsigned long nextBlink = 2000;          // heure du prochain clignement
int lastHeight = -1;                     // dernière hauteur dessinée

// Dessine les deux yeux avec la hauteur donnée et les envoie à l'écran
void drawEyes(int h) {
  canvas.fillScreen(ST77XX_BLACK);       // fond noir (dans la mémoire)
  // fillRoundRect(x, y, largeur, hauteur, rayon, couleur) : x,y = coin haut-gauche
  canvas.fillRoundRect(LEFT_X  - EYE_W / 2, EYE_Y - h / 2, EYE_W, h, RADIUS, ST77XX_CYAN);
  canvas.fillRoundRect(RIGHT_X - EYE_W / 2, EYE_Y - h / 2, EYE_W, h, RADIUS, ST77XX_CYAN);
  // Envoie l'image complète à l'écran
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 240, 240);
}

void setup() {
  Serial.begin(115200);
  tft.init(240, 240, SPI_MODE3);
}

void loop() {
  unsigned long now = millis();          // temps écoulé depuis le démarrage (ms)
  int h = EYE_H;                         // par défaut : yeux ouverts

  // Début d'un clignement si l'heure prévue est atteinte
  if (!blinking && now >= nextBlink) {
    blinking = true;
    blinkStart = now;
  }

  if (blinking) {
    unsigned long t = now - blinkStart;  // temps écoulé depuis le début du clignement
    if (t >= BLINK_DURATION) {
      blinking = false;                  // clignement terminé
      nextBlink = now + random(2000, 5000);  // prochain dans 2 à 5 secondes
    } else {
      float p = (float)t / BLINK_DURATION;   // progression de 0 à 1 (genre 0.27)
      float openness = fabs(1.0 - 2.0 * p);  // 1 → 0 → 1 : ferme puis rouvre (fabs donne l'absolu donc de -1 à 1 donne de 1 à 0 à 1)
      h = max(6, (int)(EYE_H * openness));   // jamais moins de 6 px, donne la hauteur proportionnelle
    }
  }

  // On ne redessine que si la hauteur a changé
  if (h != lastHeight) {
    drawEyes(h);
    lastHeight = h;
  }
}