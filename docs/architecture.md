# Initial system architecture

## Components

- **Sensing and local device:** An ESP32 reads an MQ-7 sensor. An OLED is planned to show device status/readings, while a buzzer and LEDs provide local indications.
- **Network transport:** The ESP32 uses Wi-Fi to connect to an MQTT broker and publish readings and device status.
- **Backend service:** A Node.js/Express service is planned to receive or consume MQTT data, validate/process it, expose application data, and coordinate remote alerts.
- **Data store:** PostgreSQL is planned to retain readings and relevant alert/device records.
- **User interfaces and notifications:** A React/Vite web client is planned to display system data. A phone notification integration is planned for remote alerts.

These are conceptual boundaries only. Broker placement, API contracts, authentication, deployment topology, alert provider, and database schema remain to be decided during later phases.

## Planned data flow

1. The MQ-7 sensor provides a signal to the ESP32.
2. The ESP32 handles device-side readings and status and drives the OLED, buzzer, and LEDs according to subsequently defined behavior.
3. Over Wi-Fi, the ESP32 publishes reading/status messages via MQTT.
4. The backend consumes device messages, applies validation and application logic, and persists suitable records in PostgreSQL.
5. The React/Vite client obtains system information through the backend and presents it to a user.
6. The backend's planned notification path sends remote alerts to a phone when the eventual alert rules require it.

The exact payload fields, sampling and alert rules, message topics, and communication/security details are not defined yet. No sensor calibration values or safety thresholds are specified in this initial architecture.

## Safety boundary

This architecture describes an educational prototype. It is not a certified life-safety CO detection system and must not replace certified carbon monoxide alarms.
