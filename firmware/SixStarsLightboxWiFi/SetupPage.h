// Six Stars Lightbox
// Copyright 2026 Paliur (https://paliur.com)
// Licensed under the PolyForm Noncommercial License 1.0.0: https://polyformproject.org/licenses/noncommercial/1.0.0

#pragma once

// Wi-Fi setup page, shown on the "SixStars-Setup" network. It talks to /api/networks and /api/wifi.
const char SETUP_PAGE[] = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="theme-color" content="#111">
<title>Six Stars Lightbox setup</title>
<link rel="icon" type="image/svg+xml" href="/logo.svg">
<style>
  :root { --bg: #111; --card: #1c1c1e; --line: #2c2c2e; --text: #f2f2f2; --dim: #8e8e93; --accent: #ffcc00; }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body { margin: 0; font: 16px -apple-system, system-ui, sans-serif; background: var(--bg); color: var(--text); }
  main { max-width: 420px; margin: 0 auto; padding: 32px 16px 40px; }
  .logo { display: block; width: 88px; height: 88px; margin: 0 auto 16px; background: #fff; border-radius: 22px; padding: 8px; }
  h1 { font-size: 24px; text-align: center; margin: 0 0 6px; }
  .lead { text-align: center; color: var(--dim); margin: 0 0 24px; }
  h2 { font-size: 13px; font-weight: 600; color: var(--dim); text-transform: uppercase; margin: 0 0 8px 4px;
       display: flex; justify-content: space-between; }
  .card { background: var(--card); border-radius: 14px; overflow: hidden; margin-bottom: 14px; }
  .net { border-top: 1px solid var(--line); }
  .net:first-child { border-top: 0; }
  .row { display: flex; align-items: center; gap: 12px; width: 100%; padding: 14px 16px; background: none; border: 0;
         color: var(--text); font: inherit; text-align: left; cursor: pointer; }
  .row .name { flex: 1; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .row svg { flex: none; fill: var(--dim); }
  .form { display: none; padding: 0 16px 16px; }
  .open .form { display: block; }
  .open > .row .name { color: var(--accent); font-weight: 600; }
  input { width: 100%; font: inherit; color: var(--text); background: #2c2c2e; border: 0; border-radius: 10px;
          padding: 12px; margin-bottom: 10px; outline: none; }
  input:focus { box-shadow: 0 0 0 2px var(--accent); }
  .connect { width: 100%; font: inherit; font-weight: 600; color: #000; background: var(--accent); border: 0;
             border-radius: 10px; padding: 13px; cursor: pointer; }
  .connect:disabled { opacity: .5; }
  .hint { color: var(--dim); font-size: 14px; padding: 16px; text-align: center; }
  .spinner { width: 16px; height: 16px; border: 2px solid var(--line); border-top-color: var(--dim); border-radius: 50%;
             animation: spin 1s linear infinite; }
  @keyframes spin { to { transform: rotate(360deg); } }
  .done { text-align: center; }
  .done .card { padding: 20px 16px; text-align: left; line-height: 1.5; }
  .done ol { margin: 0; padding-left: 20px; }
  .done li { margin-bottom: 8px; }
  .done b { color: var(--accent); }
  .error { color: #ff453a; font-size: 14px; margin: 0 0 10px; }
  .off { display: block; margin: 24px auto 0; font: inherit; font-size: 15px; color: var(--dim); background: none;
         border: 0; padding: 8px; cursor: pointer; }
  .hidden { display: none; }
</style>
</head>
<body>
<main>
  <img class="logo" src="/logo.svg" alt="">

  <div id="setup">
    <h1>Connect your lamp</h1>
    <p class="lead">Choose your home Wi-Fi network.</p>
    <h2><span>Networks</span><span class="spinner" id="spinner"></span></h2>
    <div class="card" id="networks"><p class="hint">Searching for networks…</p></div>
    <div class="card"><div class="net" id="other"></div></div>
    <button class="off" id="wifiOff">Turn Wi-Fi off</button>
  </div>

  <div id="off" class="done hidden">
    <h1>Wi-Fi is off</h1>
    <p class="lead">The lamp works with its buttons only. Hold the knob for 5 seconds to pair it again.</p>
  </div>

  <div id="done" class="done hidden">
    <h1>Almost there</h1>
    <p class="lead">The lamp is connecting to <b id="doneName"></b>.</p>
    <div class="card">
      <ol>
        <li>Connect this phone back to <b id="doneName2"></b>.</li>
        <li>Open <b id="doneHost"></b> in your browser.</li>
        <li>Not reachable after a minute? The password was probably wrong: hold the lamp's knob for 5 seconds and try again.</li>
      </ol>
    </div>
  </div>
</main>
<script>
const LOCK = '<svg width="14" height="14" viewBox="0 0 24 24"><path d="M6 10V7a6 6 0 0 1 12 0v3h1a1 1 0 0 1 1 1v10a1 1 0 0 1-1 1H5a1 1 0 0 1-1-1V11a1 1 0 0 1 1-1zm2 0h8V7a4 4 0 0 0-8 0z"/></svg>';
const $ = id => document.getElementById(id);
let openItem = null;

function bars(rssi) {
  const level = rssi > -55 ? 3 : rssi > -67 ? 2 : 1;
  let svg = '<svg width="20" height="16" viewBox="0 0 20 16">';
  for (let i = 0; i < 3; i++) {
    svg += `<rect x="${i * 7}" y="${10 - i * 5}" width="5" height="${6 + i * 5}" rx="1" opacity="${i < level ? 1 : .3}"/>`;
  }
  return svg + '</svg>';
}

function item(container, ssid, secure, rssi) {
  const div = document.createElement('div');
  div.className = 'net';
  const named = ssid !== null;
  div.innerHTML = `
    <button class="row"><span class="name"></span>${secure && named ? LOCK : ''}${named ? bars(rssi) : ''}</button>
    <form class="form">
      ${named ? '' : '<input name="ssid" placeholder="Network name" autocapitalize="off" autocorrect="off" required>'}
      ${secure ? '<input name="password" type="password" placeholder="Password" autocomplete="current-password">' : ''}
      <p class="error hidden"></p>
      <button class="connect">Connect</button>
    </form>`;
  div.querySelector('.name').textContent = named ? ssid : 'Other network…';
  div.querySelector('.row').onclick = () => {
    if (openItem && openItem !== div) openItem.classList.remove('open');
    div.classList.toggle('open');
    openItem = div.classList.contains('open') ? div : null;
    const field = div.querySelector('input');
    if (openItem && field) field.focus();
  };
  div.querySelector('form').onsubmit = e => {
    e.preventDefault();
    const form = e.target;
    connect(named ? ssid : form.ssid.value.trim(), form.password ? form.password.value : '', form);
  };
  container.appendChild(div);
}

async function connect(ssid, password, form) {
  const button = form.querySelector('.connect');
  const error = form.querySelector('.error');
  button.disabled = true;
  button.textContent = 'Saving…';
  try {
    const res = await fetch('/api/wifi', { method: 'POST', body: new URLSearchParams({ ssid, password }) });
    const reply = await res.json();
    if (!reply.ok) throw new Error();
    $('doneName').textContent = $('doneName2').textContent = ssid;
    $('doneHost').textContent = reply.host;
    $('setup').classList.add('hidden');
    $('done').classList.remove('hidden');
  } catch (e) {
    error.textContent = 'Could not save this network. Check the name and try again.';
    error.classList.remove('hidden');
    button.disabled = false;
    button.textContent = 'Connect';
  }
}

async function scan() {
  if (openItem) return setTimeout(scan, 4000);  // do not rebuild the list while a password is being typed
  try {
    const res = await fetch('/api/networks');
    const data = await res.json();
    if (!data.scanning) {
      const list = $('networks');
      list.innerHTML = '';
      data.networks.sort((a, b) => b.rssi - a.rssi).forEach(n => item(list, n.ssid, n.secure, n.rssi));
      if (!data.networks.length) list.innerHTML = '<p class="hint">No network found yet.</p>';
    }
    $('spinner').classList.toggle('hidden', !data.scanning);
  } catch (e) {}
  setTimeout(scan, 4000);
}

$('wifiOff').onclick = async () => {
  await fetch('/api/wifi/off', { method: 'POST' }).catch(() => {});
  $('setup').classList.add('hidden');
  $('off').classList.remove('hidden');
};

item($('other'), null, true, 0);
scan();
</script>
</body>
</html>
)rawliteral";
