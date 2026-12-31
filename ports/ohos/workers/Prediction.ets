import { worker, MessageEvents, ThreadWorkerGlobalScope } from '@kit.ArkTS'
import { invoke } from 'libagent25.so'
import { Packet } from '../Protocol'

const port: ThreadWorkerGlobalScope = worker.workerPort
port.onmessage = (event: MessageEvents): void => {
  const packet: Packet = event.data as Packet
  const result = invoke(packet.op, packet.key, packet.word, packet.left)
  if (packet.op === 'open' || packet.op === 'hint') {
    port.postMessage(new Packet(packet.op, packet.id, '', result))
  }
  if (packet.op === 'close') port.close()
}

