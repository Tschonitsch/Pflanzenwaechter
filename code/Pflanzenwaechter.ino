/*
______  __ _                                                  _     _            
| ___ \/ _| |                                                | |   | |           
| |_/ / |_| | __ _ _ __  _______ _ ____      ____ _  ___  ___| |__ | |_ ___ _ __ 
|  __/|  _| |/ _` | '_ \|_  / _ \ '_ \ \ /\ / / _` |/ _ \/ __| '_ \| __/ _ \ '__|
| |   | | | | (_| | | | |/ /  __/ | | \ V  V / (_| |  __/ (__| | | | ||  __/ |   
\_|   |_| |_|\__,_|_| |_/___\___|_| |_|\_/\_/ \__,_|\___|\___|_| |_|\__\___|_|   

                         PROJECT OVERVIEW
----------------------------------------------------------------

INPUTS:
  Sensors:
    - Soil moisture sensor
    - Light sensor (LDR)

  Controls:
    - 4 buttons for user interface navigation
      - UP
      - DOWN
      - OK
      - INTERRUPT

OUTPUTS:
  Display:
    - LCD display (16x2)

  Actuators:
    - LED (turns on when it gets dark)
    - Speaker / Buzzer (warning signal when soil is too dry)
    - Water pump

USER INTERFACE (UI):

  1. Main Menu
     - Display current sensor readings
     - Selection between two menu options

  2. Settings
     - Adjust soil moisture threshold
     - Adjust brightness threshold

  3. Monitoring
     - Display current soil moisture level
     - Display current brightness level

----------------------------------------------------------------
*/

// ---------- ----------

// ---------- Libraries ----------
#include <Adafruit_LiquidCrystal.h>
// ---------- Libraries ----------

// ---------- LCD Display ----------
Adafruit_LiquidCrystal lcd(0);
// ---------- LCD Display ----------

// ---------- Sensors ----------
// -- Analog Inputs --
const byte BODEN_PIN = A0;
const byte LDR_PIN = A2;
const byte POTI_PIN = A3;
// ---------- Sensors ----------

// ---------- Buttons ----------
// -- Digital Inputs --
const byte TASTER_HOCH = 4;
const byte TASTER_RUNTER = 2;
const byte TASTER_OK = 3;
// ---------- Buttons ----------

// ---------- Outputs ----------
// -- LED and Buzzer --
const byte LED_PIN = 9;
const byte SUMMER_PIN = 11;
// ---------- Outputs ----------

// ---------- Calibration ----------
// -- Soil Moisture Sensor --
const int BODEN_TROCKEN = 0;
const int BODEN_NASS = 539;

// -- Light Sensor (LDR) --
const int LICHT_DUNKEL = 54;
const int LICHT_HELL = 974;
// ---------- Calibration ----------

// ---------- Thresholds ----------
// -- Default Values in Percent --
int feuchteGrenze = 35;
int lichtGrenze = 30;
// ---------- Thresholds ----------

/* ---------- Menu Control ----------
   -- Menu Positions --
   0 = Main Menu
   1 = Set Moisture Level
   2 = Set Brightness Level */
byte menue = 0;
byte auswahl = 0;
// ---------- Menu Control ----------

// ---------- Time Control ----------
// -- Time of the Last Display Update --
unsigned long letzteAnzeige = 0;
// ---------- Time Control ----------

// Tasterentprellung
bool tasteGedrueckt(byte pin) {
  static byte letzterWert[20] = {};
  static byte stabilerWert[20] = {};
  static unsigned long wechselZeit[20] = {};

  byte aktuell = digitalRead(pin);

  if (aktuell != letzterWert[pin]) {
    letzterWert[pin] = aktuell;
    wechselZeit[pin] = millis();
  }

  if (millis() - wechselZeit[pin] >= 30 &&
      aktuell != stabilerWert[pin]) {
    stabilerWert[pin] = aktuell;

    if (stabilerWert[pin] == LOW) {
      return true;
    }
  }

  return false;
}

