// air monitoring system with movement using ir signal

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <IRremote.h>

const int recv_pin = 3;
#define sensor A0
#define DHTPIN 0

// Motor pins
const int A = 2;   // left forward
const int B = 14;  // left reverse
const int C = 12;  // right forward
const int D = 13;  // right reverse

IRrecv irrecv(recv_pin);
decode_results results;

unsigned long lastSignalTime = 0;
unsigned long lastCode = 0;
String currentAction = "STOP";

#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

int gasLevel = 0;  //int variable for gas level
String quality = "";

#define SCREEN_WIDTH 128     // OLED display width, in pixels
#define SCREEN_HEIGHT 64     // OLED display height, in pixels
#define OLED_RESET -1        // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C  ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

void stopAll() {
  digitalWrite(A, LOW);
  digitalWrite(B, LOW);
  digitalWrite(C, LOW);
  digitalWrite(D, LOW);
  if (currentAction != "STOP") {
    Serial.println("STOP");
    currentAction = "STOP";
  }
}

void air_sensor() {
  gasLevel = analogRead(sensor);

  if (gasLevel < 380) {
    quality = "  GOOD!";
  } else if (gasLevel > 380 && gasLevel < 450) {
    quality = "  Poor!";
  } else if (gasLevel > 450 && gasLevel < 550) {
    quality = " Bad!";
  } else if (gasLevel > 550 && gasLevel < 1000) {
    quality = "Toxic!";
  } else {
    quality = " Toxic";
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.setTextColor(WHITE);
  display.print("AIR QUALITY:");
  display.setTextSize(2);
  display.setCursor(0, 13);
  display.print(gasLevel);
  display.setCursor(35, 13);
  display.print(quality);
  display.display();
}

void x() {
  float humidity = dht.readHumidity();
  float temperature = dht.readTemperature();  // Celsius
  float tempF = dht.readTemperature(true);    // Fahrenheit

  if (isnan(humidity) || isnan(temperature)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);

  // ---------- HUMIDITY (Row 1) ----------
  display.setCursor(0, 42);
  display.print("HUM :");
  display.setCursor(35, 42);
  display.print(humidity);
  display.print(" %");

  // ---------- TEMPERATURE °C (Row 2) ----------
  display.setCursor(0, 55);
  display.print("TEMP :");
  display.setCursor(40, 55);
  display.print(temperature);
  display.print("C,");

  // ---------- TEMPERATURE °F (Row 3) ----------
  display.setCursor(86, 55);  // stays inside 124px width
  display.print(tempF);
  display.print("F");

  display.display();
}

void moveForward() {
  digitalWrite(B, HIGH);
  digitalWrite(D, HIGH);
  if (currentAction != "FORWARD") {
    Serial.println("FORWARD");
    currentAction = "FORWARD";
  }
}

void moveReverse() {
  digitalWrite(A, HIGH);
  digitalWrite(C, HIGH);
  if (currentAction != "REVERSE") {
    Serial.println("REVERSE");
    currentAction = "REVERSE";
  }
}

void turnRight() {
  digitalWrite(D, HIGH);
  if (currentAction != "RIGHT") {
    Serial.println("RIGHT");
    currentAction = "RIGHT";
  }
}

void turnLeft() {
  digitalWrite(B, HIGH);
  if (currentAction != "LEFT") {
    Serial.println("LEFT");
    currentAction = "LEFT";
  }
}

void y() {

  if (irrecv.decode(&results)) {
    unsigned long code = results.value;
    Serial.print("IR Code: ");
    Serial.println(code, HEX);
    lastSignalTime = millis();  // We received something → button is still pressed
    if (code != 0xFFFFFFFF) {
      lastCode = code;  // Store last real command
    }
    // ---------- CHECK BUTTON PRESSED / HOLD ----------
    if (lastCode == 0x1FE1CE3) {  // FORWARD
      moveForward();
    } else if (lastCode == 0x1FE02FD) {  // REVERSE
      moveReverse();
    } else if (lastCode == 0x1FE9C63) {  // RIGHT
      turnRight();
    } else if (lastCode == 0x1FEEC13) {  // LEFT
      turnLeft();
    }
    irrecv.resume();
  }
  // ---------- STOP WHEN BUTTON RELEASED ----------
  if (millis() - lastSignalTime > 150) {
    stopAll();
    lastCode = 0;
  }
}

void setup() {
  Serial.begin(9600);
  display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  display.clearDisplay();

  dht.begin();

  pinMode(sensor, INPUT);
  pinMode(A, OUTPUT);
  pinMode(B, OUTPUT);
  pinMode(C, OUTPUT);
  pinMode(D, OUTPUT);

  irrecv.enableIRIn();
  stopAll();
}

void loop() {
  air_sensor();
  x();
  y();
}