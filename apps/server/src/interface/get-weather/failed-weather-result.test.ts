import assert from 'node:assert/strict'
import { test } from 'node:test'

import { failedWeatherResult } from './failed-weather-result'

test('provider failure renders an error and retries after ten minutes', () => {
  const result = failedWeatherResult()

  // The firmware renders exactly blocks.total entries.
  assert.equal(result.blocks.total, result.blocks.items.length)
  assert.ok(result.blocks.total > 0)
  const message = result.blocks.items[0]
  assert.equal(message.type, 'text')
  assert.ok(message.type === 'text' && message.text.length > 0)
  assert.equal(result.sleepSeconds, 600)
  assert.equal(result.devSleep, 600_000)
})
