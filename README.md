# Universal RTC NTP Sync

In Arduino Library Manager search for **UniversalRtcNtp** (earlier versions: "Universal RTC NTP Sync").

[![RTC checks](https://github.com/omerfatihozdemir3866-cyber/Universal-RTC-NTP-Sync/actions/workflows/build.yml/badge.svg)](https://github.com/omerfatihozdemir3866-cyber/Universal-RTC-NTP-Sync/actions/workflows/build.yml) · [Türkçe](README.tr.md) · [Test plan](TESTING.md) · [MIT](LICENSE)

An Arduino library for ESP32 that writes UTC to a real-time clock, restores system time offline and measures how fast a module gains or loses time. One API covers five chips. No external Arduino libraries are required.

**Experimental 0.3.0.** All five drivers have simulated register tests. The original [DS1302 project](https://github.com/omerfatihozdemir3866-cyber/ESP32S3-DS1302-NTP-Sync) was tested on hardware. This new library still needs hardware validation on all five chips. No drift figures in the tests are physical measurements.

**PCF8523 backup.** Single-clock examples report the battery switching mode at startup. After confirming the battery and wiring, set `ENABLE_PCF8523_BACKUP` to `true` at the top of the sketch for standard switchover. The default `false` preserves the existing setting. Check the serial monitor. Register readback cannot prove battery health. Test time retention without main power and with Wi-Fi offline.

**Local time.** The RTC stores UTC. Examples that print the time show local time with UTC beside it: `2026-12-20 18:00:00 (UTC 2026-12-20 15:00:00)`. Set `UTC_OFFSET_MINUTES` at the top of the sketch. The default is 180 (Türkiye, UTC+3). Use 0 for UTC. Daylight saving changes are not automatic.

## Set up Wi-Fi from a phone

1. Only [PhoneSetup](examples/PhoneSetup/PhoneSetup.ino) requires **WiFiManager** by tzapu (2.0.17). Install it through Arduino Library Manager. Check the chip and pins before uploading. A successful network sync writes UTC to the RTC.
2. Open a trusted serial monitor at 115200 baud and restart. If saved Wi-Fi fails, join the printed `RTC-Clock-Setup-…` network using its temporary key. Stay connected even if your phone reports no internet.
3. Open [192.168.4.1](http://192.168.4.1/) if the portal does not appear. Choose EN or TR, select your 2.4 GHz network, enter its password and tap **Connect**. Credentials are stored on the ESP32. No home Wi-Fi password goes into the sketch.
4. The setup window lasts 180 seconds. Restart to retry. A valid RTC remains readable during setup and offline. Keep serial logs private. Phone setup still needs a physical hardware test.
5. After the portal closes or Wi-Fi drops, PhoneSetup retries a saved network immediately and every 30 seconds while offline. No extra attempts run during setup. Restart to provision if no network is saved.

## Pick your hardware

| Chip | Constructor | Connection | Hardware test for 0.3.0 |
| --- | --- | --- | --- |
| [DS1302](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1302.pdf) | `rtcntp::Ds1302 rtc(10, 9, 8);` | CLK, DAT, RST in that order | Pending |
| [DS3231](https://www.analog.com/media/en/technical-documentation/data-sheets/DS3231.pdf) | `rtcntp::Ds3231 rtc;` | I²C 0x68 | Pending |
| [DS1307](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1307.pdf) | `rtcntp::Ds1307 rtc;` | I²C 0x68 | Pending |
| [PCF8563](https://www.nxp.com/docs/en/data-sheet/PCF8563.pdf) | `rtcntp::Pcf8563 rtc;` | I²C 0x51 | Pending |
| [PCF8523](https://www.nxp.com/docs/en/data-sheet/PCF8523.pdf) | `rtcntp::Pcf8523 rtc;` | I²C 0x68 | Pending |

**Choose the chip explicitly.** An ACK at 0x68 cannot distinguish three different register layouts. Using the wrong driver can overwrite settings. Use one 0x68 device per bus, or pass a separate initialized TwoWire instance to another driver. A multiplexed bus requires selecting the correct channel before each operation.

For I²C, connect SDA, SCL and common ground using the board's pin map. Use 100 kHz for the DS1307. Verify power, backup cell and pull-ups against the module schematic. The DS1307 needs a 5 V supply. Keep ESP32 signals at 3.3 V and use level shifting where necessary. Never connect 5 V pull-ups directly to ESP32 pins. For DS1302 on Deneyap Kart v2 the example uses GPIO 10, 9 and 8. Check your board before use.

## Install and run

1. Install the ESP32 Arduino core 3.x. The CI target is 3.3.6.
2. Download the library ZIP from [Releases](https://github.com/omerfatihozdemir3866-cyber/Universal-RTC-NTP-Sync/releases). In Arduino IDE choose **Sketch → Include Library → Add .ZIP Library**.
3. Open **File → Examples → UniversalRtcNtp → BasicSync**. Save a personal copy. Select the driver from the table. For DS1302 remove `Wire.begin()`.
4. In that copy, enter your Wi-Fi settings or add a local `secrets.h` defining WIFI_SSID and WIFI_PASSWORD. Keep credentials private. Open the serial monitor at 115200 baud.

**Migration.** The earlier DS1302 sketch could write local time. Run BasicSync once to replace it with UTC before offline use. Apply the local time zone only for display. A valid existing date gives no clue which time zone was used.

## Minimal example

This sets a DS3231 once. The [full example](examples/BasicSync/BasicSync.ino) retries failures and resynchronizes daily.

```cpp
#include <UniversalRtcNtp.h>
#include <WiFi.h>

rtcntp::Ds3231 rtc;
rtcntp::Sync clockSync(rtc);

void setup() {
  Serial.begin(115200);
  Wire.begin();
  if (!rtc.begin()) return;
  WiFi.begin("your-wifi-name", "your-wifi-password");
  if (WiFi.waitForConnectResult() == WL_CONNECTED && rtcntp::syncNetwork()) {
    Serial.println(clockSync.sync() ? "UTC written" : "RTC write failed");
  }
}
void loop() {}
```

## Examples

| Sketch | Behavior |
| --- | --- |
| [BasicSync](examples/BasicSync/BasicSync.ino) | Writes UTC after a fresh network sync on startup and every 24 hours. Retries after 30 s. |
| [OfflineClock](examples/OfflineClock/OfflineClock.ino) | Uses a ticking RTC to set the ESP32 clock without Wi-Fi. |
| [DriftMeasurement](examples/DriftMeasurement/DriftMeasurement.ino) | Sets one clock, then collects CSV samples without further RTC writes. |
| [CompareModules](examples/CompareModules/CompareModules.ino) | Compares pre-set DS1302, DS3231 and PCF8563 sequentially. After 24 hours it reports the smallest observed absolute drift among eligible clocks. Edit the list for your setup. |

## API and measurement limits

- `rtc.begin()` probes I²C or checks DS1302 RAM and restores the test byte and write protection. On I²C it only checks for a response.
- `rtc.read(utc)` and `rtc.write(utc)` use `rtcntp::DateTime{year,month,day,hour,minute,second}`. Years 2000–2099, Gregorian dates, no leap seconds. Writes use 24 hours. DS1302 reads reject 12-hour mode. The century flag is zero for this range on DS3231 and PCF8563. Weekday is calculated from the date.
- `rtc.enableStandardBackup()` is optional on PCF8523 only. Use it with a compatible backup supply. Ordinary writes preserve its power mode. DS1302 writes disable trickle charging. DS3231 writes enable its backup oscillator and clear the oscillator-stop flag.
- `rtcntp::syncNetwork(timeoutMs, server)` starts the global ESP32 SNTP service in UTC. Default timeout 30 s. Keep the server string alive. Call once per network refresh for all modules. This changes the system time zone. Do not run competing SNTP clients.
- Create one `rtcntp::Sync` per module. `sync()` requires a trusted system time, waits up to 1.2 s for the next second, then writes and verifies the calendar. A failed write can leave partial changes. Recheck wiring and retry. A second boundary is a scheduling target, with no guaranteed phase accuracy.
- `restoreSystemTime()` waits for a tick and sets the global ESP32 clock. Reset every other tracker after changing the reference. A ticking module can still be set to the wrong date.
- `measure(sample)` polls for a one-second transition for up to 1.5 s plus bus latency. It rejects missed ticks, stalls and large reference jumps during sampling. Individual measurements block and are sequential. Run in a single task. Check every boolean result before using values.
- Positive offset means the module is ahead of the ESP32. Drift is the change in offset divided by elapsed monotonic time. After 15 minutes `hasDrift` becomes true. Use a full day or longer for comparisons. `projectedSeconds(days)` extrapolates a constant rate. `resyncHours(toleranceSeconds)` estimates time from zero offset to that error. Undefined estimates return NaN, including a resync interval for zero observed drift.
- The reference is the ESP32 system clock. Wi-Fi loss, NTP corrections, temperature, I²C latency and polling introduce uncertainty. Call `reset()` after manual changes or reference discontinuities. Baselines live in RAM. No automatic crystal calibration is performed.

## Development

See [TESTING.md](TESTING.md) for reproducible tests and a hardware checklist. Reports with a module photo or model number, board, core version, wiring and sanitized serial output are welcome. Do not post Wi-Fi credentials. [Arduino Library Registry accepted this project](https://github.com/arduino/library-registry/pull/9944). New versions appear after indexing.
