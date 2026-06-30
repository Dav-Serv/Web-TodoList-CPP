/**
 * Todo List App — Frontend JavaScript
 * Semua operasi data dikirim ke C++ server via REST API (fetch)
 *
 * API Base: http://localhost:8080
 * Endpoints (semua dihandle Tasks.cpp di backend C++):
 *   GET    /api/tasks
 *   POST   /api/tasks              { title, category }
 *   PUT    /api/tasks/:id/complete { isCompleted }
 *   DELETE /api/tasks/:id
 *   POST   /api/tasks/undo
 *   GET    /api/tasks/sort
 *   GET    /api/tasks/search?q=
 *   GET    /api/tasks/recommend
 *   GET    /api/favorites
 *   POST   /api/favorites          { category }
 */

'use strict';

const API = 'http://localhost:8080';

// Filter kategori aktif (null = tampilkan semua)
let activeFilter = null;

// Cache lokal hasil fetch terakhir (untuk filter client-side)
let taskCache = [];
let favCache  = [];

// Pending delete untuk modal konfirmasi
let pendingDeleteId = null;

/* ============================================================
   INISIALISASI
   ============================================================ */
(async function init() {
  await loadTasks();
  await loadFavorites();
})();

/* ============================================================
   HELPER — fetch wrapper
   ============================================================ */
async function apiFetch(path, options = {}) {
  const res = await fetch(API + path, {
    headers: { 'Content-Type': 'application/json' },
    ...options
  });
  if (!res.ok) {
    const err = await res.json().catch(() => ({ error: res.statusText }));
    throw new Error(err.error || res.statusText);
  }
  return res.json();
}

/* ============================================================
   LOAD & RENDER TASKS
   ============================================================ */
async function loadTasks() {
  try {
    taskCache = await apiFetch('/api/tasks');
    renderTaskList();
  } catch (e) {
    showServerError(e);
  }
}

function renderTaskList() {
  const container = document.getElementById('task-list');
  const countEl   = document.getElementById('task-count');

  const displayed = activeFilter
    ? taskCache.filter(t => t.category.toLowerCase() === activeFilter.toLowerCase())
    : taskCache;

  if (taskCache.length === 0) {
    container.innerHTML = '<p class="empty-state">Belum ada tugas. Tambah tugas baru di sebelah kiri.</p>';
    countEl.textContent = '';
    return;
  }

  if (displayed.length === 0) {
    container.innerHTML = `<p class="empty-state">Tidak ada tugas dengan kategori "<strong>${escapeHtml(activeFilter)}</strong>".</p>`;
    countEl.textContent = '';
    return;
  }

  const pending   = taskCache.filter(t => !t.isCompleted).length;
  const completed = taskCache.length - pending;
  countEl.textContent = activeFilter
    ? `${displayed.length} ditampilkan (filter: ${escapeHtml(activeFilter)}) · total ${taskCache.length}`
    : `${taskCache.length} tugas · ${pending} aktif · ${completed} selesai`;

  container.innerHTML = displayed.map(task => `
    <div class="task-item ${task.isCompleted ? 'done' : ''}" id="task-${task.id}">
      <input
        type="checkbox"
        class="task-check"
        ${task.isCompleted ? 'checked' : ''}
        title="${task.isCompleted ? 'Tandai belum selesai' : 'Tandai selesai'}"
        onchange="handleToggleComplete(${task.id}, this.checked)"
      />
      <div class="task-body">
        <div class="task-title">${escapeHtml(task.title)}</div>
        <div class="task-meta">
          <span class="task-id">#${task.id}</span>
          <span class="task-category ${isFavoriteCategory(task.category) ? 'task-category--fav' : ''}"
                onclick="filterByCategory('${escapeAttr(task.category)}')"
                title="Filter tugas kategori ini">
            ${isFavoriteCategory(task.category) ? '⭐ ' : ''}${escapeHtml(task.category)}
          </span>
          <span class="task-status-badge ${task.isCompleted ? 'badge-done' : 'badge-pending'}">
            ${task.isCompleted ? '✔ Selesai' : '⏳ Aktif'}
          </span>
        </div>
      </div>
      <div class="task-actions">
        <button class="btn-icon" title="Hapus tugas"
          onclick="openDeleteModal(${task.id}, '${escapeAttr(task.title)}')">🗑️</button>
      </div>
    </div>
  `).join('');
}

/* ============================================================
   1. TAMBAH TUGAS  →  POST /api/tasks  (C++: addTask)
   ============================================================ */
async function handleAddTask() {
  const titleEl    = document.getElementById('input-title');
  const categoryEl = document.getElementById('input-category');
  const msgEl      = document.getElementById('msg-add');

  const title    = titleEl.value.trim();
  const category = categoryEl.value.trim();

  if (!title) {
    showFeedback(msgEl, 'Judul tugas tidak boleh kosong.', 'error');
    titleEl.focus();
    return;
  }

  try {
    await apiFetch('/api/tasks', {
      method: 'POST',
      body: JSON.stringify({ title, category })
    });
    await loadTasks();
    showFeedback(msgEl, `Tugas "${title}" berhasil ditambahkan!`, 'success');
    titleEl.value    = '';
    categoryEl.value = '';
    titleEl.focus();
  } catch (e) {
    showFeedback(msgEl, e.message, 'error');
  }
}

