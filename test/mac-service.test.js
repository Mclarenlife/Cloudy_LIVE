import assert from 'node:assert/strict'
import { spawn } from 'node:child_process'
import { once } from 'node:events'
import { createServer } from 'node:net'
import { test } from 'node:test'
import { existsSync } from 'node:fs'

test('the Mac service avoids occupied ports and exits with its parent', { timeout: 10000 }, async (t) => {
  const occupied = createServer()
  t.after(() => occupied.close())
  try {
    occupied.listen(4177, '127.0.0.1')
    await once(occupied, 'listening')
  } catch (error) {
    if (error.code !== 'EADDRINUSE') throw error
  }

  const child = spawn(process.execPath, ['macos/service.mjs'], { stdio: ['pipe', 'pipe', 'inherit'] })
  t.after(() => {
    if (child.exitCode == null) child.kill()
  })
  const exit = once(child, 'exit')
  const [data] = await once(child.stdout, 'data')
  const port = Number(data)
  assert.ok(port > 0 && port !== 4177)
  const response = await fetch('http://127.0.0.1:' + port)
  if (existsSync('dist/index.html')) {
    assert.equal(response.status, 200)
    assert.match(await response.text(), /Cloudy LIVE/)
  } else assert.equal(response.status, 404)
  child.stdin.end()
  assert.deepEqual(await exit, [0, null])
})
