/* EatsTrace Web Worker — runs eatstrace_wasm off the main UI thread */
let modulePromise = null;

function initModule() {
  if (!modulePromise) {
    importScripts("eatstrace_wasm.js");
    modulePromise = createEatsTraceModule();
  }
  return modulePromise;
}

self.onmessage = async (e) => {
  const msg = e.data;
  if (msg.type === "init") {
    try {
      await initModule();
      self.postMessage({ type: "ready" });
    } catch (err) {
      self.postMessage({ type: "init_error", error: String(err) });
    }
    return;
  }

  if (msg.type === "trace") {
    try {
      const mod = await initModule();
      const rgba = new Uint8Array(msg.rgbaBuffer);
      const res = mod.traceRgbaToSvg(rgba, msg.width, msg.height, msg.options);
      self.postMessage({ type: "trace_result", jobId: msg.jobId, result: res });
    } catch (err) {
      self.postMessage({
        type: "trace_result",
        jobId: msg.jobId,
        result: { ok: false, error: String(err) },
      });
    }
  }
};
