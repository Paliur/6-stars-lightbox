// Six Stars Lightbox
// Copyright 2026 Paliur (https://paliur.com)
// Licensed under the PolyForm Noncommercial License 1.0.0: https://polyformproject.org/licenses/noncommercial/1.0.0

#pragma once

// Remote control page served at http://<HOSTNAME>.local. It only talks to /api/state and /api/set.
const char WEB_PAGE[] = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="theme-color" content="#111">
<title>Six Stars Lightbox</title>
<link rel="icon" type="image/svg+xml" href="/logo.svg">
<link rel="apple-touch-icon" href="/apple-touch-icon.png">
<style>
  :root { --bg: #111; --card: #1c1c1e; --text: #f2f2f2; --dim: #8e8e93; --accent: #ffcc00; }
  * { box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
  body { margin: 0; font: 16px -apple-system, system-ui, sans-serif; background: var(--bg); color: var(--text); }
  main { max-width: 480px; margin: 0 auto; padding: 20px 16px 40px; }
  header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px; }
  h1 { font-size: 20px; margin: 0; display: flex; align-items: center; gap: 10px; }
  h1 img { width: 40px; height: 40px; background: #fff; border-radius: 10px; padding: 3px; }
  h2 { font-size: 13px; font-weight: 600; color: var(--dim); text-transform: uppercase; margin: 0 0 10px; }
  section { background: var(--card); border-radius: 14px; padding: 16px; margin-bottom: 14px; }
  button { font: inherit; color: var(--text); background: #2c2c2e; border: 0; border-radius: 10px; padding: 12px; cursor: pointer; }
  button.on { background: var(--accent); color: #000; font-weight: 600; }
  .row { display: flex; gap: 8px; }
  .row > button { flex: 1; }
  .stars { display: flex; flex-direction: row-reverse; justify-content: space-between; gap: 4px; }
  .stars button { background: none; padding: 2px; flex: 1; }
  .stars svg { width: 100%; height: auto; fill: #3a3a3c; }
  .stars svg.lit { fill: var(--lit, #fff); }
  .list button { display: block; width: 100%; text-align: left; margin-bottom: 8px; }
  input[type=range] { width: 100%; accent-color: var(--accent); }
  #power { width: 56px; height: 32px; border-radius: 16px; padding: 0; }
  .hidden { display: none; }
  #offline { color: #ff453a; font-size: 13px; text-align: center; }
  .wifi .line { display: flex; align-items: center; justify-content: space-between; gap: 12px; }
  .wifi button { padding: 8px 14px; font-size: 15px; }
  .custom-stars button { border-bottom: 3px solid transparent; border-radius: 0; padding: 2px 2px 6px; }
  .custom-stars button.selected { border-bottom-color: var(--accent); }
  .custom-stars svg { fill: var(--c); }
  .custom-stars svg.off { fill: none; stroke: #48484a; stroke-width: 1.2; }
  .blinking { animation: blink var(--d) step-end infinite; animation-delay: var(--delay); }
  .breathing { animation: breathe var(--d) ease-in-out infinite; animation-delay: var(--delay); }
  @keyframes blink { 50% { opacity: 0; } }
  @keyframes breathe { 0%, 100% { opacity: .15; } 50% { opacity: 1; } }
  .swatches { display: grid; grid-template-columns: repeat(5, 1fr); gap: 10px; }
  .swatches button, .swatches label { aspect-ratio: 1; border-radius: 50%; padding: 0; border: 2px solid #2c2c2e; }
  .swatches button.on { outline: 3px solid var(--accent); outline-offset: 2px; }
  .swatches label { position: relative; overflow: hidden; cursor: pointer;
                    background: conic-gradient(red, yellow, lime, cyan, blue, magenta, red); }
  .swatches input { position: absolute; inset: 0; opacity: 0; width: 100%; height: 100%; cursor: pointer; }
  .disabled { opacity: .35; pointer-events: none; }
  .note { color: var(--dim); font-size: 13px; margin: 10px 0 0; }
  .calibration-stars button { border-bottom: 3px solid transparent; border-radius: 0; padding: 2px 2px 6px; }
  .calibration-stars button.selected { border-bottom-color: var(--accent); }
  .calibration-stars svg { fill: #fff; }
  .slider { display: flex; align-items: center; gap: 12px; margin-top: 8px; }
  .slider span { flex: 0 0 52px; color: var(--dim); font-size: 15px; }
  .slider input { flex: 1; min-width: 0; }
  .slider output { flex: 0 0 36px; text-align: right; font-variant-numeric: tabular-nums; }
  .slider button { flex: 0 0 40px; height: 40px; padding: 0; font-size: 20px; }
</style>
</head>
<body>
<main>
  <header><h1><img src="/logo.svg" alt="">Six Stars Lightbox</h1><button id="power">Off</button></header>
  <p id="offline" class="hidden">Lamp not reachable</p>

  <section id="modes">
    <div class="row"><button id="modeGta">GTA</button><button id="modeEffect">Effects</button></div>
  </section>

  <div id="gta">
    <section>
      <h2>Stars</h2>
      <div class="stars" id="stars"></div>
      <div class="row" style="margin-top:12px"><button id="none">None</button><button id="all">All</button></div>
    </section>
    <section>
      <h2>Color</h2>
      <div class="row"><button id="white">White</button><button id="red">Red</button></div>
    </section>
    <section>
      <h2>Light</h2>
      <div class="row"><button id="steady">Steady</button><button id="blink">Blinking</button></div>
    </section>
  </div>

  <div id="effect" class="hidden">
    <section><h2>Effect</h2><div class="list" id="effects"></div></section>
    <section id="speedSection"><h2>Speed</h2><input type="range" id="speed" min="1"></section>
  </div>

  <div id="custom" class="hidden">
    <section>
      <h2>Stars</h2>
      <div class="stars custom-stars" id="customStars"></div>
      <div class="row" style="margin-top:12px"><button id="selectAll">Select all</button><button id="selectNone">Select none</button></div>
      <p class="note">Tap stars to select them, then set them below.</p>
    </section>
    <div id="customEdit">
      <section>
        <h2>Light</h2>
        <div class="row"><button id="starOn">On</button><button id="starOff">Off</button></div>
      </section>
      <section>
        <h2>Color</h2>
        <div class="swatches" id="swatches"></div>
      </section>
      <section>
        <h2>Animation</h2>
        <div class="row"><button data-anim="0">Steady</button><button data-anim="1">Blink</button><button data-anim="2">Breathe</button></div>
      </section>
    </div>
    <section>
      <h2>Rhythm</h2>
      <input type="range" id="customSpeed" min="1">
      <div class="row" style="margin-top:12px"><button id="together">Together</button><button id="wave">Wave</button></div>
    </section>
  </div>

  <div id="calibration" class="hidden">
    <section>
      <h2>White calibration</h2>
      <div class="stars calibration-stars" id="calibrationStars"></div>
      <p class="note">Tap a star to adjust it; it flashes three times. Start with the warmest white, then match the other stars to it.</p>
    </section>
    <section>
      <h2>Selected star</h2>
      <div class="slider"><span>Blue</span><button data-step="-1" data-channel="blue">−</button><input type="range" id="blue" min="0" max="255"><button data-step="1" data-channel="blue">+</button><output id="blueValue"></output></div>
      <div class="slider"><span>Green</span><button data-step="-1" data-channel="green">−</button><input type="range" id="green" min="0" max="255"><button data-step="1" data-channel="green">+</button><output id="greenValue"></output></div>
      <div class="row" style="margin-top:12px"><button id="resetStar">Reset star</button><button id="calibrationDone" class="on">Save</button></div>
    </section>
  </div>

  <section id="calibrationEntry">
    <h2>White calibration</h2>
    <div class="line" style="display:flex;justify-content:space-between;align-items:center;gap:12px">
      <span class="note" style="margin:0">Match the white of all stars.</span><button id="calibrate">Calibrate</button>
    </div>
  </section>

  <section class="wifi">
    <h2>Wi-Fi</h2>
    <div class="line"><span id="network"></span><span><button id="changeNetwork">Change</button> <button id="wifiOff">Turn off</button></span></div>
  </section>
</main>
<script>
const STAR = '<svg viewBox="0 0 24 24"><path d="M12 1.5l3.1 6.9 7.4.7-5.6 5 1.7 7.4L12 17.7l-6.6 3.8 1.7-7.4-5.6-5 7.4-.7z"/></svg>';
const $ = id => document.getElementById(id);
let state = null;
let customStars = [];
const selected = new Set();
const SWATCHES = ['white', 'ff0000', 'ff5000', 'ffb000', '00ff00', '00ffb4', '0000ff', '8000ff', 'ff00c0'];

function parseCustom(text) {
  return text.split(';').map(item => {
    const [on, color, anim] = item.split(',');
    return { on: on === '1', color, anim: +anim };
  });
}

function sendCustom() {
  send({ customStars: customStars.map(c => `${c.on ? 1 : 0},${c.color},${c.anim}`).join(';') });
}

function editSelected(change) {
  selected.forEach(i => Object.assign(customStars[i], change));
  sendCustom();
}

function renderCalibration(s) {
  const row = $('calibrationStars');
  if (row.children.length !== s.numStars) {
    row.innerHTML = '';
    for (let i = 0; i < s.numStars; i++) {
      const b = document.createElement('button');
      b.innerHTML = STAR;
      b.onclick = () => { editingUntil = 0; send({ calibrationStar: i }); };
      row.appendChild(b);
    }
  }
  [...row.children].forEach((b, i) => b.classList.toggle('selected', i === s.calibrationStar));
  ['blue', 'green'].forEach(channel => {
    const value = s[channel === 'blue' ? 'whiteBlue' : 'whiteGreen'][s.calibrationStar];
    if (Date.now() > editingUntil) $(channel).value = value;
    $(channel + 'Value').textContent = $(channel).value;
  });
}

let sending = false, waiting = null, editingUntil = 0;
function sendChannel(channel) {  // one request at a time while a slider moves; the last value is always sent
  editingUntil = Date.now() + 1500;  // the lamp's answers must not move the slider under the finger
  $(channel + 'Value').textContent = $(channel).value;
  if (sending) { waiting = channel; return; }
  sending = true;
  send({ [channel]: $(channel).value }).then(() => {
    sending = false;
    if (waiting) { const next = waiting; waiting = null; sendChannel(next); }
  });
}

function cssColor(color) { return color === 'white' ? '#ffffff' : '#' + color; }

function renderCustom(s) {
  customStars = parseCustom(s.customStars);
  const row = $('customStars');
  if (row.children.length !== customStars.length) {
    row.innerHTML = '';
    customStars.forEach((_, i) => {
      const b = document.createElement('button');
      b.innerHTML = STAR;
      b.onclick = () => { selected.has(i) ? selected.delete(i) : selected.add(i); renderCustom(state); };
      row.appendChild(b);
    });
  }
  const seconds = 2.2 - 0.2 * s.customSpeed;
  [...row.children].forEach((b, i) => {
    const c = customStars[i], svg = b.firstChild;
    b.classList.toggle('selected', selected.has(i));
    svg.style.setProperty('--c', cssColor(c.color));
    svg.classList.toggle('off', !c.on);
    svg.classList.toggle('blinking', c.on && c.anim === 1);
    svg.classList.toggle('breathing', c.on && c.anim === 2);
    svg.style.setProperty('--d', seconds + 's');
    svg.style.setProperty('--delay', s.customWave ? (-seconds * i / customStars.length) + 's' : '0s');  // same phase as the lamp
  });

  const picked = [...selected].map(i => customStars[i]);
  const same = key => picked.length && picked.every(c => c[key] === picked[0][key]) ? picked[0][key] : null;
  $('customEdit').classList.toggle('disabled', !picked.length);
  $('starOn').classList.toggle('on', same('on') === true);
  $('starOff').classList.toggle('on', same('on') === false);
  document.querySelectorAll('[data-anim]').forEach(b => b.classList.toggle('on', same('anim') === +b.dataset.anim));
  const color = same('color');
  [...$('swatches').children].forEach(el => el.classList.toggle('on', el.dataset.color === color));

  $('customSpeed').max = s.maxSpeed;
  if (document.activeElement !== $('customSpeed')) $('customSpeed').value = s.customSpeed;
  $('together').classList.toggle('on', !s.customWave);
  $('wave').classList.toggle('on', s.customWave);
}

SWATCHES.forEach(color => {
  const b = document.createElement('button');
  b.dataset.color = color;
  b.style.background = cssColor(color);
  b.onclick = () => editSelected({ color });
  $('swatches').appendChild(b);
});
const picker = document.createElement('label');
picker.innerHTML = '<input type="color" value="#ff8800">';
picker.firstChild.onchange = e => editSelected({ color: e.target.value.slice(1) });
$('swatches').appendChild(picker);

async function send(params) {
  try {
    const res = await fetch('/api/set', { method: 'POST', body: new URLSearchParams(params) });
    render(await res.json());
  } catch (e) { $('offline').classList.remove('hidden'); }
}

async function refresh() {
  try {
    const res = await fetch('/api/state');
    render(await res.json());
  } catch (e) { $('offline').classList.remove('hidden'); }
}

function render(s) {
  state = s;
  $('offline').classList.add('hidden');
  $('power').textContent = s.power ? 'On' : 'Off';
  $('power').classList.toggle('on', s.power);
  const calibrating = s.mode === 'calibration';
  $('calibration').classList.toggle('hidden', !calibrating);
  ['modes', 'calibrationEntry'].forEach(id => $(id).classList.toggle('hidden', calibrating));
  if (calibrating) renderCalibration(s);
  $('modeGta').classList.toggle('on', s.mode === 'gta');
  $('modeEffect').classList.toggle('on', s.mode === 'effect');
  const custom = s.mode === 'effect' && s.effects[s.effect] === 'Custom';
  $('gta').classList.toggle('hidden', s.mode !== 'gta');
  $('effect').classList.toggle('hidden', s.mode !== 'effect');
  $('speedSection').classList.toggle('hidden', custom);
  $('custom').classList.toggle('hidden', !custom);
  renderCustom(s);

  const stars = $('stars');
  if (stars.children.length !== s.numStars) {
    stars.innerHTML = '';
    for (let i = 1; i <= s.numStars; i++) {
      const b = document.createElement('button');
      b.innerHTML = STAR;
      b.onclick = () => send({ litStars: state.litStars === i ? i - 1 : i });
      stars.appendChild(b);
    }
  }
  stars.style.setProperty('--lit', s.color === 'red' ? '#ff3b30' : '#ffffff');
  [...stars.children].forEach((b, i) => b.firstChild.classList.toggle('lit', i < s.litStars));

  $('white').classList.toggle('on', s.color === 'white');
  $('red').classList.toggle('on', s.color === 'red');
  $('steady').classList.toggle('on', !s.blink);
  $('blink').classList.toggle('on', s.blink);

  const list = $('effects');
  if (list.children.length !== s.effects.length) {
    list.innerHTML = '';
    s.effects.forEach((name, i) => {
      const b = document.createElement('button');
      b.textContent = name;
      b.onclick = () => send({ effect: i });
      list.appendChild(b);
    });
  }
  [...list.children].forEach((b, i) => b.classList.toggle('on', i === s.effect));
  $('network').textContent = s.network;
  $('speed').max = s.maxSpeed;
  if (document.activeElement !== $('speed')) $('speed').value = s.speed;
}

$('power').onclick = () => send({ power: state.power ? 0 : 1 });
$('modeGta').onclick = () => send({ mode: 'gta' });
$('modeEffect').onclick = () => send({ mode: 'effect' });
$('selectAll').onclick = () => { customStars.forEach((_, i) => selected.add(i)); renderCustom(state); };
$('selectNone').onclick = () => { selected.clear(); renderCustom(state); };
$('starOn').onclick = () => editSelected({ on: true });
$('starOff').onclick = () => editSelected({ on: false });
document.querySelectorAll('[data-anim]').forEach(b => b.onclick = () => editSelected({ anim: +b.dataset.anim }));
$('customSpeed').onchange = e => send({ customSpeed: e.target.value });
$('together').onclick = () => send({ customWave: 0 });
$('wave').onclick = () => send({ customWave: 1 });
$('none').onclick = () => send({ litStars: 0 });
$('all').onclick = () => send({ litStars: state.numStars });
$('white').onclick = () => send({ color: 'white' });
$('red').onclick = () => send({ color: 'red' });
$('steady').onclick = () => send({ blink: 0 });
$('blink').onclick = () => send({ blink: 1 });
$('speed').onchange = e => send({ speed: e.target.value });
$('calibrate').onclick = () => send({ calibrate: 1 });
['blue', 'green'].forEach(channel => {
  $(channel).oninput = () => sendChannel(channel);
  $(channel).onchange = () => $(channel).blur();
});
document.querySelectorAll('[data-step]').forEach(b => b.onclick = () => {
  const slider = $(b.dataset.channel);
  slider.value = +slider.value + +b.dataset.step;
  sendChannel(b.dataset.channel);
});
$('resetStar').onclick = () => send({ reset: 1 });
$('calibrationDone').onclick = () => send({ done: 1 });
function leave(message) {
  document.body.innerHTML = '<main><p style="text-align:center;margin-top:40vh;padding:0 24px">' + message + '</p></main>';
}
$('changeNetwork').onclick = async () => {
  if (!confirm('The lamp will open the "SixStars-Setup" Wi-Fi network so you can choose another network.')) return;
  await fetch('/api/wifi/pair', { method: 'POST' }).catch(() => {});
  leave('Join the <b>SixStars-Setup</b> Wi-Fi network to choose a new network.');
};
$('wifiOff').onclick = async () => {
  if (!confirm('Turn Wi-Fi off? The lamp will forget this network. Hold the knob for 5 seconds to pair it again.')) return;
  await fetch('/api/wifi/off', { method: 'POST' }).catch(() => {});
  leave('Wi-Fi is off. Hold the knob for 5 seconds to pair the lamp again.');
};

refresh();
setInterval(refresh, 2000);
</script>
</body>
</html>
)rawliteral";
