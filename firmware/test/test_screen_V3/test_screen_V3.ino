// Yeux animés : expressions, regard, clignements, mode « fou »

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <SPI.h>

#define TFT_DC  4
#define TFT_RST 5
Adafruit_ST7789 tft = Adafruit_ST7789(-1, TFT_DC, TFT_RST);
GFXcanvas16 canvas(240, 240);          // image en mémoire, envoyée d'un bloc à l'écran

// ---------- Géométrie ----------
const int EYE_W   = 80;                // largeur d'un œil
const int EYE_Y   = 120;               // hauteur du centre des yeux
const int LEFT_X  = 62;                // centre de l'œil gauche
const int RIGHT_X = 178;               // centre de l'œil droit
const int RADIUS  = 28;                // arrondi des coins
const uint16_t LIGHT_BLUE = 0x64BF;    // bleu clair (format 565)

// ---------- Les expressions ----------
// Une expression = un ensemble de nombres. Pour en créer une, ajoute une ligne.
struct Expression {
  float eyeH;        // hauteur de l'œil
  float lidInner;    // paupière du haut, côté nez (pixels)
  float lidOuter;    // paupière du haut, côté extérieur
  float cheek;       // paupière du bas qui monte (joues)
  float pupilR;      // rayon de la pupille
  uint16_t color;    // couleur de l'œil
};

enum { NEUTRAL, HAPPY, SURPRISED, ANGRY, SAD, SLEEPY, NB_EXPR };

const Expression EXPR[NB_EXPR] = {
  // eyeH  inner outer cheek pupil color
  {  100,    0,    0,    0,   16,  ST77XX_CYAN   },   // NEUTRAL
  {  100,    0,    0,   50,   18,  ST77XX_GREEN  },   // HAPPY
  {  120,    0,    0,    0,    8,  ST77XX_YELLOW },   // SURPRISED
  {   90,   50,    8,    0,   14,  ST77XX_RED    },   // ANGRY
  {   90,    6,   45,    0,   18,  LIGHT_BLUE    },   // SAD
  {   90,   40,   40,    0,   14,  ST77XX_ORANGE },   // SLEEPY
};

// ---------- État du programme (mémoire d'un tour à l'autre) ----------
Expression cur = EXPR[NEUTRAL];        // valeurs affichées, elles « rattrapent » la cible
int target = NEUTRAL;                  // expression visée

float lookX = 0, lookY = 0;            // regard actuel (-1 à 1)
float lookTX = 0, lookTY = 0;          // regard visé
float blink = 0;                       // 0 = ouvert, 1 = fermé
bool blinking = false;
unsigned long blinkStart = 0;

unsigned long nextBlink = 1500;        // heures des prochains événements (ms)
unsigned long nextLook  = 1000;
unsigned long nextExpr  = 4000;
unsigned long crazyUntil = 0;          // le mode fou dure jusqu'à cette heure
unsigned long lastFrame = 0;
float angle = 0;                       // angle de rotation des pupilles en mode fou

// Rapproche « current » de « goal » d'une fraction « speed » à chaque appel :
// le mouvement est rapide au début, puis ralentit (animation douce).
float approach(float current, float goal, float speed) {
  return current + (goal - current) * speed;
}

