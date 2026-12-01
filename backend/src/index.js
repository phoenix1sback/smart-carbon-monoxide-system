import { config } from './config.js';
import { startMqttSubscriber } from './mqttClient.js';
import {
  closeDatabasePool,
  insertTelemetry,
  testDatabaseConnection,
} from './database.js';

console.log('=== Smart CO Detection & Alert System — Backend ===');
console.log(`Broker URL : ${config.mqttBrokerUrl}`);
console.log(`MQTT Topic : ${config.mqttTopic}`);

await testDatabaseConnection();

const mqttClient = startMqttSubscriber({
  brokerUrl: config.mqttBrokerUrl,
  topic: config.mqttTopic,
  onTelemetry: async (telemetry) => {
    await insertTelemetry(telemetry);
  },
});

let isShuttingDown = false;

function shutdown(signal) {
  if (isShuttingDown) {
    return;
  }
  isShuttingDown = true;

  console.log(`\n[System] Received ${signal}. Shutting down...`);
  mqttClient.end(false, async () => {
    try {
      await closeDatabasePool();
    } catch (err) {
      console.error(`[DB] Error closing PostgreSQL pool: ${err.message}`);
    }
    console.log('[System] Shutdown complete.');
    process.exit(0);
  });
}

process.on('SIGINT', () => shutdown('SIGINT'));
process.on('SIGTERM', () => shutdown('SIGTERM'));
