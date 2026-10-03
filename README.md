# Smart Carbon Monoxide Detection & Alert System

An educational IoT project exploring end-to-end carbon monoxide monitoring. The planned system uses an ESP32 and MQ-7 sensor, presents local readings and alerts, and can publish data to a web service for storage and phone notifications.

> **Safety notice:** This is an educational/prototype system, not a certified life-safety carbon monoxide detector. Do not rely on it to protect people or property. Use certified CO alarms and follow their installation and maintenance instructions.

## Current architecture

The repository is at its initial scaffolding stage. It defines the planned components and data flow; firmware, backend, frontend, and database implementation have not been created.

Planned flow: MQ-7 sensor and local indicators connect to an ESP32; the ESP32 can send readings over Wi-Fi using MQTT to a Node.js/Express service; the service stores readings in PostgreSQL and supplies data to a React/Vite dashboard. A phone notification path is planned for alerts. See [docs/architecture.md](docs/architecture.md).

## Planned technology stack

- **Device:** ESP32, MQ-7 sensor, OLED display, buzzer, status LEDs
- **Connectivity:** Wi-Fi and MQTT
- **Backend:** Node.js and Express
- **Storage:** PostgreSQL
- **Web interface:** React and Vite
- **Alerts:** Local buzzer/LED indications and planned phone notifications

These are planned choices; no runtime dependencies have been installed or selected yet.

## Development phases

1. Repository structure and architecture documentation (current phase).
2. Define hardware interfaces and firmware design; implement and validate the ESP32 device behavior.
3. Define MQTT message contracts and implement the backend ingestion/API service.
4. Design the database schema and persistence for readings and alert events.
5. Build the web dashboard and phone notification integration.
6. Integrate components and perform documented prototype testing.

Phases may be refined as requirements and hardware constraints become clearer. No sensor calibration values are specified here.

## Repository layout

```text
firmware/   ESP32 firmware (planned)
backend/    Node.js/Express service (planned)
frontend/   React/Vite web interface (planned)
database/   Database schema and related assets (planned)
docs/       Architecture and project documentation
```
