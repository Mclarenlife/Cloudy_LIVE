export function rooms(engine, notify, change) {
  let socket = null,
    feed = null,
    id = '',
    members = [],
    room = '',
    waiting = '',
    name = '听众',
    feedTimer
  const { audio, queue } = engine
  const key = (s) => (s.file ? s.file.name + '|' + s.file.size : 'demo')
  const address = (path) => 'ws://' + location.host + path
  function send(msg) {
    if (socket?.readyState === 1) socket.send(JSON.stringify(msg))
  }
  function update(list) {
    members = list
    change(list)
  }
  function leave() {
    const old = socket
    socket = null
    old?.close()
    id = room = waiting = ''
    update([])
  }
  function disconnect() {
    clearTimeout(feedTimer)
    const old = feed
    feed = null
    old?.close()
    if (engine.mode === 'cloud') {
      engine.select(engine.index, false)
      update([])
    }
  }
  function join(code, nickname) {
    if (location.protocol === 'file:') return notify('请先运行项目中的 start.cmd 使用一起听')
    if (!/^([0-9a-f]{16})$/.test(code)) return notify('请输入有效的房间码')
    engine.init()
    disconnect()
    leave()
    if (engine.mode !== 'local') engine.select(engine.index, false)
    name = nickname.trim().slice(0, 16) || '听众'
    room = code
    const ws = (socket = new WebSocket(address('/room/' + code)))
    ws.onopen = () => send({ type: 'name', name })
    ws.onclose = () => {
      if (ws === socket) {
        leave()
        notify('房间已断开，请检查服务或人数限制')
      }
    }
    ws.onmessage = (event) => {
      if (ws !== socket) return
      const data = JSON.parse(event.data)
      if (data.type === 'you') id = data.id
      if (data.type === 'members') update(data.members)
      if (data.type === 'sync') {
        const i = queue.findIndex((s) => key(s) === data.song)
        if (i < 0) {
          audio.pause()
          if (waiting !== data.song) notify('请添加与房主相同的文件 · ' + data.song.split('|')[0])
          waiting = data.song
          return
        }
        waiting = ''
        if (i !== engine.index) engine.select(i, false)
        if (Math.abs(audio.currentTime - data.time) > 0.36) audio.currentTime = data.time
        if (data.playing && audio.paused) engine.start()
        if (!data.playing && !audio.paused) audio.pause()
      }
    }
  }
  function sync() {
    if (socket && engine.mode === 'local' && members[0]?.id === id)
      send({
        type: 'sync',
        song: key(queue[engine.index]),
        time: audio.currentTime,
        playing: !audio.paused,
      })
  }
  for (const event of ['playing', 'pause', 'seeked']) audio.addEventListener(event, sync)
  setInterval(sync, 850)
  function connect() {
    if (location.protocol === 'file:') return notify('请先运行项目中的 start.cmd 连接 Cloudy')
    disconnect()
    notify('正在等待 Cloudy 播放数据…')
    const ws = (feed = new WebSocket(address('/feed')))
    feedTimer = setTimeout(() => {
      if (feed === ws) {
        disconnect()
        notify('未收到数据，请检查 Cloudy 连接模块')
      }
    }, 5500)
    ws.onmessage = (event) => {
      if (feed !== ws) return
      clearTimeout(feedTimer)
      feedTimer = setTimeout(() => {
        if (feed === ws) {
          disconnect()
          notify('Cloudy 已停止发送数据')
        }
      }, 3500)
      if (room) leave()
      const frame = JSON.parse(event.data)
      const first = engine.mode !== 'cloud'
      engine.bridge(frame)
      if (first) notify('已连接 Cloudy')
      const list = frame.members.map((m, i) => ({ ...m, color: i % 2 ? '#65d5ff' : '#ff70c5' }))
      if (first || JSON.stringify(members) !== JSON.stringify(list)) update(list)
    }
    ws.onclose = () => {
      if (ws === feed) {
        disconnect()
        notify('Cloudy 连接已关闭')
      }
    }
  }
  return {
    connect,
    disconnect,
    leave,
    join,
    get room() {
      return room
    },
    get name() {
      return name
    },
    get members() {
      return members
    },
    get id() {
      return id
    },
    get guest() {
      return room && members.length && members[0].id !== id
    },
  }
}
