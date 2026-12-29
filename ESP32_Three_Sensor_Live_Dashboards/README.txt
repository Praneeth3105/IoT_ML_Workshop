ESP32 LIVE DASHBOARD + THINGSPEAK
================================
Three independent Arduino sketches. Open the .ino inside the matching folder
in Arduino IDE. Do not combine the three sketches.

1. Select ESP32 Dev Module and the appropriate COM port.
2. Edit ssid, password and apiKey at the top of each sketch.
   Use a 2.4 GHz Wi-Fi network with internet access.
   Use a separate ThingSpeak channel and its Write API Key for each sensor.
3. Upload and open Serial Monitor at 115200 baud.
4. Connect your phone/laptop to the same Wi-Fi network as the ESP32.
5. Open the printed http://<ESP32 IP>/ URL in your browser.
   Client isolation or a captive portal can prevent local browsing.
   The local dashboard does not require an internet connection once the
   ESP32 and browser are connected to the same accessible LAN. ThingSpeak does.
6. The sensor is read every 2.5 seconds. Browser polls every 1.5 seconds.
   The ESP32 attempts a ThingSpeak upload every 20 seconds with valid readings.
   A positive Entry ID means ThingSpeak accepted the data.
   Historical entries remain in the ThingSpeak channel.

DHT11: VCC->3.3V, DATA->GPIO4, GND->GND. Bare DHT11 requires a pull-up
resistor (typically 4.7k-10k between DATA and VCC). Install Adafruit DHT
sensor library and Adafruit Unified Sensor. ThingSpeak field1 Temperature
(C), field2 Humidity (%).
Cool <20 C, normal 20 to <30 C, hot >=30 C. Demo thresholds only.

SOIL: VCC->3.3V, AO->GPIO35, GND->GND; leave DO disconnected.
ThingSpeak field1 Relative moisture (%), field2 averaged raw ADC.
IMPORTANT: DRY_ADC and WET_ADC must be calibrated for your actual sensor.
Default 4095 and 0 are illustrative, not a real soil calibration.
Place sensor in dry soil, read the ADC, then measure fully wetted soil;
replace constants with those readings. Keep electronics above wet soil.
Pump ON below 30%, otherwise OFF. Animation only.

ULTRASONIC: HC-SR04 VCC->5V, TRIG->GPIO5, GND->GND.
ECHO->1k resistor->GPIO18, and GPIO18->2k resistor->GND.
This divider protects the ESP32 from the HC-SR04's 5V ECHO signal.
ThingSpeak field1 Distance (cm).
Car STOP at <=20 cm; moving above 20 cm. Invalid/no echo shows unavailable.
Animation only. No motor or relay.

WOKWI: Set ssid to Wokwi-GUEST and password to an empty string.
If using Wokwi's DHT22 part, set DHT_TYPE to DHT22 for that simulation and
restore DHT11 for physical DHT11 hardware. GPIO connections otherwise same.
For soil use a potentiometer (SIG->GPIO35) to simulate analog voltage.
The standard simulated network is not your physical LAN; opening the IP
in your own browser requires a Wokwi networking/port-forwarding setup.

No extra physical actuator or HTML file is required. Dashboard is read-only.
All CSS and JS are embedded in firmware; no external assets are loaded.
Use trusted local Wi-Fi only; the local web server does not provide login.
For consistency with existing workshop sketches, ThingSpeak uses plain HTTP;
the Write API key is not sent to the dashboard or printed in Serial Monitor,
but HTTP is not encrypted. Use HTTPS with proper certificate verification
for production deployment. Do not share your Wi-Fi password or API key.

Verification: browser JavaScript syntax and simulated status transitions
checked locally. Arduino ESP32 compilation, Wokwi and physical hardware
execution were not performed in this environment.
