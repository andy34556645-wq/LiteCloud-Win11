(() => {
  const tokenInput = document.querySelector('#token');
  const message = document.querySelector('#message');
  const games = document.querySelector('#games');
  tokenInput.value = localStorage.getItem('litecloud-token') || '';

  async function api(path, method = 'GET', body) {
    const token = tokenInput.value.trim();
    if (token.length < 32) throw new Error('Enter a token with at least 32 characters.');
    const response = await fetch(path, {
      method,
      headers: { Authorization: `Bearer ${token}`, ...(body ? { 'Content-Type': 'application/json' } : {}) },
      body: body ? JSON.stringify(body) : undefined,
      cache: 'no-store'
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || `Request failed (${response.status})`);
    return data;
  }

  async function loadGames() {
    try {
      const data = await api('/api/games');
      games.replaceChildren();
      if (!data.games.length) games.textContent = 'No .exe games found under the configured games folder.';
      for (const game of data.games) {
        const row = document.createElement('article');
        row.className = 'game';
        const title = document.createElement('span');
        title.textContent = `${game.name}${game.running ? ' (running)' : ''}`;
        const button = document.createElement('button');
        button.textContent = game.running ? 'Stop' : 'Start';
        button.addEventListener('click', async () => {
          try {
            await api(`/api/games/${game.id}/${game.running ? 'stop' : 'start'}`, 'POST');
            await loadGames();
          } catch (error) { message.textContent = error.message; }
        });
        row.append(title, button);
        games.append(row);
      }
      message.textContent = '';
    } catch (error) { message.textContent = error.message; }
  }

  document.querySelector('#save').addEventListener('click', () => {
    localStorage.setItem('litecloud-token', tokenInput.value.trim());
    loadGames();
  });
  document.querySelectorAll('[data-action]').forEach((button) => {
    const action = button.dataset.action;
    const send = (pressed) => api('/api/input', 'POST', { action, pressed }).catch((error) => { message.textContent = error.message; });
    button.addEventListener('pointerdown', (event) => { event.preventDefault(); button.setPointerCapture(event.pointerId); send(true); });
    button.addEventListener('pointerup', (event) => { event.preventDefault(); send(false); });
    button.addEventListener('pointercancel', () => send(false));
    button.addEventListener('lostpointercapture', () => send(false));
  });
  window.addEventListener('blur', () => api('/api/input', 'POST', { action: 'release_all' }).catch(() => {}));
  if ('serviceWorker' in navigator && location.protocol === 'https:') navigator.serviceWorker.register('/service-worker.js').catch(() => {});
})();
