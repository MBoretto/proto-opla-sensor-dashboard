# proto-opla-sensor-dashboard

Animated all-sensor dashboard for the **Arduino Oplà IoT Kit** (MKR WiFi 1010 + MKR IoT Carrier Rev 1/Rev 2).

## Pages
- **Clima** – temperature (°C), humidity (%), pressure (hPa), VOC on Rev 2
- **Luce & Colore** – ambient colour circle, R/G/B/light values, proximity bar, last gesture
- **Movimento** – accelerometer-driven bubble level + accelerometer/gyroscope values
- **Panoramica** – 2×3 grid with all main readings

Pages rotate every 6 s with a ring transition from the centre; the 5 RGB LEDs follow each page's colour.

## Silent operation
Buzzer forced off at boot (no sounds), both relays kept off/open.

## Controls
- TOUCH0 / TOUCH1: previous page · TOUCH3 / TOUCH4: next page · TOUCH2: pause/resume
- Left/right hand gesture over the light sensor: change page

## Notes
`asm(".global _printf_float")` enables `%f` in `snprintf` on SAMD (otherwise numbers render empty).

## Build & upload
```bash
arduino-cli core install arduino:samd
arduino-cli lib install "Arduino_MKRIoTCarrier"
arduino-cli compile --fqbn arduino:samd:mkrwifi1010 OplaSensorDashboard
arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:samd:mkrwifi1010 OplaSensorDashboard
```
