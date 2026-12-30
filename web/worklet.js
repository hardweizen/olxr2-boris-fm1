// machine.js is put in front of this file by pack.js
registerProcessor('fm1', class extends AudioWorkletProcessor {
  constructor(options) {
    super();
    this.host = new Host(options.processorOptions, (d) => this.port.postMessage(d));
    this.port.onmessage = (e) => this.host.receive(e.data);
  }
  process(_, outputs) { this.host.process(outputs[0][0], outputs[0][1], currentTime); return true; }
});
