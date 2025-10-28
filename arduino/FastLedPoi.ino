#include <FastLED.h>

// --- FastLED Setings
#define NUM_LEDS_PER_STRIP  36
#define LED_TYPE            WS2812B
#define COLOR_ORDER         GRB
#define MAX_ANIMATION_STEPS 256

// --- General Settings
#define LED_BUILTIN         8
#define BTN_BUILTIN         9
#define MAX_VOLTS           5
#define MAX_MILLIAMPS       1000
#define SERIAL_BAUD_RATE    9600
#define SERIAL_BUFFER_SIZE  MAX_ANIMATION_STEPS * NUM_LEDS_PER_STRIP * 6 + 1

CRGB          leds[NUM_LEDS_PER_STRIP];
const int     stripPins[]                   = {3,4};
uint8_t       brightness                    = 100;

// Custom LED Strip solid color config
CRGB          customLedSolidColor           = CRGB::White;
const char*   customLedSolidColorCommand    = "s";
const int     customLedSolidColorDelay      = 100;
bool          customLedSolidColorActive     = true;

// Custom LED Strip animation config
CRGB          customLedAnimation[MAX_ANIMATION_STEPS][NUM_LEDS_PER_STRIP];
const char*   customLedAnimationCommand     = "a";
unsigned int  customLedAnimationSteps       = 0;
unsigned int  customLedAnimationStepDelay   = 100;
bool          customLedAnimationActive      = false;
unsigned int  customLedAnimationCurrentStep = 0;

// template <class T, size_t N> constexpr size_t len(const T(&)[N]) { return N; }

void setup() {
  // Board Setup
  pinMode(BTN_BUILTIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);  
  digitalWrite(LED_BUILTIN, HIGH); // Inversed HIGH and LOW for LED_BUILTIN in ESP32-C3 Super Mini

   // FastLED Setup
  FastLED.addLeds<LED_TYPE, 3, COLOR_ORDER>(leds, NUM_LEDS_PER_STRIP);
  FastLED.addLeds<LED_TYPE, 4, COLOR_ORDER>(leds, NUM_LEDS_PER_STRIP);
  // for (int pin : stripPins) {
  //   FastLED.addLeds<LED_TYPE, pin, COLOR_ORDER>(leds, NUM_LEDS_PER_STRIP);
  // }
  // for (size_t i = 0; i < len(stripPins); i++) {
  //   FastLED.addLeds<LED_TYPE, stripPins[i], COLOR_ORDER>(leds, NUM_LEDS_PER_STRIP);
  // }

  FastLED.setBrightness(brightness);
  FastLED.setMaxPowerInVoltsAndMilliamps(MAX_VOLTS,MAX_MILLIAMPS); 

  // Initialization
  Serial.begin(SERIAL_BAUD_RATE);
  Serial.setRxBufferSize(SERIAL_BUFFER_SIZE);
  delay(1000);
  Serial.println("- - - - - - - - - - - - - - - - -");
  Serial.println("-         FastPOI v0.1b         -");
  Serial.println("-       by BackrndSource        -");
  Serial.println("- - - - - - - - - - - - - - - - -");
  Serial.print("- SERIAL_BUFFER_SIZE: ");
  Serial.print(SERIAL_BUFFER_SIZE);
  Serial.println(" bytes");
  Serial.println("- - - - - - - - - - - - - - - - -");
}

void loop() {

  serialRead();

  if (digitalRead(BTN_BUILTIN) == LOW) {

    Serial.println("--- Button pressed ---");

    digitalWrite(LED_BUILTIN, LOW); // Inversed HIGH and LOW for LED_BUILTIN in ESP32-C3 Super Mini

    customLedAnimationActive = false;
    customLedSolidColorActive = false;

    fill_solid(leds, NUM_LEDS_PER_STRIP, CRGB::Blue);
    FastLED.show();
    delay(100);

  } else {

    digitalWrite(LED_BUILTIN, HIGH); // Inversed HIGH and LOW for LED_BUILTIN in ESP32-C3 Super Mini

    // --- MAIN LOOP
    if (customLedAnimationActive) { 

      // Show current step of Custom LED Animation
      if(customLedAnimationCurrentStep >= customLedAnimationSteps) customLedAnimationCurrentStep=0;
      for(int i = 0; i < NUM_LEDS_PER_STRIP; i++) leds[i] = customLedAnimation[customLedAnimationCurrentStep][i];
      FastLED.show();
      delay(customLedAnimationStepDelay);
      customLedAnimationCurrentStep++;

    } else if (customLedSolidColorActive) { 

      // Show custom solid color
      fill_solid(leds, NUM_LEDS_PER_STRIP, customLedSolidColor);
      FastLED.show();
      delay(customLedSolidColorDelay);

    } else {

      // Wrong configuration
      fill_solid(leds, NUM_LEDS_PER_STRIP, CRGB::Red);
      FastLED.show();
      delay(100);

    }

  }
  // serialPrintLedStripStatus(leds);
  // Serial.println();
}

