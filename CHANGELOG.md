# Changelog

## 0.3.0

- The Library Manager name is now `UniversalRtcNtp`, matching the header file. Earlier versions were listed as "Universal RTC NTP Sync". The code is unchanged.

## 0.2.3

- Examples that print the time show local time with UTC beside it. Set `UTC_OFFSET_MINUTES` at the top of the sketch.

## 0.2.2

- PhoneSetup retries the saved network after portal timeout or disconnection.
- Single-clock examples report PCF8523 power mode and offer verified standard backup switching.
- Corrected Arduino registry status in both guides.

## 0.2.1

- Added Turkish and English network selection and an RTC-Clock-Setup access point.

## 0.2.0

- Added optional WiFiManager PhoneSetup for phone provisioning and offline RTC display.

## 0.1.0 (pre-release)

- Added a UTC clock interface for DS1302, DS3231, DS1307, PCF8563 and PCF8523.
- Added ESP32 network sync, offline system time recovery and independent drift tracking.
- Included four Arduino examples, host simulations and a two-board build matrix.
- Adapted the MIT-licensed DS1302 driver from DS1302_NTP_Sync 2.0.0. The public API and UTC storage convention differ.
- Physical validation of this version is pending.
