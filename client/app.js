(() => {
  const serverInput = document.querySelector('#server-url');
  const tokenInput = document.querySelector('#token');
  const message = document.querySelector('#message');

  function discoverApiUrl() {
    const match = location.hostname.match(/^(.+)-8000\.app\.github\.dev$/);
    if (match) return `https://${match[1]}-8080.app.github.dev`;
    return location.origin;
  }

  serverInput.value = localStorage.getItem('litecloud-server-url') || discoverApiUrl();
  tokenInput.value = localStorage.getItem('litecloud-token') || '';

  function getBaseUrl() {
    const url = new URL(serverInput.value.trim());
    if (url.protocol !== 'https:' || url.username || url.password || url.search || url.hash) {
      throw new Error('Use an HTTPS origin without embedded credentials, query, or fragment.');
    }
    return url.origin;
  }

  async function api(path, method = 'GET', body) {
    const base = getBaseUrl();
    const token = tokenInput.value.trim();
    if (token.length < 32) throw new Error('Enter a token with at least 32 characters.');
    const response = await fetch(`${base}${path}`, {
      method,
      headers: { Authorization: `Bearer ${token}`, ...(body ? { 'Content-Type': 'application/json' } : {}) },
      body: body ? JSON.stringify(body) : undefined,
      cache: 'no-store',
      credentials: 'omit',
      redirect: 'error'
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error || `Request failed (${response.status})`);
    return data;
  }

  window.LiteCloud = { api };

  document.querySelector('#connect').addEventListener('click', async () => {
    try {
      const base = getBaseUrl();
      localStorage.setItem('litecloud-server-url', base);
      localStorage.setItem('litecloud-token', tokenInput.value.trim());
      await api('/api/status');
      message.textContent = 'Connected to the server.';
      window.dispatchEvent(new Event('litecloud:connected'));
    } catch (error) {
      message.textContent = error.message;
      window.dispatchEvent(new Event('litecloud:connected'));
    }
  });

  if ('serviceWorker' in navigator && location.protocol === 'https:') {
    navigator.serviceWorker.register('/service-worker.js').catch(() => {});
  }
})();
