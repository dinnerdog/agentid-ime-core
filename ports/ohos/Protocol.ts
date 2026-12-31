export class Packet {
  op: string
  id: number
  key: string
  word: string
  left: string

  constructor(op: string, id: number, key: string = '', word: string = '', left: string = '') {
    this.op = op
    this.id = id
    this.key = key
    this.word = word
    this.left = left
  }
}
