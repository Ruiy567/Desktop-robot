void setup() {
  Serial.begin(115200);   // ouvre la liaison série à 115200 bauds
  delay(1000);            // laisse le temps à l'ordinateur de se connecter
  Serial.println("Bonjour, je suis le robot !");
}

void loop() {
  static unsigned long compteur = 0;
  Serial.print("Compteur : ");
  Serial.println(compteur);
  compteur++;
  delay(1000);
}