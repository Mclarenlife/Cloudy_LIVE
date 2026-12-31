// The parent's pipe is also a lifetime signal if macOS kills the window process.
import { createLiveServer } from '../server.js'

process.stdin.on('end', () => process.exit(0))
process.stdin.resume()

const server = createLiveServer()
server.once('error', (err) => {
  if (err.code !== 'EADDRINUSE') throw err
  // Never load another process's page into a view with native privileges.
  server.listen(0, '127.0.0.1')
})
server.on('listening', () => console.log(server.address().port))
server.listen(4177, '127.0.0.1')