// ---------- Dessin d'un œil ----------
void drawEye(int cx, bool isLeft) {
  int h  = (int)cur.eyeH;
  int x0 = cx - EYE_W / 2 + (int)(lookX * 10);   // l'œil bouge un peu avec le regard
  int y0 = EYE_Y - h / 2 + (int)(lookY * 8);

  // 1. Le corps de l'œil
  canvas.fillRoundRect(x0, y0, EYE_W, h, RADIUS, cur.color);

  // 2. La pupille, qui reste à l'intérieur de l'œil
  int pr = (int)cur.pupilR;
  int px = x0 + EYE_W / 2 + (int)(lookX * (EYE_W / 2 - pr - 6));
  int py = y0 + h / 2 + (int)(lookY * (h / 2 - pr - 6));
  canvas.fillCircle(px, py, pr, ST77XX_BLACK);
  canvas.fillCircle(px + pr / 3, py - pr / 3, pr / 4 + 1, ST77XX_WHITE);  // reflet

  // 3. Paupière du haut : un trapèze noir, tracé avec deux triangles.
  //    Le côté « nez » est à droite pour l'œil gauche, à gauche pour l'œil droit.
  int inner = (int)cur.lidInner;
  int outer = (int)cur.lidOuter;
  if (inner > 0 || outer > 0) {
    int xl = x0 - 1, xr = x0 + EYE_W + 1, yt = y0 - 1;
    int hl = isLeft ? outer : inner;             // hauteur de paupière à gauche
    int hr = isLeft ? inner : outer;             // hauteur de paupière à droite
    canvas.fillTriangle(xl, yt, xr, yt, xr, yt + hr, ST77XX_BLACK);
    canvas.fillTriangle(xl, yt, xr, yt + hr, xl, yt + hl, ST77XX_BLACK);
  }

  // 4. Joues : un grand cercle noir qui monte depuis le bas (yeux souriants)
  int ch = (int)cur.cheek;
  if (ch > 0) {
    canvas.fillCircle(x0 + EYE_W / 2, y0 + h + EYE_W - ch, EYE_W, ST77XX_BLACK);
  }

  // 5. Clignement : deux « rideaux » noirs qui se rejoignent au milieu
  if (blink > 0.01) {
    int cover = (int)(blink * (h / 2 + 2));
    canvas.fillRect(x0 - 1, y0 - 1, EYE_W + 2, cover + 1, ST77XX_BLACK);
    canvas.fillRect(x0 - 1, y0 + h - cover, EYE_W + 2, cover + 2, ST77XX_BLACK);
  }
}

// ---------- Décider et calculer ----------
void update(unsigned long now) {
  // Changement d'expression de temps en temps
  if (now >= nextExpr) {
    int e;
    do { e = random(NB_EXPR); } while (e == target);   // pas deux fois la même
    target = e;
    cur.color = EXPR[target].color;                    // la couleur change d'un coup
    nextExpr = now + random(4000, 8000);
    if (random(100) < 25) {                            // une fois sur quatre : mode fou
      crazyUntil = now + 2000;
      nextLook = crazyUntil;
    }
  }

  // Les valeurs de l'expression rattrapent la cible en douceur
  const Expression &g = EXPR[target];
  cur.eyeH     = approach(cur.eyeH,     g.eyeH,     0.2);
  cur.lidInner = approach(cur.lidInner, g.lidInner, 0.2);
  cur.lidOuter = approach(cur.lidOuter, g.lidOuter, 0.2);
  cur.cheek    = approach(cur.cheek,    g.cheek,    0.2);
  cur.pupilR   = approach(cur.pupilR,   g.pupilR,   0.2);

  // Regard
  bool crazy = (now < crazyUntil);
  if (crazy) {
    angle += 0.5;                       // l'angle augmente à chaque image
    lookTX = cos(angle);                // cos et sin font tourner le point en cercle
    lookTY = sin(angle);
  } else if (now >= nextLook) {
    lookTX = random(-100, 101) / 100.0; // nouvelle direction au hasard
    lookTY = random(-60, 61) / 100.0;
    nextLook = now + random(800, 3000);
  }
  float speed = crazy ? 0.6 : 0.25;
  lookX = approach(lookX, lookTX, speed);
  lookY = approach(lookY, lookTY, speed);

  // Clignement (même principe que ton premier programme)
  if (!blinking && now >= nextBlink) {
    blinking = true;
    blinkStart = now;
  }
  if (blinking) {
    float p = (float)(now - blinkStart) / 180.0;   // progression de 0 à 1
    if (p >= 1.0) {
      blinking = false;
      blink = 0;
      nextBlink = now + random(2000, 5000);
    } else {
      blink = 1.0 - fabs(1.0 - 2.0 * p);           // 0 → 1 → 0 : ferme puis rouvre
    }
  }
}

void setup() {
  Serial.begin(115200);
  tft.init(240, 240, SPI_MODE3);
}

void loop() {
  unsigned long now = millis();
  if (now - lastFrame < 33) return;     // limite à environ 30 images par seconde
  lastFrame = now;

  update(now);                          // décider et calculer

  canvas.fillScreen(ST77XX_BLACK);      // dessiner dans le canvas
  drawEye(LEFT_X, true);
  drawEye(RIGHT_X, false);
  tft.drawRGBBitmap(0, 0, canvas.getBuffer(), 240, 240);   // envoyer à l'écran
}