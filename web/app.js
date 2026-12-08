(() => {
  const PRESET_DEFAULTS = {
    flat_vector: { colors: 12, maxDim: 1024, curves: "bezier", filter: "bilateral", bezier: 0.22, corner: 48, backing: true, subtractOverlaps: false },
    low_poly:    { colors: 12, maxDim: 1024, curves: "lines",  filter: "median",    bezier: 0.18, corner: 45, backing: true, subtractOverlaps: false },
    badge:       { colors: 10, maxDim: 1024, curves: "bezier", filter: "bilateral", bezier: 0.18, corner: 42, backing: true, subtractOverlaps: false },
    embroidery:  { colors: 8,  maxDim: 768,  curves: "bezier", filter: "bilateral", bezier: 0.25, corner: 45, backing: false, subtractOverlaps: true },
  };

  const $ = (id) => document.getElementById(id);

  const elStatus     = $("engine-status");
  const elDropzone   = $("dropzone");
  const elFileInput  = $("file-input");
  const elBtnCopy    = $("btn-copy-svg");
  const elBtnDown    = $("btn-download-svg");
  const elBtnReset   = $("btn-reset-view");
  const elStats      = $("trace-stats");
  const elEmpty      = $("empty-state");
  const elStage      = $("canvas-stage");
  const elLayerVec   = $("layer-vector");
  const elLayerRas   = $("layer-raster");
  const elRasterImg  = $("raster-img");
  const elSplit      = $("split-handle");
  const elBusy       = $("busy-overlay");
  const elViewport   = $("viewport");
  const elPalPanel   = $("palette-panel");
  const elPalSwatch  = $("palette-swatches");

  const elColors     = $("opt-colors");
  const elMaxDim     = $("opt-maxdim");
  const elCurves     = $("opt-curves");
  const elFilter     = $("opt-filter");
  const elBezier     = $("opt-bezier");
  const elCorner     = $("opt-corner");
  const elRemoveBg   = $("opt-remove-bg");
  const elBacking    = $("opt-backing");

  let activePreset = "flat_vector";
  let viewMode = "split";
  let splitPct = 50;
  let zoom = 1;
  let panX = 0;
  let panY = 0;

  let currentImage = null; // { name, width, height, rgba: Uint8Array, url }
  let currentSvg = "";
  let wasmReady = false;
  let jobCounter = 0;
  let debounceTimer = null;

  const worker = new Worker("worker.js");
  worker.onmessage = (e) => {
    const msg = e.data;
    if (msg.type === "ready") {
      wasmReady = true;
      elStatus.textContent = "WASM Ready";
      elStatus.className = "status-pill ready";
      if (currentImage) scheduleTrace(0);
    } else if (msg.type === "init_error") {
      elStatus.textContent = "WASM Not Built";
      elStatus.className = "status-pill error";
      elStatus.title = msg.error;
    } else if (msg.type === "trace_result") {
      if (msg.jobId !== jobCounter) return; // stale job
      elBusy.hidden = true;
      const r = msg.result;
      if (!r || !r.ok) {
        elStats.textContent = `Trace error: ${r ? r.error : "unknown"}`;
        return;
      }
      currentSvg = r.svg;
      elLayerVec.innerHTML = currentSvg;
      elBtnCopy.disabled = false;
      elBtnDown.disabled = false;

      const kb = (new Blob([currentSvg]).size / 1024).toFixed(1);
      elStats.textContent = `${r.layerCount} layers · ${kb} KB · ${Math.round(r.elapsedMs)} ms`;

      if (Array.isArray(r.palette) && r.palette.length > 0) {
        elPalPanel.hidden = false;
        elPalSwatch.innerHTML = "";
        const seen = new Set();
        for (const hex of r.palette) {
          if (seen.has(hex)) continue;
          seen.add(hex);
          const sw = document.createElement("div");
          sw.className = "swatch";
          sw.style.background = hex;
          sw.title = hex;
          elPalSwatch.appendChild(sw);
        }
      }
    }
  };
  worker.postMessage({ type: "init" });

  function readOptions() {
    const p = PRESET_DEFAULTS[activePreset] || PRESET_DEFAULTS.flat_vector;
    return {
      preset: activePreset,
      maxColors: parseInt(elColors.value, 10),
      maxImageDim: parseInt(elMaxDim.value, 10),
      curveMode: elCurves.value,
      preFilter: elFilter.value,
      bezierErrorMm: parseFloat(elBezier.value),
      simplifyToleranceMm: parseFloat(elBezier.value),
      cornerAngleDeg: parseFloat(elCorner.value),
      removeBackground: elRemoveBg.checked,
      backingSilhouette: elBacking.checked,
      subtractOverlaps: p.subtractOverlaps,
    };
  }

  function syncLabels() {
    $("val-colors").textContent = elColors.value;
    $("val-maxdim").textContent = `${elMaxDim.value} px`;
    $("val-bezier").textContent = parseFloat(elBezier.value).toFixed(2);
    $("val-corner").textContent = `${elCorner.value}°`;
  }

  function applyPreset(name) {
    activePreset = name;
    const d = PRESET_DEFAULTS[name];
    if (!d) return;
    elColors.value = d.colors;
    elMaxDim.value = d.maxDim;
    elCurves.value = d.curves;
    elFilter.value = d.filter;
    elBezier.value = d.bezier;
    elCorner.value = d.corner;
    elBacking.checked = d.backing;
    syncLabels();

    document.querySelectorAll(".preset-btn").forEach((b) => {
      b.classList.toggle("active", b.dataset.preset === name);
    });
    scheduleTrace(80);
  }

  function scheduleTrace(delayMs = 150) {
    if (!currentImage || !wasmReady) return;
    clearTimeout(debounceTimer);
    debounceTimer = setTimeout(() => {
      const id = ++jobCounter;
      elBusy.hidden = false;
      const copy = new Uint8Array(currentImage.rgba);
      worker.postMessage(
        {
          type: "trace",
          jobId: id,
          rgbaBuffer: copy.buffer,
          width: currentImage.width,
          height: currentImage.height,
          options: readOptions(),
        },
        [copy.buffer]
      );
    }, delayMs);
  }

  async function loadImageFile(file) {
    if (!file || !file.type.startsWith("image/")) return;
    const url = URL.createObjectURL(file);
    try {
      const bmp = await createImageBitmap(file);
      const canvas = document.createElement("canvas");
      canvas.width = bmp.width;
      canvas.height = bmp.height;
      const ctx = canvas.getContext("2d");
      ctx.drawImage(bmp, 0, 0);
      const imgData = ctx.getImageData(0, 0, bmp.width, bmp.height);
      bmp.close();

      if (currentImage && currentImage.url) URL.revokeObjectURL(currentImage.url);
      currentImage = {
        name: file.name.replace(/\.[^.]+$/, "") || "traced",
        width: imgData.width,
        height: imgData.height,
        rgba: new Uint8Array(imgData.data.buffer),
        url,
      };

      elRasterImg.src = url;
      elEmpty.hidden = true;
      elStage.hidden = false;
      resetView();
      scheduleTrace(0);
    } catch (err) {
      elStats.textContent = `Could not decode image: ${err}`;
    }
  }

  function updateTransform() {
    elStage.style.transform = `translate(${panX}px, ${panY}px) scale(${zoom})`;
  }

  function updateViewMode() {
    if (viewMode === "split") {
      elLayerVec.hidden = false;
      elLayerRas.hidden = false;
      elSplit.hidden = false;
      elLayerRas.style.clipPath = `inset(0 ${100 - splitPct}% 0 0)`;
      elSplit.style.left = `${splitPct}%`;
    } else if (viewMode === "vector") {
      elLayerVec.hidden = false;
      elLayerRas.hidden = true;
      elSplit.hidden = true;
    } else {
      elLayerVec.hidden = true;
      elLayerRas.hidden = false;
      elSplit.hidden = true;
      elLayerRas.style.clipPath = "none";
    }
  }

  function resetView() {
    zoom = 1;
    panX = 0;
    panY = 0;
    splitPct = 50;
    updateTransform();
    updateViewMode();
  }

  // Dropzone & paste
  elDropzone.addEventListener("click", () => elFileInput.click());
  elFileInput.addEventListener("change", () => {
    if (elFileInput.files && elFileInput.files[0]) loadImageFile(elFileInput.files[0]);
  });
  ["dragenter", "dragover"].forEach((ev) => {
    elDropzone.addEventListener(ev, (e) => { e.preventDefault(); elDropzone.classList.add("dragover"); });
  });
  ["dragleave", "drop"].forEach((ev) => {
    elDropzone.addEventListener(ev, (e) => { e.preventDefault(); elDropzone.classList.remove("dragover"); });
  });
  elDropzone.addEventListener("drop", (e) => {
    const f = e.dataTransfer && e.dataTransfer.files && e.dataTransfer.files[0];
    if (f) loadImageFile(f);
  });
  window.addEventListener("paste", (e) => {
    const items = e.clipboardData && e.clipboardData.items;
    if (!items) return;
    for (const it of items) {
      if (it.type.startsWith("image/")) {
        loadImageFile(it.getAsFile());
        break;
      }
    }
  });

  // Presets & controls
  $("preset-grid").addEventListener("click", (e) => {
    const btn = e.target.closest(".preset-btn");
    if (btn) applyPreset(btn.dataset.preset);
  });

  [elColors, elMaxDim, elBezier, elCorner].forEach((el) => {
    el.addEventListener("input", () => { syncLabels(); scheduleTrace(160); });
  });
  [elCurves, elFilter, elRemoveBg, elBacking].forEach((el) => {
    el.addEventListener("change", () => scheduleTrace(60));
  });

  $("view-modes").addEventListener("click", (e) => {
    const btn = e.target.closest(".mode-btn");
    if (!btn) return;
    viewMode = btn.dataset.mode;
    document.querySelectorAll(".mode-btn").forEach((b) => b.classList.toggle("active", b === btn));
    updateViewMode();
  });

  elBtnReset.addEventListener("click", resetView);

  // Split handle drag
  let draggingSplit = false;
  elSplit.addEventListener("pointerdown", (e) => {
    draggingSplit = true;
    elSplit.setPointerCapture(e.pointerId);
    e.stopPropagation();
  });
  elSplit.addEventListener("pointermove", (e) => {
    if (!draggingSplit) return;
    const rect = elStage.getBoundingClientRect();
    splitPct = Math.max(0, Math.min(100, ((e.clientX - rect.left) / rect.width) * 100));
    updateViewMode();
  });
  elSplit.addEventListener("pointerup", () => { draggingSplit = false; });

  // Viewport pan & wheel zoom
  let panning = false, lastX = 0, lastY = 0;
  elViewport.addEventListener("pointerdown", (e) => {
    if (draggingSplit || !currentImage) return;
    panning = true;
    lastX = e.clientX;
    lastY = e.clientY;
  });
  window.addEventListener("pointermove", (e) => {
    if (!panning) return;
    panX += e.clientX - lastX;
    panY += e.clientY - lastY;
    lastX = e.clientX;
    lastY = e.clientY;
    updateTransform();
  });
  window.addEventListener("pointerup", () => { panning = false; });
  elViewport.addEventListener("wheel", (e) => {
    if (!currentImage) return;
    e.preventDefault();
    const factor = e.deltaY < 0 ? 1.12 : 1 / 1.12;
    zoom = Math.max(0.25, Math.min(10, zoom * factor));
    updateTransform();
  }, { passive: false });

  // Copy & download
  elBtnCopy.addEventListener("click", async () => {
    if (!currentSvg) return;
    await navigator.clipboard.writeText(currentSvg);
    const orig = elBtnCopy.textContent;
    elBtnCopy.textContent = "Copied!";
    setTimeout(() => { elBtnCopy.textContent = orig; }, 1200);
  });

  elBtnDown.addEventListener("click", () => {
    if (!currentSvg) return;
    const blob = new Blob([currentSvg], { type: "image/svg+xml;charset=utf-8" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = `${currentImage ? currentImage.name : "traced"}.svg`;
    a.click();
    setTimeout(() => URL.revokeObjectURL(a.href), 1000);
  });

  syncLabels();
})();
