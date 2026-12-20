# Validation

## Host tests

Run from the project root with GCC or Clang and C++11.

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Itests/host -Isrc \
  src/Calendar.cpp src/Ds1302.cpp src/I2cClock.cpp src/Sync.cpp \
  tests/host/MockPins.cpp tests/host/Test.cpp -o rtc-test
./rtc-test
```

The test program exercises the production drivers against simulated GPIO and Wire interfaces. It checks exact register positions, invalid BCD, leap dates, all 36,525 days in the supported calendar, failed reads, missing acknowledgments, write failures, oscillator flags and clock transitions. A fake reference advances simulated time without waiting a day. Synthetic +10 ppm and −5 ppm inputs should yield +0.864 and −0.432 seconds per day. These are test inputs only.

The ESP32 SNTP service, physical I²C timing, crystal accuracy, backup supply and Wi-Fi are outside the host simulation. GitHub Actions builds all four sketches against Arduino-ESP32 3.3.6 for esp32s3 and deneyapkartv2 and runs Arduino Lint. The lint step checks packaging only.

## Hardware checklist for each chip

1. Use a spare module and record the board, chip marking, core version, wiring and firmware revision. BasicSync and DriftMeasurement overwrite the calendar.
2. Check voltage levels and pull-ups with power disconnected. Connect one chip and select its driver explicitly. For PCF8523, configure backup mode if needed.
3. Run BasicSync. Compare serial output at 115200 baud against independent UTC before and after a minute rollover.
4. Start OfflineClock without Wi-Fi. Confirm seconds advance. With a suitable backup supply fitted, interrupt main power for five minutes and check retention on restart.
5. For a comparison, set each RTC once to UTC and run CompareModules for at least 24 hours. Keep the reference online, record interruptions and preserve the CSV output. Do not resync the RTC during the measurement.
6. Compare the first and last offsets. Divide the change in milliseconds by elapsed seconds and multiply by 1000 to obtain ppm. Record reference changes and temperature conditions alongside results.

### Report template

```text
Board / core / library version
RTC model and wiring
Backup supply and power retention
UTC before and after sync
Offline restart result
Elapsed hours, first and last offset, ppm
Interruptions and sanitized serial log
```

A result applies only to the tested board, chip and version. Never include credentials or personal details in reports.