// LCD-Zeile schreiben
void zeile(byte nr, String text) {
  lcd.setCursor(0, nr);

  if (text.length() > 16) {
    text = text.substring(0, 16);
  }

  lcd.print(text);

  for (byte i = text.length(); i < 16; i++) {
    lcd.print(' ');
  }
}

void setup() {
  pinMode(BODEN_PIN, INPUT);
  pinMode(LDR_PIN, INPUT);
  pinMode(POTI_PIN, INPUT);

  pinMode(TASTER_HOCH, INPUT_PULLUP);
  pinMode(TASTER_RUNTER, INPUT_PULLUP);
  pinMode(TASTER_OK, INPUT_PULLUP);

  pinMode(LED_PIN, OUTPUT);
  pinMode(SUMMER_PIN, OUTPUT);

  lcd.begin(16, 2);

  zeile(0, "Pflanzen-System");
  zeile(1, "Starte...");
  delay(1200);
}

void loop() {
  // Sensoren lesen
  int bodenRaw = analogRead(BODEN_PIN);
  int lichtRaw = analogRead(LDR_PIN);

  // Feuchtigkeit: 0 = trocken, 539 = nass
  int feuchtigkeit = map(
    bodenRaw,
    BODEN_TROCKEN,
    BODEN_NASS,
    0,
    100
  );
  feuchtigkeit = constrain(feuchtigkeit, 0, 100);

  // Helligkeit: 54 = dunkel, 974 = hell
  int helligkeit = map(
    lichtRaw,
    LICHT_DUNKEL,
    LICHT_HELL,
    0,
    100
  );
  helligkeit = constrain(helligkeit, 0, 100);

  // Taster lesen
  bool hoch = tasteGedrueckt(TASTER_HOCH);
  bool runter = tasteGedrueckt(TASTER_RUNTER);
  bool ok = tasteGedrueckt(TASTER_OK);

  // EBENE 1: Hauptmenue
  if (menue == 0) {
    if (hoch) {
      auswahl = 0;
    }

    if (runter) {
      auswahl = 1;
    }

    if (ok) {
      menue = auswahl + 1;
    }
  }

  // EBENE 2: Grenzwerte einstellen
  else {
    if (hoch) {
      if (menue == 1 && feuchteGrenze < 100) {
        feuchteGrenze++;
      }

      if (menue == 2 && lichtGrenze < 100) {
        lichtGrenze++;
      }
    }

    if (runter) {
      if (menue == 1 && feuchteGrenze > 0) {
        feuchteGrenze--;
      }

      if (menue == 2 && lichtGrenze > 0) {
        lichtGrenze--;
      }
    }

    // OK: zurueck zum Hauptmenue
    if (ok) {
      menue = 0;
    }
  }

  // LED bei zu geringer Helligkeit
  if (helligkeit < lichtGrenze) {
    digitalWrite(LED_PIN, HIGH);
  } else {
    digitalWrite(LED_PIN, LOW);
  }

  // Summer bei zu trockener Erde
  if (feuchtigkeit < feuchteGrenze) {
    tone(SUMMER_PIN, 2000);
  } else {
    noTone(SUMMER_PIN);
  }

  // LCD aktualisieren
  if (millis() - letzteAnzeige >= 200) {
    letzteAnzeige = millis();

    if (menue == 0) {
      zeile(0, "F:" + String(feuchtigkeit) +
            "% L:" + String(helligkeit) + "%");

      if (auswahl == 0) {
        zeile(1, ">Feuchtigkeit");
      } else {
        zeile(1, ">Helligkeit");
      }
    }

    if (menue == 1) {
      zeile(0, "Feuchte:" +
            String(feuchtigkeit) + "%");
      zeile(1, "Grenze:" +
            String(feuchteGrenze) + "%");
    }

    if (menue == 2) {
      zeile(0, "Licht:" +
            String(helligkeit) + "%");
      zeile(1, "Grenze:" +
            String(lichtGrenze) + "%");
    }
  }
}

