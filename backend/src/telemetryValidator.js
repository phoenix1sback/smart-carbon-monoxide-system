const VALID_STATUSES = new Set(['SAFE', 'WARNING']);

function isFiniteNonNegativeNumber(value) {
  return typeof value === 'number' && Number.isFinite(value) && value >= 0;
}

/**
 * Safely parse and validate an incoming MQTT telemetry payload.
 * @param {Buffer|string} rawPayload
 * @returns {{ ok: true, data: { device_id: string, raw_adc: number, threshold: number, status: string, uptime_ms: number } } | { ok: false, error: string }}
 */
export function parseAndValidateTelemetry(rawPayload) {
  let parsed;
  try {
    const text = Buffer.isBuffer(rawPayload)
      ? rawPayload.toString('utf8')
      : String(rawPayload);
    parsed = JSON.parse(text);
  } catch (err) {
    return { ok: false, error: `Invalid JSON: ${err.message}` };
  }

  if (parsed === null || typeof parsed !== 'object' || Array.isArray(parsed)) {
    return { ok: false, error: 'Payload must be a JSON object' };
  }

  const { device_id, raw_adc, threshold, status, uptime_ms } = parsed;

  if (typeof device_id !== 'string' || device_id.trim().length === 0) {
    return { ok: false, error: 'Invalid or missing "device_id" (non-empty string required)' };
  }

  if (!isFiniteNonNegativeNumber(raw_adc) || raw_adc > 4095) {
    return { ok: false, error: 'Invalid or missing "raw_adc" (number 0-4095 required)' };
  }

  if (!isFiniteNonNegativeNumber(threshold)) {
    return { ok: false, error: 'Invalid or missing "threshold" (non-negative number required)' };
  }

  if (typeof status !== 'string' || !VALID_STATUSES.has(status)) {
    return { ok: false, error: 'Invalid or missing "status" (expected "SAFE" or "WARNING")' };
  }

  if (!isFiniteNonNegativeNumber(uptime_ms)) {
    return { ok: false, error: 'Invalid or missing "uptime_ms" (non-negative number required)' };
  }

  return {
    ok: true,
    data: {
      device_id: device_id.trim(),
      raw_adc,
      threshold,
      status,
      uptime_ms,
    },
  };
}
