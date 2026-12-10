// EStopHwTest.ino - hardware test for both boards (sender and receiver).
//
// Checks the board after assembly: LEDs, buzzer, PhotoMOS output (D4), button (D5)
// and battery voltage (A0). It also prints the Wi-Fi MAC address for pairing_local.h.
// No radio and no safety logic: NEVER use this firmware on the robot.
// Test the radio afterwards with the real firmware (EStopSender / EStopReceiver).
//
// Serial monitor 115200 baud, one key per command:
//   1 LED "ON"   2 LED "STATUS"   3 buzzer   4 PhotoMOS (D4)   0 all off   i info   h help
// Buzzer and D4 switch off automatically after 10 s.
// One line per second: A0, VDC, D5.
//
// Expected results:
//   - D5 (sender): LOW with the button connected and released, HIGH when pressed or the cable is broken
//     (R8 is not fitted on the receiver, so D5 floats there)
//   - VDC (sender, SW1 on): battery voltage +-3 %
//   - D4 off: J3 closed (< 3 ohm); D4 on: J3 open (receiver board only, U1 is not fitted on the sender)

#include <EStopHal.h>
#include <esp_mac.h>

using namespace estop;

namespace {

constexpr uint32_t AUTO_OFF_MS = 10000;

Indication out;
bool estopOn = false;
uint32_t autoOffAtMs = 0;
uint32_t lastPrintMs = 0;

void apply() {
  hal::setIndication(out);
  hal::setEstopOutput(estopOn);
}

void printInfo() {
  uint8_t mac[6] = {};
  esp_read_mac(mac, ESP_MAC_WIFI_STA);
  Serial.printf("reset reason: %s\n", hal::resetReasonText(esp_reset_reason()));
  Serial.printf("MAC for pairing_local.h: {0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X}\n", mac[0], mac[1],
                mac[2], mac[3], mac[4], mac[5]);
}

void printHelp() {
  Serial.println();
  Serial.println("=== E-stop hardware test (no radio, never use on the robot) ===");
  Serial.println("1 LED ON | 2 LED STATUS | 3 buzzer | 4 PhotoMOS D4 | 0 all off | i info | h help");
  Serial.println("Buzzer and D4 switch off automatically after 10 s.");
}

}  // namespace

void setup() {
  hal::ioBegin();  // D4 LOW, LEDs and buzzer off
  Serial.begin(115200);
  delay(1500);  // give the USB serial port time to reconnect
  printHelp();
  printInfo();
}

void loop() {
  const uint32_t now = millis();

  if (Serial.available() > 0) {
    switch (Serial.read()) {
      case '1': out.led_on = !out.led_on; break;
      case '2': out.led_status = !out.led_status; break;
      case '3': out.buzzer = !out.buzzer; autoOffAtMs = now + AUTO_OFF_MS; break;
      case '4': estopOn = !estopOn; autoOffAtMs = now + AUTO_OFF_MS; break;
      case '0': out = Indication{}; estopOn = false; break;
      case 'i': printInfo(); break;
      case 'h': printHelp(); break;
      default: break;
    }
    apply();
    Serial.printf("LED_ON=%d LED_STATUS=%d buzzer=%d D4=%d\n", out.led_on, out.led_status, out.buzzer, estopOn);
  }

  if ((out.buzzer || estopOn) && static_cast<int32_t>(now - autoOffAtMs) >= 0) {
    out.buzzer = false;
    estopOn = false;
    apply();
    Serial.println("buzzer and D4 off (auto)");
  }

  if (now - lastPrintMs >= 1000) {
    lastPrintMs = now;
    const uint32_t a0 = analogReadMilliVolts(pins::VDC_SENSE);
    Serial.printf("A0=%lumV VDC=%lumV D5=%s\n", static_cast<unsigned long>(a0),
                  static_cast<unsigned long>(a0 * cfg::VDC_DIVIDER_RATIO),
                  hal::buttonStop() ? "HIGH (pressed / unplugged)" : "LOW (ok)");
  }
  delay(1);
}