/* ============================================================
   2. TANDAI SELESAI  →  PUT /api/tasks/:id/complete  (C++: markTaskCompleted)
   ============================================================ */
async function handleToggleComplete(id, checked) {
  const msgEl = document.getElementById('msg-toolbar');
  try {
    await apiFetch(`/api/tasks/${id}/complete`, {
      method: 'PUT',
      body: JSON.stringify({ isCompleted: checked })
    });
    await loadTasks();
    showFeedback(
      msgEl,
      checked ? `✔ Tugas #${id} ditandai selesai.` : `↩ Tugas #${id} ditandai aktif kembali.`,
      'info'
    );
  } catch (e) {
    showFeedback(msgEl, e.message, 'error');
  }
}

/* ============================================================
   3. HAPUS TUGAS  →  DELETE /api/tasks/:id  (C++: deleteTask + saveToUndoHistory)
   ============================================================ */
function openDeleteModal(id, title) {
  pendingDeleteId = id;
  document.getElementById('modal-msg').textContent = `Yakin ingin menghapus tugas: "${title}"?`;
  document.getElementById('modal-overlay').classList.remove('hidden');
}

function closeModal() {
  pendingDeleteId = null;
  document.getElementById('modal-overlay').classList.add('hidden');
}

async function confirmDelete() {
  if (pendingDeleteId === null) return;
  const id = pendingDeleteId;
  closeModal();

  const msgEl = document.getElementById('msg-toolbar');
  try {
    await apiFetch(`/api/tasks/${id}`, { method: 'DELETE' });
    await loadTasks();
    showFeedback(msgEl, `🗑️ Tugas dihapus. Tekan ↩️ Undo untuk membatalkan.`, 'info');
  } catch (e) {
    showFeedback(msgEl, e.message, 'error');
  }
}

/* ============================================================
   4. CARI TUGAS  →  GET /api/tasks/search?q=  (C++: searchTask linear search)
   ============================================================ */
async function handleSearch() {
  const keyword  = document.getElementById('input-search').value.trim();
  const resultEl = document.getElementById('search-result');

  if (!keyword) {
    resultEl.innerHTML = '';
    return;
  }

  try {
    const results = await apiFetch(`/api/tasks/search?q=${encodeURIComponent(keyword)}`);
    if (results.length === 0) {
      resultEl.innerHTML = `<p class="search-no-result">Tidak ditemukan tugas dengan kata kunci "<strong>${escapeHtml(keyword)}</strong>".</p>`;
    } else {
      resultEl.innerHTML = results.map(t => `
        <div class="search-hit">
          <strong>${escapeHtml(t.title)}</strong>
          <span>#${t.id} · ${escapeHtml(t.category)} · ${t.isCompleted ? '✔ Selesai' : '⏳ Aktif'}</span>
        </div>
      `).join('');
    }
  } catch (e) {
    resultEl.innerHTML = `<p class="search-no-result">${e.message}</p>`;
  }
}

/* ============================================================
   5. SORT  →  GET /api/tasks/sort  (C++: sortTasks bubble sort)
   ============================================================ */
async function handleSort() {
  const msgEl = document.getElementById('msg-toolbar');
  try {
    taskCache = await apiFetch('/api/tasks/sort');
    renderTaskList();
    showFeedback(msgEl, '🔃 Tugas diurutkan: belum selesai di atas.', 'success');
  } catch (e) {
    showFeedback(msgEl, e.message, 'error');
  }
}

/* ============================================================
   6. UNDO  →  POST /api/tasks/undo  (C++: restoreDeletedTask stack pop)
   ============================================================ */
async function handleUndo() {
  const msgEl = document.getElementById('msg-toolbar');
  try {
    taskCache = await apiFetch('/api/tasks/undo', { method: 'POST' });
    renderTaskList();
    showFeedback(msgEl, '↩️ Tugas terakhir yang dihapus berhasil dikembalikan.', 'success');
  } catch (e) {
    showFeedback(msgEl, e.message, 'error');
  }
}

/* ============================================================
   7. REKOMENDASI  →  GET /api/tasks/recommend  (C++: showWorkRecomendation queue)
   ============================================================ */
async function showQueue() {
  const section = document.getElementById('section-queue');
  const listEl  = document.getElementById('queue-list');

  try {
    const queue = await apiFetch('/api/tasks/recommend');
    if (queue.length === 0) {
      listEl.innerHTML = '<li style="color:var(--text-muted)">Semua tugas sudah selesai! 🎉</li>';
    } else {
      listEl.innerHTML = queue.map(t => `
        <li>
          <strong>${escapeHtml(t.title)}</strong>
        </li>
      `).join('');
    }
    section.classList.remove('hidden');
    section.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
  } catch (e) {
    showServerError(e);
  }
}

