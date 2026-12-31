import { readFileSync, writeFileSync, existsSync, copyFileSync, constants } from 'node:fs'
import { resolve } from 'node:path'
const root = process.argv[2]
if (!root) throw Error('请传入 Cloudy 源码目录')
const path = resolve(root, 'internal/app/app.go')
const adapter = resolve(root, 'internal/app/cloudy_live.go')
const body = readFileSync(path, 'utf8')
const line = 'a.pl = player.New(a.post)'
if (body.includes('a.startCloudyLive()') || existsSync(adapter)) throw Error('已安装或存在同名文件')
if (body.split(line).length !== 2) throw Error('Cloudy 版本不匹配，未修改任何文件')
const eol = body.includes('\r\n') ? '\r\n' : '\n'
copyFileSync(new URL('./cloudy_live.go', import.meta.url), adapter, constants.COPYFILE_EXCL)
writeFileSync(path, body.replace(line, line + eol + '\t\ta.startCloudyLive()'))
console.log('已添加 Cloudy LIVE 连接模块，请重新编译 Cloudy。')