void serialRead() {
  if (Serial.available() > 0) {
    String incomingString = Serial.readStringUntil('\n');
    
    Serial.println();
    Serial.println("- - - - - - - -");
    Serial.println("Data received:");
    Serial.print("- Length: ");
    Serial.println(incomingString.length());  
    Serial.println("- Data: " + incomingString);
    Serial.print("- Command: ");

    if (incomingString.startsWith(customLedAnimationCommand)) { 
      Serial.println("Set custom animation");
      setCustomAnimationFromString(incomingString.substring(1));
    } else if (incomingString.startsWith(customLedSolidColorCommand)) { 
      Serial.println("Set custom solid color");
      setCustomSolidColorFromString(incomingString.substring(1));
    } else {
      Serial.println("ERROR: No command detected in data received");  
    }
  }
}

void setCustomSolidColorFromString(String incomingString) {
  if (incomingString.length()==6) {
    char ledColor[7];
    incomingString.toCharArray(ledColor, 7); // Transformar string en char array
    customLedSolidColor = strtoul(ledColor, NULL, 16); // Transformar char array en unsigned long hex y asignarlo
    customLedSolidColorActive = true; // Activar el uso de color solido personalizado
    customLedAnimationActive = false; // Desactivar el uso de la animación personalizada

    Serial.print("- Color: ");
    serialPrintLedStatus(customLedSolidColor);
    Serial.println();
    
  } else {
    Serial.println("ERROR: String received is not valid");  
  }
}

void setCustomAnimationFromString(String incomingString) {
  if (((incomingString.length() - 3) % (6 * NUM_LEDS_PER_STRIP) == 0) && (incomingString.length()>0)) {
    
    customLedAnimationSteps = incomingString.length() / 6 / NUM_LEDS_PER_STRIP; // Establecer el número de pasos de la animación personalizada
    customLedAnimationStepDelay = incomingString.substring(0, 3).toInt(); // Establecer delay entre cada paso de la animación
    customLedAnimationActive = true; // Activar el uso de la animación personalizada
    customLedSolidColorActive = false;

    for(int step = 0; step < customLedAnimationSteps; step++) {

      unsigned int stepBeginIndex = step * NUM_LEDS_PER_STRIP * 6 + 3;
      unsigned int stepEndIndex = stepBeginIndex + NUM_LEDS_PER_STRIP * 6;
      String stepString = incomingString.substring(stepBeginIndex, stepEndIndex); // Extraer substring correspondiente al step de la animación

      byte ledPos = 0;
      for(int j = 0; j < NUM_LEDS_PER_STRIP * 6; j+=6) {
        char ledColor[7];
        stepString.substring(j, j+6).toCharArray(ledColor, 7); // Extraer 6 digitos del String y asignarlos a char array
        customLedAnimation[step][ledPos] = strtoul(ledColor, NULL, 16); // Transformar char array en unsigned long hex y asignarlo como color al led
        ledPos++;
      }
    }

    Serial.print("- Steps: ");
    Serial.println(customLedAnimationSteps);
    Serial.print("- Step delay: ");
    Serial.println(customLedAnimationStepDelay);
    Serial.println("- Animation: ");
    serialPrintCustomLedAnimation();
    Serial.println();

  } else {
    Serial.println("ERROR: String received is not valid");  
  }
}

void serialPrintLedStatus(CRGB led) {
  char buffer[13];
  sprintf(buffer, "(%u,%u,%u)", led.red, led.green, led.blue);
  Serial.print(buffer);
}

void serialPrintLedStripStatus(CRGB strip_leds[]) {
  Serial.print("---");
  for(int i = 0; i < NUM_LEDS_PER_STRIP; i++) {
    serialPrintLedStatus(strip_leds[i]);
    Serial.print("-");
  }
  Serial.print("--");
}

void serialPrintCustomLedAnimation() {
  for(int step = 0; step < customLedAnimationSteps; step++) {
    Serial.print("---");
    for(int i = 0; i < NUM_LEDS_PER_STRIP; i++) {
      serialPrintLedStatus(customLedAnimation[step][i]);
      Serial.print("-");
    }
    Serial.println("--");
  }
}