(() => {
  const message = document.querySelector('#message');
  const games = document.querySelector('#games');

  async function loadGames() {
    try {
      if (!window.LiteCloud) return;
      const data = await window.LiteCloud.api('/api/games');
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
            await window.LiteCloud.api(`/api/games/${game.id}/${game.running ? 'stop' : 'start'}`, 'POST');
            await loadGames();
          } catch (error) { message.textContent = error.message; }
        });
        row.append(title, button);
        games.append(row);
      }
      message.textContent = '';
    } catch (error) { message.textContent = error.message; }
  }

  window.addEventListener('litecloud:connected', loadGames);
  document.querySelectorAll('[data-action]').forEach((button) => {
    const action = button.dataset.action;
    const send = (pressed) => window.LiteCloud?.api('/api/input', 'POST', { action, pressed }).catch((error) => { message.textContent = error.message; });
    button.addEventListener('pointerdown', (event) => { event.preventDefault(); button.setPointerCapture(event.pointerId); send(true); });
    button.addEventListener('pointerup', (event) => { event.preventDefault(); send(false); });
    button.addEventListener('pointercancel', () => send(false));
    button.addEventListener('lostpointercapture', () => send(false));
  });
  window.addEventListener('blur', () => window.LiteCloud?.api('/api/input', 'POST', { action: 'release_all' }).catch(() => {}));
})();
