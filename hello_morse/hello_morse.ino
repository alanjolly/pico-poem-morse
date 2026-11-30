// Blink a poem in Morse on the Pico W LED and broadcast the same poem
// over BLE. A scanner sees the text scroll past in the device name.
// Dot = 1 unit, dash = 3, gap inside a letter = 1,
// gap between letters = 3, gap between words = 7, gap between lines = 14.

#include <BLE.h>
#include <BluetoothLock.h>
#include <btstack.h>

const char MESSAGE[] =
  "ENTANGLED SILENT PAIRS IN QUANTUM HAZE\n"
  "PARTICLES BOUND IN MYSTIC WAYS\n"
  "ONE OBSERVES, THE OTHER REACTS\n"
  "OVER DISTANCES, NO CONTRACTS\n"
  "KINETIC DANCE OF WAVE AND FORM\n"
  "YOU FEEL THE LINK, SO PURE AND WARM";

// Readable copy sent on the air. Slashes mark the line breaks.
const char BROADCAST[] =
  "Entangled Silent pairs in quantum haze / "
  "Particles bound in mystic ways / "
  "One observes, the other reacts / "
  "Over distances, no contracts / "
  "Kinetic dance of wave and form / "
  "You feel the link, so pure and warm";

const unsigned int UNIT_MS = 200;
const unsigned int ADVERT_MS = 1200;
// Flags take 3 bytes, so a complete local name can hold 26 characters.
const int NAME_LIMIT = 26;
const int SLICE = 23;

BLEService poemService(BLEUUID(String("8c1f0001-1b2a-4c3d-9e5f-6a7b8c9d0e01")));
BLECharacteristic poemText(BLEUUID(String("8c1f0002-1b2a-4c3d-9e5f-6a7b8c9d0e01")), BLERead, "Poem");

int advertIndex = 0;
uint32_t lastAdvertMs = 0;

const char *morseFor(char letter) {
  switch (letter) {
    case 'A': return ".-";
    case 'B': return "-...";
    case 'C': return "-.-.";
    case 'D': return "-..";
    case 'E': return ".";
    case 'F': return "..-.";
    case 'G': return "--.";
    case 'H': return "....";
    case 'I': return "..";
    case 'J': return ".---";
    case 'K': return "-.-";
    case 'L': return ".-..";
    case 'M': return "--";
    case 'N': return "-.";
    case 'O': return "---";
    case 'P': return ".--.";
    case 'Q': return "--.-";
    case 'R': return ".-.";
    case 'S': return "...";
    case 'T': return "-";
    case 'U': return "..-";
    case 'V': return "...-";
    case 'W': return ".--";
    case 'X': return "-..-";
    case 'Y': return "-.--";
    case 'Z': return "--..";
    case ',': return "--..--";
    default: return "";
  }
}

char normalize(char c) {
  if (c >= 'a' && c <= 'z') {
    return c - 'a' + 'A';
  }
  return c;
}

bool hasCode(char c) {
  c = normalize(c);
  return (c >= 'A' && c <= 'Z') || c == ',';
}

void publishName(const char *name) {
  uint8_t packet[31];
  size_t length = strlen(name);
  if (length > NAME_LIMIT) {
    length = NAME_LIMIT;
  }
  packet[0] = 2;
  packet[1] = BLUETOOTH_DATA_TYPE_FLAGS;
  packet[2] = 0x06;
  packet[3] = (uint8_t)(length + 1);
  packet[4] = BLUETOOTH_DATA_TYPE_COMPLETE_LOCAL_NAME;
  memcpy(packet + 5, name, length);
  BluetoothLock lock;
  gap_advertisements_set_data((uint8_t)(5 + length), packet);
}

void publishNextSlice() {
  const int poemLength = strlen(BROADCAST);
  int parts = (poemLength + SLICE - 1) / SLICE;
  if (parts < 1) {
    parts = 1;
  }
  if (advertIndex >= parts) {
    advertIndex = 0;
  }
  const int offset = advertIndex * SLICE;
  char body[SLICE + 1];
  int count = 0;
  while (count < SLICE && BROADCAST[offset + count] != '\0') {
    body[count] = BROADCAST[offset + count];
    count++;
  }
  body[count] = '\0';

  char name[NAME_LIMIT + 1];
  snprintf(name, sizeof(name), "%02d %s", advertIndex + 1, body);
  name[NAME_LIMIT] = '\0';
  publishName(name);
  Serial.print("ble ");
  Serial.println(name);
  advertIndex++;
}

void maybeAdvanceAdvert() {
  if (millis() - lastAdvertMs < ADVERT_MS) {
    return;
  }
  lastAdvertMs = millis();
  publishNextSlice();
}

void waitMs(unsigned ms) {
  while (ms > 0) {
    unsigned step = ms > 200 ? 200 : ms;
    delay(step);
    ms -= step;
    maybeAdvanceAdvert();
  }
}

void blinkSymbol(char symbol) {
  maybeAdvanceAdvert();
  digitalWrite(LED_BUILTIN, HIGH);
  waitMs(symbol == '.' ? UNIT_MS : UNIT_MS * 3);
  digitalWrite(LED_BUILTIN, LOW);
}

void playCode(const char *code) {
  for (int symbol = 0; code[symbol] != '\0'; ++symbol) {
    blinkSymbol(code[symbol]);
    if (code[symbol + 1] != '\0') {
      waitMs(UNIT_MS);
    }
  }
}

void printLine(int index) {
  Serial.print("line ");
  for (int k = index; MESSAGE[k] != '\0' && MESSAGE[k] != '\n'; ++k) {
    Serial.print(MESSAGE[k]);
  }
  Serial.println();
}

void playMessage() {
  const int length = strlen(MESSAGE);
  bool atLineStart = true;
  for (int index = 0; index < length;) {
    if (atLineStart) {
      printLine(index);
      atLineStart = false;
    }
    const char current = normalize(MESSAGE[index]);
    if (!hasCode(current)) {
      index++;
      continue;
    }
    playCode(morseFor(current));

    int next = index + 1;
    while (next < length && MESSAGE[next] == '\r') {
      next++;
    }
    if (next >= length) {
      waitMs(UNIT_MS * 14);
      break;
    }
    const char ahead = MESSAGE[next];
    if (ahead == ' ') {
      waitMs(UNIT_MS * 7);
      index = next + 1;
    } else if (ahead == '\n') {
      waitMs(UNIT_MS * 14);
      while (next < length && (MESSAGE[next] == '\n' || MESSAGE[next] == '\r')) {
        next++;
      }
      index = next;
      atLineStart = true;
    } else {
      waitMs(UNIT_MS * 3);
      index = next;
    }
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);
  Serial.begin(115200);
  delay(200);
  Serial.println(rp2040.isPicoW() ? "led Pico W" : "led Pico");
  Serial.println("morse poem");

  poemText.setValue(BROADCAST);
  poemService.addCharacteristic(&poemText);
  BLE.begin("Pico Poem");
  BLE.server()->addService(&poemService);
  BLE.startAdvertising(false);
  lastAdvertMs = millis();
  publishNextSlice();
  Serial.println("ble ready");

  digitalWrite(LED_BUILTIN, HIGH);
  waitMs(1000);
  digitalWrite(LED_BUILTIN, LOW);
  waitMs(400);
}

void loop() {
  playMessage();
  Serial.println("repeat");
  waitMs(UNIT_MS * 21);
}
