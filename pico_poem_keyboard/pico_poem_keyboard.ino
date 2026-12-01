// Bluetooth keyboard. When a computer connects, type the poem
// into whatever text field is focused. Press BOOTSEL to type it again.

#include <KeyboardBT.h>
#include <PicoBluetoothHID.h>

const char POEM[] =
  "Entangled Silent pairs in quantum haze\n"
  "\n"
  "Particles bound in mystic ways\n"
  "\n"
  "One observes, the other reacts\n"
  "\n"
  "Over distances, no contracts\n"
  "\n"
  "Kinetic dance of wave and form\n"
  "\n"
  "You feel the link, so pure and warm\n";

bool wasConnected = false;

void typePoem() {
  Serial.println("typing poem");
  digitalWrite(LED_BUILTIN, HIGH);
  // Give the host a moment to focus a text field after the link comes up.
  delay(2000);
  if (!PicoBluetoothHID.connected()) {
    Serial.println("disconnected before typing");
    digitalWrite(LED_BUILTIN, LOW);
    return;
  }
  size_t sent = 0;
  for (const char *p = POEM; *p; ++p) {
    if (!PicoBluetoothHID.connected()) {
      Serial.println("lost host while typing");
      break;
    }
    if (*p == '\r') {
      continue;
    }
    if (KeyboardBT.write((uint8_t)*p)) {
      sent++;
    } else {
      Serial.println("key dropped");
    }
  }
  KeyboardBT.releaseAll();
  Serial.print("typed poem chars=");
  Serial.println(sent);
  digitalWrite(LED_BUILTIN, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  KeyboardBT.begin("Pico Poem");
  Serial.println("keyboard Pico Poem");
  Serial.println("waiting for a Bluetooth connection");
}

void loop() {
  const bool connected = PicoBluetoothHID.connected();
  if (connected && !wasConnected) {
    Serial.println("host connected");
    typePoem();
  }
  if (!connected && wasConnected) {
    Serial.println("host disconnected");
    digitalWrite(LED_BUILTIN, LOW);
  }
  wasConnected = connected;

  if (connected && BOOTSEL) {
    typePoem();
    while (BOOTSEL) {
      delay(10);
    }
  }

  if (!connected) {
    digitalWrite(LED_BUILTIN, (millis() / 400) % 2 ? HIGH : LOW);
    static uint32_t lastBeat = 0;
    if (millis() - lastBeat > 3000) {
      lastBeat = millis();
      Serial.println("waiting for a Bluetooth connection");
    }
  }
  delay(20);
}