function hideQueue() {
  document.getElementById('section-queue').classList.add('hidden');
}

/* ============================================================
   8 & 9. KATEGORI FAVORIT  (C++: addFavoriteCategory — array statis)
   ============================================================ */
async function loadFavorites() {
  try {
    favCache = await apiFetch('/api/favorites');
    renderFavList();
  } catch (e) {
    showServerError(e);
  }
}

async function handleAddFavorite() {
  const inputEl = document.getElementById('input-fav');
  const msgEl   = document.getElementById('msg-fav');
  const name    = inputEl.value.trim();

  if (!name) {
    showFeedback(msgEl, 'Nama kategori tidak boleh kosong.', 'error');
    return;
  }

  try {
    await apiFetch('/api/favorites', {
      method: 'POST',
      body: JSON.stringify({ category: name })
    });
    await loadFavorites();
    showFeedback(msgEl, `⭐ Kategori "${name}" ditambahkan ke favorit!`, 'success');
    inputEl.value = '';
  } catch (e) {
    showFeedback(msgEl, e.message, 'error');
  }
}

function renderFavList() {
  const container = document.getElementById('fav-list');

  // Sync datalist pada form tambah tugas
  const datalist = document.getElementById('fav-datalist');
  if (datalist) {
    datalist.innerHTML = favCache
      .map(f => `<option value="${escapeHtml(f.taskCategory)}">`)
      .join('');
  }

  if (favCache.length === 0) {
    container.innerHTML = '<span class="fav-empty">Belum ada kategori favorit.</span>';
    return;
  }

  container.innerHTML = favCache.map(f => {
    const isActive = activeFilter && activeFilter.toLowerCase() === f.taskCategory.toLowerCase();
    const count = taskCache.filter(t => t.category.toLowerCase() === f.taskCategory.toLowerCase()).length;
    return `<span
      class="fav-badge ${isActive ? 'fav-badge--active' : ''}"
      title="${isActive ? 'Klik untuk hapus filter' : `Filter tugas: ${f.taskCategory}`}"
      onclick="filterByCategory('${escapeAttr(f.taskCategory)}')"
    >⭐ ${escapeHtml(f.taskCategory)} <em>(${count})</em></span>`;
  }).join('');
}

/* ============================================================
   FILTER KATEGORI FAVORIT
   ============================================================ */
function filterByCategory(category) {
  if (activeFilter && activeFilter.toLowerCase() === category.toLowerCase()) {
    clearFilter();
    return;
  }
  activeFilter = category;
  const bar = document.getElementById('filter-bar');
  const nameBadge = document.getElementById('filter-active-name');
  bar.classList.remove('hidden');
  nameBadge.textContent = `⭐ ${category}`;
  renderTaskList();
  renderFavList();
}

function clearFilter() {
  activeFilter = null;
  document.getElementById('filter-bar').classList.add('hidden');
  renderTaskList();
  renderFavList();
}

/* ============================================================
   HELPER — cek apakah kategori masuk daftar favorit
   ============================================================ */
function isFavoriteCategory(category) {
  return favCache.some(f => f.taskCategory.toLowerCase() === category.toLowerCase());
}

/* ============================================================
   HELPER — tampilkan error server di area toolbar
   ============================================================ */
function showServerError(e) {
  const msgEl = document.getElementById('msg-toolbar');
  const isConn = e.message.includes('fetch') || e.message.includes('Failed');
  showFeedback(
    msgEl,
    isConn
      ? '⚠️ Tidak bisa terhubung ke server C++. Pastikan server sudah dijalankan.'
      : `⚠️ Error: ${e.message}`,
    'error'
  );
}

/* ============================================================
   HELPER — XSS protection
   ============================================================ */
function escapeHtml(str) {
  return String(str)
    .replace(/&/g, '&amp;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
    .replace(/"/g, '&quot;')
    .replace(/'/g, '&#39;');
}

function escapeAttr(str) {
  return String(str).replace(/'/g, "\\'").replace(/"/g, '&quot;');
}

/* ============================================================
   HELPER — feedback messages (auto-clear 3.5 detik)
   ============================================================ */
function showFeedback(el, message, type = 'info') {
  if (!el) return;
  el.textContent = message;
  el.className   = `feedback ${type}`;
  clearTimeout(el._timer);
  el._timer = setTimeout(() => {
    el.textContent = '';
    el.className   = 'feedback';
  }, 3500);
}

/* ============================================================
   EVENT LISTENERS
   ============================================================ */
document.getElementById('input-title').addEventListener('keydown', e => {
  if (e.key === 'Enter') document.getElementById('input-category').focus();
});

document.getElementById('input-category').addEventListener('keydown', e => {
  if (e.key === 'Enter') handleAddTask();
});

document.getElementById('input-fav').addEventListener('keydown', e => {
  if (e.key === 'Enter') handleAddFavorite();
});

document.getElementById('modal-overlay').addEventListener('click', function(e) {
  if (e.target === this) closeModal();
});
