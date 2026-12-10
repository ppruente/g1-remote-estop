// EStopSender.ino - hand-held sender of the wireless E-stop.
//
// Start checks (reset reason, button, battery), then one heartbeat every 20 ms.
// The safety logic is in estop::SenderFsm (EStopCore):
// once STOP, always STOP until the sender is switched off.
// The status packets from the receiver (state, RSSI) only drive LEDs and buzzer.
// No receiver for 10 min: 5 s beep, then deep sleep until the sender is switched off and on.
//
// Serial monitor 115200 baud: one status line per second.
// Test command 'w': trigger a watchdog reset (can only cause a STOP).

#include <EStopCore.h>
#include <EStopHal.h>
#include <esp_random.h>
#include <pairing.h>

using namespace estop;

namespace {

SenderFsm fsm;
SenderDisplay display;
BatteryAverage battery;
uint32_t lastTxMs = 0;
uint32_t lastPrintMs = 0;

// Last status from the receiver (display and sleep timer only)
bool statusSeen = false;
uint32_t lastStatusMs = 0;  // 0 = power-on
bool receiverRun = false;
int32_t rssiSum = 0;  // RSSI of the status packets in the current second
uint32_t rssiCount = 0;
int32_t rssiMean = 0;  // mean of the last second
bool weakSignal = false;

bool linkUp(uint32_t now) { return statusSeen && now - lastStatusMs < cfg::STATUS_TIMEOUT_MS; }

uint32_t newSessionId() {
  uint32_t id = 0;
  while (id == 0) id = esp_random();
  return id;
}

void receiveStatus(uint32_t now) {
  hal::RxFrame f;
  while (hal::linkReceive(f)) {
    proto::Status s;
    if (!proto::decode(f.data, f.len, s) || s.session_id != fsm.sessionId()) continue;
    statusSeen = true;
    lastStatusMs = now;
    receiverRun = s.state == proto::State::Run;
    rssiSum += s.rssi;
    ++rssiCount;
  }
}

// The sender stops sending; a receiver, if any, goes to STOP through its timeout.
void sleepIfForgotten(uint32_t now) {
  if (now - lastStatusMs < cfg::SLEEP_AFTER_MS) return;
  Serial.println("[sender] no receiver for 10 min: deep sleep, switch off and on to restart");
  Indication beep;
  beep.buzzer = true;  // LEDs off
  hal::setIndication(beep);
  for (uint32_t t = 0; t < cfg::SLEEP_BEEP_MS; t += 100) {
    delay(100);
    hal::watchdogFeed();
  }
  hal::setIndication(Indication{});
  Serial.flush();
  hal::deepSleep();
}

void printStatus(uint32_t now) {
  const char* receiver = !linkUp(now) ? "no_link" : (receiverRun ? "RUN" : "STOP");
  const char* batt = fsm.batteryAlarm() ? " ALARM" : (fsm.batteryLow() ? " LOW" : "");
  Serial.printf("[sender] state=%s reason=%s session=%08lX seq=%lu batt=%lumV%s button=%s receiver=%s rssi=%ld%s\n",
                fsm.runAllowed() ? "RUN" : "STOP", toString(fsm.stopReason()),
                static_cast<unsigned long>(fsm.sessionId()), static_cast<unsigned long>(fsm.nextSeq()),
                static_cast<unsigned long>(fsm.vdcMv()), batt, hal::buttonStop() ? "PRESSED" : "ok", receiver,
                static_cast<long>(rssiMean), weakSignal ? " WEAK_SIGNAL" : "");
}

}  // namespace

void setup() {
  hal::ioBegin();
  Serial.begin(115200);

  for (uint32_t i = 0; i < cfg::ADC_AVG_SAMPLES; ++i) battery.add(hal::readVdcMv());

  const bool linkOk = hal::linkBegin(pairing::RECEIVER_MAC);
  // Random session id after the radio is up (true entropy).
  fsm.start(newSessionId(), hal::isPowerOnReset(), hal::buttonStop(), battery.mean());
  if (!linkOk) fsm.fault();

  if (!hal::watchdogBegin(cfg::WDT_TIMEOUT_MS)) fsm.fault();
  Serial.printf("[sender] reset=%s\n", hal::resetReasonText(esp_reset_reason()));
}

void loop() {
  const uint32_t now = millis();

  if (now - lastTxMs >= cfg::HEARTBEAT_INTERVAL_MS) {
    lastTxMs = now;
    battery.add(hal::readVdcMv());  // measured while the radio is active
    fsm.update(hal::buttonStop(), battery.mean());
    const proto::Heartbeat p = fsm.nextPacket();
    hal::linkSend(&p, sizeof p);
  }
  // Check the button on every pass as well; STOP goes out with the next packet.
  if (hal::buttonStop()) fsm.update(true, battery.mean());

  receiveStatus(now);
  sleepIfForgotten(now);

  SenderView v;
  v.stopped = !fsm.runAllowed();
  v.receiver_run = receiverRun;
  v.link_up = linkUp(now);
  v.batt_low = fsm.batteryLow();
  v.batt_alarm = fsm.batteryAlarm();
  v.weak_signal = weakSignal;
  hal::setIndication(display.update(now, v));

  if (now - lastPrintMs >= 1000) {
    lastPrintMs = now;
    rssiMean = rssiCount > 0 ? rssiSum / static_cast<int32_t>(rssiCount) : 0;
    weakSignal = rssiCount > 0 && rssiMean < cfg::RSSI_WARN_DBM;
    rssiSum = 0;
    rssiCount = 0;
    printStatus(now);
  }

  if (Serial.available() > 0 && Serial.read() == 'w') {
    Serial.println("[test] watchdog reset ...");
    Serial.flush();
    hal::triggerWatchdogReset();
  }

  hal::watchdogFeed();
  delay(1);
}
