import mqtt from 'mqtt';
import { parseAndValidateTelemetry } from './telemetryValidator.js';

/**
 * Start the MQTT telemetry subscriber.
 * @param {{ brokerUrl: string, topic: string, onTelemetry?: (data: object) => void }} options
 * @returns {import('mqtt').MqttClient}
 */
export function startMqttSubscriber({ brokerUrl, topic, onTelemetry }) {
  const clientId = `smartco-backend-${Math.random().toString(16).slice(2, 10)}`;

  console.log(`[MQTT] Connecting to ${brokerUrl} as ${clientId}...`);

  const client = mqtt.connect(brokerUrl, {
    clientId,
    reconnectPeriod: 5000,
    connectTimeout: 10000,
    clean: true,
  });

  client.on('connect', () => {
    console.log(`[MQTT] Connected to ${brokerUrl}`);
    client.subscribe(topic, { qos: 0 }, (err) => {
      if (err) {
        console.error(`[MQTT] Subscription failed for "${topic}": ${err.message}`);
        return;
      }
      console.log(`[MQTT] Subscribed to topic: ${topic}`);
    });
  });

  client.on('reconnect', () => {
    console.log('[MQTT] Reconnecting to broker...');
  });

  client.on('offline', () => {
    console.warn('[MQTT] Client is offline.');
  });

  client.on('close', () => {
    console.warn('[MQTT] Connection closed.');
  });

  client.on('error', (err) => {
    console.error(`[MQTT] Connection error: ${err.message}`);
  });

  client.on('message', (receivedTopic, payload) => {
    const result = parseAndValidateTelemetry(payload);
    if (!result.ok) {
      console.warn(`[Telemetry] Rejected message on "${receivedTopic}": ${result.error}`);
      return;
    }

    const { device_id, raw_adc, threshold, status, uptime_ms } = result.data;
    const timestamp = new Date().toISOString();

    console.log(
      `[${timestamp}] device=${device_id} | raw_adc=${raw_adc} | threshold=${threshold} | status=${status} | uptime_ms=${uptime_ms}`
    );

    if (typeof onTelemetry === 'function') {
      onTelemetry(result.data);
    }
  });

  return client;
}
