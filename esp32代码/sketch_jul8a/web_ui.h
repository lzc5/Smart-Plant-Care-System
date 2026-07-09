/*
 * web_ui.h — Web 操作界面 (HTML/CSS/JS)
 *
 * 单页面应用，包含实时预览、拍照控制、照片管理和状态监控。
 * 使用 C++ Raw String Literal，直接嵌入 Flash，无需 SPIFFS 文件系统。
 */

#ifndef WEB_UI_H
#define WEB_UI_H

const char INDEX_HTML[] = R"====(
<!DOCTYPE html>
<html lang="zh-CN">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, user-scalable=no">
<title>ESP32-S3-EYE YOLO Capture</title>
<style>
  :root {
    --bg: #0f0f1a;
    --card: #1a1a2e;
    --border: #2a2a4a;
    --text: #e0e0e0;
    --muted: #8888aa;
    --accent: #ff4757;
    --accent-hover: #ff6b7a;
    --green: #2ed573;
    --blue: #1e90ff;
    --orange: #ffa502;
    --radius: 12px;
    --font: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;
  }
  * { margin:0; padding:0; box-sizing:border-box; }
  body {
    font-family: var(--font);
    background: var(--bg);
    color: var(--text);
    min-height: 100vh;
    min-height: 100dvh;
    display: flex;
    flex-direction: column;
    align-items: center;
    padding: 12px;
    gap: 12px;
  }

  /* ---- Header ---- */
  .header {
    width: 100%; max-width: 720px;
    display: flex; align-items: center; justify-content: space-between;
    gap: 10px; flex-wrap: wrap;
  }
  .logo { font-size: 1.3rem; font-weight: 700; letter-spacing: -0.5px; }
  .logo span { color: var(--accent); }
  .badge {
    font-size: 0.7rem; padding: 4px 10px; border-radius: 20px;
    font-weight: 600; text-transform: uppercase; letter-spacing: 0.5px;
  }
  .badge-on  { background: #2ed57322; color: var(--green); border: 1px solid #2ed57344; }
  .badge-off { background: #ff475722; color: var(--accent); border: 1px solid #ff475744; }

  /* ---- Preview ---- */
  .preview-card {
    width: 100%; max-width: 720px;
    background: var(--card); border: 1px solid var(--border);
    border-radius: var(--radius); overflow: hidden;
    position: relative;
    aspect-ratio: 4/3;
  }
  .preview-card img {
    width: 100%; height: 100%; object-fit: contain;
    display: block; background: #000;
  }
  .preview-overlay {
    position: absolute; top: 0; left: 0; right: 0; bottom: 0;
    display: flex; align-items: center; justify-content: center;
    pointer-events: none;
  }
  .preview-overlay.flash {
    animation: flash 0.4s ease-out;
  }
  @keyframes flash {
    0%   { background: rgba(255,255,255,0.7); }
    100% { background: rgba(255,255,255,0); }
  }
  .stream-error {
    position: absolute; inset: 0;
    display: flex; align-items: center; justify-content: center;
    background: var(--card); color: var(--muted); font-size: 0.95rem;
  }

  /* ---- Controls ---- */
  .controls {
    width: 100%; max-width: 720px;
    display: flex; gap: 10px; flex-wrap: wrap; align-items: center;
  }
  .btn {
    border: none; border-radius: var(--radius); padding: 12px 24px;
    font-size: 1rem; font-weight: 600; cursor: pointer; transition: all 0.2s;
    font-family: var(--font); display: inline-flex; align-items: center; gap: 6px;
    white-space: nowrap;
  }
  .btn:active { transform: scale(0.96); }
  .btn-capture {
    background: var(--accent); color: #fff; flex: 1; min-width: 140px;
    justify-content: center; font-size: 1.15rem; padding: 16px 24px;
    box-shadow: 0 4px 20px rgba(255,71,87,0.35);
  }
  .btn-capture:hover { background: var(--accent-hover); }
  .btn-capture:disabled { background: #555; box-shadow: none; cursor: not-allowed; }
  .btn-burst {
    background: var(--border); color: var(--text); flex-shrink: 0;
  }
  .btn-burst:hover { background: #3a3a5a; }
  .btn-burst.active { background: var(--orange); color: #000; }
  .burst-select {
    background: var(--card); color: var(--text); border: 1px solid var(--border);
    border-radius: var(--radius); padding: 10px 14px; font-size: 0.95rem;
    font-family: var(--font); cursor: pointer;
  }

  /* ---- Gallery ---- */
  .gallery-section {
    width: 100%; max-width: 720px;
    background: var(--card); border: 1px solid var(--border);
    border-radius: var(--radius); padding: 16px;
  }
  .gallery-header {
    display: flex; align-items: center; justify-content: space-between;
    margin-bottom: 12px;
  }
  .gallery-header h2 { font-size: 1rem; font-weight: 600; }
  .gallery-count { color: var(--muted); font-size: 0.85rem; }
  .gallery-grid {
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(100px, 1fr));
    gap: 8px;
  }
  .gallery-item {
    position: relative; aspect-ratio: 4/3;
    background: #000; border-radius: 8px; overflow: hidden;
    border: 1px solid var(--border); cursor: pointer;
    transition: border-color 0.2s;
  }
  .gallery-item:hover { border-color: var(--accent); }
  .gallery-item img {
    width: 100%; height: 100%; object-fit: cover;
  }
  .gallery-item .actions {
    position: absolute; bottom: 0; left: 0; right: 0;
    display: flex; gap: 2px;
    background: linear-gradient(transparent, rgba(0,0,0,0.8));
    padding: 4px; opacity: 0; transition: opacity 0.2s;
  }
  .gallery-item:hover .actions { opacity: 1; }
  .actions button {
    flex: 1; font-size: 0.65rem; padding: 4px 2px; border: none;
    border-radius: 4px; cursor: pointer; font-weight: 600;
    font-family: var(--font); color: #fff;
  }
  .btn-dl { background: var(--blue); }
  .btn-del { background: var(--accent); }

  .gallery-empty {
    text-align: center; color: var(--muted); padding: 24px;
    font-size: 0.9rem;
  }

  /* ---- Status bar ---- */
  .status-bar {
    width: 100%; max-width: 720px;
    display: flex; gap: 16px; flex-wrap: wrap;
    font-size: 0.75rem; color: var(--muted);
    justify-content: center;
  }
  .status-bar .dot {
    display: inline-block; width: 7px; height: 7px; border-radius: 50%;
    margin-right: 4px;
  }
  .dot-g { background: var(--green); }
  .dot-r { background: var(--accent); }

  /* ---- Toast ---- */
  .toast {
    position: fixed; bottom: 24px; left: 50%; transform: translateX(-50%);
    background: #222; color: #fff; padding: 12px 28px; border-radius: 24px;
    font-size: 0.9rem; font-weight: 600; z-index: 999;
    box-shadow: 0 4px 24px rgba(0,0,0,0.5); opacity: 0;
    transition: opacity 0.3s; pointer-events: none;
  }
  .toast.show { opacity: 1; }
  .toast.success { background: #2ed573; color: #000; }
  .toast.error { background: var(--accent); }

  @media (max-width: 480px) {
    body { padding: 8px; gap: 8px; }
    .btn { padding: 10px 16px; font-size: 0.9rem; }
    .btn-capture { font-size: 1rem; padding: 14px 16px; }
    .gallery-grid { grid-template-columns: repeat(auto-fill, minmax(76px, 1fr)); }
  }
</style>
</head>
<body>

<!-- Header -->
<div class="header">
  <div class="logo">📸 ESP32-S3<span>EYE</span></div>
  <div>
    <span id="badge-sd" class="badge badge-off">SD ?</span>
    <span id="badge-psram" class="badge badge-on" style="margin-left:4px">PSRAM ✓</span>
  </div>
</div>

<!-- Live Preview -->
<div class="preview-card" id="preview-card">
  <img id="stream" src="/stream" alt="Live Preview" onerror="streamError()" onload="streamOk()" />
  <div class="preview-overlay" id="flash-overlay"></div>
  <div class="stream-error" id="stream-error" style="display:none">
    ⚠️ 实时流连接中... 请稍候
  </div>
</div>

<!-- Controls -->
<div class="controls">
  <button class="btn btn-capture" id="btn-capture" onclick="capture()">
    📷 拍照
  </button>
  <select class="burst-select" id="burst-count" onchange="updateBurstUI()">
    <option value="1">×1 单张</option>
    <option value="3">×3 连拍</option>
    <option value="5">×5 连拍</option>
    <option value="10">×10 连拍</option>
  </select>
  <button class="btn btn-burst" id="btn-burst" onclick="startBurst()">
    ⚡ 连拍
  </button>
</div>

<!-- Gallery -->
<div class="gallery-section">
  <div class="gallery-header">
    <h2>📁 照片</h2>
    <span class="gallery-count" id="photo-count">0 张</span>
    <button class="btn" style="background:var(--border);color:var(--text);padding:6px 12px;font-size:0.75rem;"
            onclick="downloadAll()">📥 下载全部</button>
  </div>
  <div class="gallery-grid" id="gallery"></div>
  <div class="gallery-empty" id="gallery-empty">还没有照片，点上方按钮开始拍照吧 📷</div>
</div>

<!-- Status -->
<div class="status-bar">
  <span><span class="dot dot-g" id="dot-stream"></span>预览</span>
  <span id="status-ip">🌐 192.168.4.1</span>
  <span id="status-sd-space"></span>
  <span id="status-photos">🖼️ 0</span>
</div>

<!-- Toast -->
<div class="toast" id="toast"></div>

<script>
// ===== State =====
let capturing = false;
let streamOkFlag = false;
let knownPhotos = [];

// ===== Init =====
document.addEventListener('DOMContentLoaded', () => {
  updateBurstUI();
  loadPhotos();
});

// ===== Stream error handling =====
let streamRetryTimer;
function streamError() {
  streamOkFlag = false;
  document.getElementById('stream-error').style.display = 'flex';
  document.getElementById('dot-stream').className = 'dot dot-r';
  clearTimeout(streamRetryTimer);
  streamRetryTimer = setTimeout(() => {
    const img = document.getElementById('stream');
    img.src = '/stream?' + Date.now();
  }, 3000);
}
function streamOk() {
  streamOkFlag = true;
  document.getElementById('stream-error').style.display = 'none';
  document.getElementById('dot-stream').className = 'dot dot-g';
}

// ===== Burst UI =====
function updateBurstUI() {
  const n = document.getElementById('burst-count').value;
  const btn = document.getElementById('btn-burst');
  if (n === '1') {
    btn.textContent = '⚡ 连拍';
    btn.classList.remove('active');
  } else {
    btn.textContent = '⚡ 连拍 ×' + n;
    if (!btn.classList.contains('active')) btn.classList.add('active');
  }
}

// ===== Single Capture =====
async function capture() {
  if (capturing) return;
  capturing = true;
  const btn = document.getElementById('btn-capture');
  btn.disabled = true;
  btn.textContent = '⏳ 拍照中...';

  try {
    const resp = await fetch('/capture');
    if (!resp.ok) throw new Error('HTTP ' + resp.status);

    // 检测响应类型: JSON(有SD卡) 或 直接下载(无SD卡)
    const ct = resp.headers.get('Content-Type') || '';
    if (ct.includes('image/jpeg')) {
      // 无 SD 卡模式 — 直接触发下载
      const blob = await resp.blob();
      const url = URL.createObjectURL(blob);
      const a = document.createElement('a');
      const disp = resp.headers.get('Content-Disposition') || '';
      const m = disp.match(/filename="(.+)"/);
      a.href = url;
      a.download = m ? m[1] : ('photo_' + Date.now() + '.jpg');
      document.body.appendChild(a);
      a.click();
      document.body.removeChild(a);
      URL.revokeObjectURL(url);
      flashPreview();
      toast('✅ 照片已下载', 'success');
    } else {
      // 有 SD 卡模式 — JSON 响应
      const data = await resp.json();
      if (data.success) {
        flashPreview();
        toast('✅ ' + data.name + ' 保存成功', 'success');
        await loadPhotos();
      } else {
        toast('❌ ' + (data.error || '拍照失败'), 'error');
      }
    }
  } catch (e) {
    toast('❌ 请求失败: ' + e.message, 'error');
  }

  btn.disabled = false;
  btn.textContent = '📷 拍照';
  capturing = false;
}

// ===== Burst Capture =====
async function startBurst() {
  const n = parseInt(document.getElementById('burst-count').value);
  if (n === 1) { capture(); return; }
  if (capturing) return;
  capturing = true;

  const btn = document.getElementById('btn-burst');
  const btnOrig = btn.textContent;
  btn.disabled = true;
  document.getElementById('btn-capture').disabled = true;

  for (let i = 0; i < n; i++) {
    btn.textContent = '📸 ' + (i+1) + '/' + n;
    try {
      const resp = await fetch('/capture');
      const ct = resp.headers.get('Content-Type') || '';
      if (ct.includes('image/jpeg')) {
        // 无 SD 卡 — 下载
        const blob = await resp.blob();
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        const disp = resp.headers.get('Content-Disposition') || '';
        const m = disp.match(/filename="(.+)"/);
        a.href = url;
        a.download = m ? m[1] : ('photo_' + Date.now() + '.jpg');
        document.body.appendChild(a);
        a.click();
        document.body.removeChild(a);
        URL.revokeObjectURL(url);
      } else {
        const data = await resp.json();
        if (data.success) {
          flashPreview();
        }
      }
    } catch(e) {
      toast('❌ 第' + (i+1) + '张失败: ' + e.message, 'error');
    }
    if (i < n - 1) await sleep(400);
  }

  toast('✅ 连拍完成 — ' + n + ' 张已保存', 'success');
  await loadPhotos();
  btn.disabled = false;
  btn.textContent = btnOrig;
  document.getElementById('btn-capture').disabled = false;
  capturing = false;
}

function sleep(ms) { return new Promise(r => setTimeout(r, ms)); }

// ===== Load photo list =====
async function loadPhotos() {
  try {
    const resp = await fetch('/list');
    const data = await resp.json();
    knownPhotos = data.photos || [];
    renderGallery();
    document.getElementById('photo-count').textContent = knownPhotos.length + ' 张';
    document.getElementById('status-photos').textContent = '🖼️ ' + knownPhotos.length;
    if (data.sd_free_mb !== undefined) {
      document.getElementById('status-sd-space').textContent = '💾 ' + data.sd_free_mb + 'MB';
    }
    if (data.sd_ok) {
      document.getElementById('badge-sd').textContent = 'SD ✓';
      document.getElementById('badge-sd').className = 'badge badge-on';
    } else {
      document.getElementById('badge-sd').textContent = 'SD ?';
      document.getElementById('badge-sd').className = 'badge badge-off';
    }
  } catch(e) {
    console.error('loadPhotos:', e);
  }
}

// ===== Render gallery =====
function renderGallery() {
  const grid = document.getElementById('gallery');
  const empty = document.getElementById('gallery-empty');

  if (knownPhotos.length === 0) {
    grid.innerHTML = '';
    empty.style.display = 'block';
    return;
  }
  empty.style.display = 'none';

  // Show newest first
  const photos = [...knownPhotos].reverse();
  grid.innerHTML = photos.map(p => `
    <div class="gallery-item" onclick="downloadPhoto('${p.name}')">
      <img src="/photo?name=${p.name}" alt="${p.name}" loading="lazy"
           onerror="this.src='data:image/svg+xml,<svg xmlns=%22http://www.w3.org/2000/svg%22 width=%22100%22 height=%2275%22><rect fill=%22%23333%22 width=%22100%22 height=%2275%22/><text fill=%22%23888%22 x=%2250%22 y=%2242%22 text-anchor=%22middle%22 font-size=%2210%22>?</text></svg>'">
      <div class="actions">
        <button class="btn-dl" onclick="event.stopPropagation();downloadPhoto('${p.name}')">⬇ 下载</button>
        <button class="btn-del" onclick="event.stopPropagation();deletePhoto('${p.name}')">🗑</button>
      </div>
    </div>
  `).join('');
}

// ===== Download single photo =====
function downloadPhoto(name) {
  window.open('/photo?name=' + encodeURIComponent(name), '_blank');
}

// ===== Download all photos =====
function downloadAll() {
  if (knownPhotos.length === 0) {
    toast('⚠️ 还没有照片可以下载', '');
    return;
  }
  toast('📥 开始下载 ' + knownPhotos.length + ' 张...', 'success');
  knownPhotos.forEach((p, i) => {
    setTimeout(() => downloadPhoto(p.name), i * 300);
  });
}

// ===== Delete photo =====
async function deletePhoto(name) {
  if (!confirm('确定删除 ' + name + ' ？')) return;
  try {
    const resp = await fetch('/delete?name=' + encodeURIComponent(name));
    const data = await resp.json();
    if (data.success) {
      toast('🗑 ' + name + ' 已删除');
      await loadPhotos();
    } else {
      toast('❌ 删除失败', 'error');
    }
  } catch(e) {
    toast('❌ 请求失败', 'error');
  }
}

// ===== Flash animation =====
function flashPreview() {
  const overlay = document.getElementById('flash-overlay');
  overlay.classList.remove('flash');
  void overlay.offsetWidth; // reflow
  overlay.classList.add('flash');
}

// ===== Toast =====
let toastTimer;
function toast(msg, cls) {
  const el = document.getElementById('toast');
  el.textContent = msg;
  el.className = 'toast ' + (cls || '');
  clearTimeout(toastTimer);
  requestAnimationFrame(() => el.classList.add('show'));
  toastTimer = setTimeout(() => el.classList.remove('show'), 2200);
}

// ===== Periodic photo list refresh =====
setInterval(loadPhotos, 10000);
</script>
</body>
</html>
)====";

#endif // WEB_UI_H
