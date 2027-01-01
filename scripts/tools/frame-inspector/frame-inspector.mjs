export const MIN_ZOOM = 0.1;
export const MAX_ZOOM = 8;

export function clampZoom(value) {
  const numeric = Number(value);
  if (!Number.isFinite(numeric)) return 1;
  return Math.min(MAX_ZOOM, Math.max(MIN_ZOOM, numeric));
}

export function formatRgba(red, green, blue, alpha = 255) {
  const channel = (value) => Math.max(0, Math.min(255, Math.round(Number(value) || 0)));
  const r = channel(red), g = channel(green), b = channel(blue), a = channel(alpha);
  const hex = [r, g, b].map((value) => value.toString(16).padStart(2, "0")).join("").toUpperCase();
  return a === 255 ? `#${hex}` : `#${hex}${a.toString(16).padStart(2, "0").toUpperCase()}`;
}

export function pixelCoordinate(clientPosition, start, renderedSize, imageSize) {
  const size = Number(renderedSize), pixels = Number(imageSize);
  if (![clientPosition, start, size, pixels].every(Number.isFinite) || size <= 0 || pixels <= 0) return null;
  const value = Math.floor(((clientPosition - start) / size) * pixels);
  return Math.max(0, Math.min(pixels - 1, value));
}

export function formatBytes(bytes) {
  const value = Number(bytes);
  if (!Number.isFinite(value) || value < 0) return "—";
  if (value < 1024) return `${value} B`;
  const units = ["KB", "MB", "GB", "TB"];
  let scaled = value / 1024, index = 0;
  while (scaled >= 1024 && index < units.length - 1) { scaled /= 1024; index += 1; }
  return `${scaled.toFixed(scaled >= 10 ? 1 : 2)} ${units[index]}`;
}

