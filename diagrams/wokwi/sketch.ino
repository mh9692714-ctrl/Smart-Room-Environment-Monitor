#include <DHT.h>

#define DHT_PIN 4
#define GAS_PIN 34
#define PIR_PIN 27
#define LED_PIN 25
#define BUZZER_PIN 26

#define DHT_TYPE DHT22

DHT dht(DHT_PIN, DHT_TYPE);

void setup() {
  Serial.begin(115200);

  dht.begin();

  pinMode(GAS_PIN, INPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(LED_PIN, HIGH);
  tone(BUZZER_PIN, 1000);

  delay(1000);

  digitalWrite(LED_PIN, LOW);
  noTone(BUZZER_PIN);

  Serial.println("Smart Room Monitor Started");
}

void loop() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  int gas = analogRead(GAS_PIN);
  bool motion = digitalRead(PIR_PIN);

  digitalWrite(LED_PIN, motion);

  if (motion) {
    tone(BUZZER_PIN, 1000);
  } else {
    noTone(BUZZER_PIN);
  }

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  Serial.print("Gas ADC: ");
  Serial.println(gas);

  Serial.print("Motion: ");
  Serial.println(motion ? "DETECTED" : "NONE");

  Serial.println("--------------------");

  delay(2000);
}