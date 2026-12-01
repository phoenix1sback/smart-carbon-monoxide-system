import pg from 'pg';
import { config } from './config.js';

const { Pool } = pg;

export const pool = new Pool({
  host: config.pg.host,
  port: config.pg.port,
  database: config.pg.database,
  user: config.pg.user,
  password: config.pg.password,
  max: 10,
  idleTimeoutMillis: 30000,
  connectionTimeoutMillis: 5000,
});

pool.on('error', (err) => {
  console.error(`[DB] Unexpected idle client error: ${err.message}`);
});

const INSERT_TELEMETRY_SQL = `
  INSERT INTO public.telemetry (device_id, raw_adc, threshold, status, uptime_ms)
  VALUES ($1, $2, $3, $4, $5)
`;

/**
 * Test the PostgreSQL connection pool on startup.
 * @returns {Promise<boolean>}
 */
export async function testDatabaseConnection() {
  try {
    const result = await pool.query('SELECT NOW() AS server_time');
    console.log(
      `[DB] Connected to PostgreSQL (${config.pg.user}@${config.pg.host}:${config.pg.port}/${config.pg.database}) at ${result.rows[0].server_time}`
    );
    return true;
  } catch (err) {
    console.error(`[DB] Connection test failed: ${err.message}`);
    return false;
  }
}

/**
 * Insert a validated telemetry record into public.telemetry.
 * @param {{ device_id: string, raw_adc: number, threshold: number, status: string, uptime_ms: number }} telemetry
 * @returns {Promise<boolean>}
 */
export async function insertTelemetry(telemetry) {
  const params = [
    telemetry.device_id,
    Math.trunc(telemetry.raw_adc),
    Math.trunc(telemetry.threshold),
    telemetry.status,
    Math.trunc(telemetry.uptime_ms),
  ];

  try {
    await pool.query(INSERT_TELEMETRY_SQL, params);
    return true;
  } catch (err) {
    console.error(
      `[DB] Failed to insert telemetry for device "${telemetry.device_id}": ${err.message}`
    );
    return false;
  }
}

/**
 * Gracefully close the PostgreSQL connection pool.
 * @returns {Promise<void>}
 */
export async function closeDatabasePool() {
  await pool.end();
  console.log('[DB] PostgreSQL pool closed.');
}