function boot() {
  const byId = (id) => document.getElementById(id);
  const fileInput = byId("fileInput");
  const canvas = byId("frameCanvas");
  const ctx = canvas.getContext("2d", { willReadFrequently: true });
  const wrap = byId("canvasWrap");
  const sourceCanvas = document.createElement("canvas");
  const sourceContext = sourceCanvas.getContext("2d", { willReadFrequently: true });
  const state = { bitmap: null, file: null, zoom: 1, imageData: null, pointer: null, checker: true, grid: false };

  const announce = (message) => {
    const toast = byId("toast");
    toast.textContent = message;
    toast.classList.add("show");
    window.clearTimeout(announce.timer);
    announce.timer = window.setTimeout(() => toast.classList.remove("show"), 2400);
  };

  const setEnabled = (enabled) => {
    ["exportFrame", "copyColor", "zoomRange", "zoomOut", "fitFrame", "zoomIn", "actualSize"].forEach((id) => {
      byId(id).disabled = !enabled;
    });
  };

  const draw = () => {
    if (!state.bitmap) return;
    const width = Math.max(1, Math.round(state.bitmap.width * state.zoom));
    const height = Math.max(1, Math.round(state.bitmap.height * state.zoom));
    canvas.width = state.bitmap.width;
    canvas.height = state.bitmap.height;
    canvas.style.width = `${width}px`;
    canvas.style.height = `${height}px`;
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    ctx.drawImage(sourceCanvas, 0, 0);
    if (state.grid && state.zoom >= 4) {
      ctx.save();
      ctx.strokeStyle = "rgba(255,214,0,.32)";
      ctx.lineWidth = 1 / state.zoom;
      ctx.beginPath();
      for (let x = 1; x < canvas.width; x += 1) { ctx.moveTo(x, 0); ctx.lineTo(x, canvas.height); }
      for (let y = 1; y < canvas.height; y += 1) { ctx.moveTo(0, y); ctx.lineTo(canvas.width, y); }
      ctx.stroke();
      ctx.restore();
    }
    byId("zoomValue").value = `${Math.round(state.zoom * 100)}%`;
    byId("zoomRange").value = String(Math.round(state.zoom * 100));
    byId("canvasStatus").textContent = `${canvas.width.toLocaleString()} × ${canvas.height.toLocaleString()} px · ${Math.round(state.zoom * 100)}%`;
  };

  const setZoom = (next) => {
    state.zoom = clampZoom(next);
    draw();
  };

  const fit = () => {
    if (!state.bitmap) return;
    const availableWidth = Math.max(100, wrap.clientWidth - 56);
    const availableHeight = Math.max(100, wrap.clientHeight - 56);
    setZoom(Math.min(availableWidth / state.bitmap.width, availableHeight / state.bitmap.height, 1));
  };

  const updatePixel = (event) => {
    if (!state.bitmap) return;
    const rect = canvas.getBoundingClientRect();
    const x = pixelCoordinate(event.clientX, rect.left, rect.width, canvas.width);
    const y = pixelCoordinate(event.clientY, rect.top, rect.height, canvas.height);
    if (x === null || y === null) return;
    const pixel = sourceContext.getImageData(x, y, 1, 1).data;
    const hex = formatRgba(pixel[0], pixel[1], pixel[2], pixel[3]);
    state.pointer = { x, y, pixel: Array.from(pixel), hex };
    byId("pixelSwatch").style.backgroundColor = `rgba(${pixel[0]}, ${pixel[1]}, ${pixel[2]}, ${pixel[3] / 255})`;
    byId("pixelHex").textContent = hex;
    byId("pixelPosition").textContent = `${x}, ${y}`;
    byId("pixelRgba").textContent = pixel.join(", ");
    byId("cursorStatus").textContent = `X ${x} · Y ${y}`;
    byId("copyColor").disabled = false;
  };

  const loadFile = async (file) => {
    if (!file) return;
    if (!file.type.startsWith("image/") && !/\.(png|jpe?g|webp|bmp|gif)$/i.test(file.name)) {
      announce("Choose a supported image file.");
      return;
    }
    try {
      const bitmap = await createImageBitmap(file);
      if (bitmap.width < 1 || bitmap.height < 1) throw new Error("Image dimensions are empty.");
      if (state.bitmap) state.bitmap.close?.();
      state.bitmap = bitmap;
      state.file = file;
      sourceCanvas.width = bitmap.width;
      sourceCanvas.height = bitmap.height;
      sourceContext.clearRect(0, 0, bitmap.width, bitmap.height);
      sourceContext.drawImage(bitmap, 0, 0);
      byId("fileName").textContent = file.name;
      byId("dimensions").textContent = `${bitmap.width.toLocaleString()} × ${bitmap.height.toLocaleString()}`;
      byId("format").textContent = file.type || file.name.split(".").pop().toUpperCase();
      byId("fileSize").textContent = formatBytes(file.size);
      byId("previewTitle").textContent = file.name;
      byId("renderState").textContent = "FRAME LOADED";
      byId("emptyState").hidden = true;
      canvas.hidden = false;
      setEnabled(true);
      fit();
      announce("Frame loaded locally.");
    } catch (error) {
      announce(`Could not decode frame: ${error instanceof Error ? error.message : "unknown error"}`);
    }
  };

  byId("openFile").addEventListener("click", () => fileInput.click());
  byId("emptyOpen").addEventListener("click", () => fileInput.click());
  byId("dropzone").addEventListener("keydown", (event) => {
    if (event.key === "Enter" || event.key === " ") { event.preventDefault(); fileInput.click(); }
  });
  fileInput.addEventListener("change", () => loadFile(fileInput.files?.[0]));
  ["dragenter", "dragover"].forEach((type) => wrap.addEventListener(type, (event) => {
    event.preventDefault(); byId("dropzone").classList.add("dragging");
  }));
  ["dragleave", "drop"].forEach((type) => wrap.addEventListener(type, (event) => {
    event.preventDefault(); byId("dropzone").classList.remove("dragging");
  }));
  wrap.addEventListener("drop", (event) => loadFile(event.dataTransfer?.files?.[0]));
  canvas.addEventListener("pointermove", updatePixel);
  canvas.addEventListener("pointerleave", () => {
    byId("cursorStatus").textContent = "X — · Y —";
  });
  byId("pixelGrid").addEventListener("change", (event) => { state.grid = event.target.checked; draw(); });
  byId("checkerboard").addEventListener("change", (event) => {
    state.checker = event.target.checked; wrap.classList.toggle("checker", state.checker);
  });
  byId("zoomRange").addEventListener("input", (event) => setZoom(Number(event.target.value) / 100));
  byId("zoomOut").addEventListener("click", () => setZoom(state.zoom / 1.25));
  byId("zoomIn").addEventListener("click", () => setZoom(state.zoom * 1.25));
  byId("actualSize").addEventListener("click", () => setZoom(1));
  byId("fitFrame").addEventListener("click", fit);
  byId("copyColor").addEventListener("click", async () => {
    if (!state.pointer) return;
    try { await navigator.clipboard.writeText(state.pointer.hex); announce(`Copied ${state.pointer.hex}`); }
    catch { announce("Clipboard access is unavailable in this browser context."); }
  });
  byId("exportFrame").addEventListener("click", () => {
    if (!state.bitmap) return;
    sourceCanvas.toBlob((blob) => {
      if (!blob) { announce("PNG export failed."); return; }
      const url = URL.createObjectURL(blob);
      const link = document.createElement("a");
      link.href = url;
      link.download = `${(state.file?.name || "hyr-frame").replace(/\.[^.]+$/, "")}-inspection.png`;
      link.click();
      URL.revokeObjectURL(url);
      announce("PNG export created.");
    }, "image/png");
  });
  canvas.addEventListener("keydown", (event) => {
    if (!state.bitmap) return;
    if (event.key === "+" || event.key === "=") { event.preventDefault(); setZoom(state.zoom * 1.25); }
    else if (event.key === "-") { event.preventDefault(); setZoom(state.zoom / 1.25); }
    else if (event.key === "0") { event.preventDefault(); fit(); }
    else if (event.key === "1") { event.preventDefault(); setZoom(1); }
  });
  window.addEventListener("resize", () => { if (state.bitmap && state.zoom < 0.5) fit(); });
  wrap.classList.toggle("checker", state.checker);
}

if (typeof document !== "undefined") boot();
