import { analyse } from './score.js'
self.onmessage = ({ data: { samples, rate } }) => self.postMessage(analyse(samples, rate))
