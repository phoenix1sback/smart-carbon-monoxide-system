import 'dotenv/config';

const DEFAULT_MQTT_BROKER_URL = 'mqtt://broker.emqx.io:1883';
const DEFAULT_MQTT_TOPIC = 'smartco/phoenix1sback/device01/telemetry';

const parsedPgPort = Number.parseInt(process.env.PGPORT ?? '5432', 10);

export const config = {
  mqttBrokerUrl: process.env.MQTT_BROKER_URL?.trim() || DEFAULT_MQTT_BROKER_URL,
  mqttTopic: process.env.MQTT_TOPIC?.trim() || DEFAULT_MQTT_TOPIC,
  pg: {
    host: process.env.PGHOST?.trim() || 'localhost',
    port: Number.isInteger(parsedPgPort) && parsedPgPort > 0 ? parsedPgPort : 5432,
    database: process.env.PGDATABASE?.trim() || 'smart_co_db',
    user: process.env.PGUSER?.trim() || 'postgres',
    password: process.env.PGPASSWORD ?? '',
  },
};
