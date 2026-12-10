// EStopReceiver.ino - receiver of the wireless E-stop (on the robot's left shoulder).
//
// Frames from the radio queue go to estop::ReceiverFsm (EStopCore),
// which also checks the timeout. D4 = runAllowed(); D4 starts LOW (STOP) and is
// switched only here. Every 100 ms the receiver reports its state and the RSSI to
// the sender - for the sender's display only.
//
// Serial monitor 115200 baud (lab bench only - never connect USB and robot 5 V at
// the same time): one status line per second.
// Test command 'w': trigger a watchdog reset (can only cause a STOP).

#include <EStopCore.h>
#include <EStopHal.h>
#include <pairing.h>

using namespace estop;

namespace {

ReceiverFsm fsm;
uint32_t lastStatusTxMs = 0;
uint32_t lastPrintMs = 0;

// RSSI since the last status packet to the sender
int32_t statusRssiSum = 0;
uint32_t statusCount = 0;

// Statistics of the current second for the status line
uint32_t packets = 0;
uint32_t rejected = 0;
int32_t rssiSum = 0;
uint32_t lostAtLastPrint = 0;

void sendStatus() {
  if (statusCount > 0) {  // only while packets arrive; otherwise the sender shows "no link"
    proto::Status s;
    s.state = fsm.runAllowed() ? proto::State::Run : proto::State::Stop;
    s.rssi = static_cast<int8_t>(statusRssiSum / static_cast<int32_t>(statusCount));
    s.session_id = fsm.session();
    hal::linkSend(&s, sizeof s);
  }
  statusRssiSum = 0;
  statusCount = 0;
}

void printStatus() {
  const int32_t rssi = packets > 0 ? rssiSum / static_cast<int32_t>(packets) : 0;
  Serial.printf("[receiver] state=%s reason=%s session=%08lX packets=%lu lost=%lu rejected=%lu rssi=%ld sender_batt=%umV%s\n",
                toString(fsm.state()), toString(fsm.lockReason()), static_cast<unsigned long>(fsm.session()),
                static_cast<unsigned long>(packets), static_cast<unsigned long>(fsm.lostPackets() - lostAtLastPrint),
                static_cast<unsigned long>(rejected), static_cast<long>(rssi), fsm.senderBatteryMv(),
                (fsm.senderFlags() & proto::FLAG_LOW_BATT) ? " LOW" : "");
  packets = rejected = 0;
  rssiSum = 0;
  lostAtLastPrint = fsm.lostPackets();
}

}  // namespace

void setup() {
  hal::ioBegin();  // D4 LOW = STOP, first of all
  Serial.begin(115200);

  fsm.begin(millis(), hal::isPowerOnReset());
  if (!hal::linkBegin(pairing::SENDER_MAC)) fsm.fault();

  if (!hal::watchdogBegin(cfg::WDT_TIMEOUT_MS)) fsm.fault();
  Serial.printf("[receiver] reset=%s\n", hal::resetReasonText(esp_reset_reason()));
}

void loop() {
  hal::RxFrame f;
  while (hal::linkReceive(f)) {
    if (fsm.onFrame(f.data, f.len, millis())) {
      ++packets;
      rssiSum += f.rssi;
      statusRssiSum += f.rssi;
      ++statusCount;
    } else {
      ++rejected;
    }
  }

  const uint32_t now = millis();
  fsm.tick(now);
  hal::setEstopOutput(fsm.runAllowed());
  hal::setIndication(receiverIndication(now, fsm.runAllowed(), fsm.linkUp()));

  if (now - lastStatusTxMs >= cfg::STATUS_INTERVAL_MS) {
    lastStatusTxMs = now;
    sendStatus();
  }
  if (now - lastPrintMs >= 1000) {
    lastPrintMs = now;
    printStatus();
  }

  if (Serial.available() > 0 && Serial.read() == 'w') {
    hal::setEstopOutput(false);
    Serial.println("[test] watchdog reset ...");
    Serial.flush();
    hal::triggerWatchdogReset();
  }

  hal::watchdogFeed();
  delay(1);
}
