// Nova browser client: the stream page's interface, on top of moonlight-web-stream's stream.js.
//
// Upstream builds the stream (video, audio, input) and exposes its ViewerApp as window.app. This
// module adds Nova's loading, reconnect and error screen, a small control dock at the top centre,
// a side menu (fullscreen, mouse, stats, quality, disconnect or quit), a stats overlay and
// shortcuts. It only calls ViewerApp's public methods and hides upstream's own sidebar and
// connection dialog with CSS; upstream's TypeScript changes only through ../patches.
import {
  DISPLAY_LABEL, aboutDialog, creditLine, el, formatMbps, getJson, icon, logo, overlay, postJson, qualityFields,
  qualitySummary, readSettings, segmented, toast,
} from './common.js'

const query = new URLSearchParams(location.search)
const hostId = Number(query.get('hostId'))
const appId = Number(query.get('appId'))
const display = query.get('novaDisplay')
const isTouch = matchMedia('(pointer: coarse)').matches || navigator.maxTouchPoints > 0
const mac = /Mac|iPhone|iPad/.test(navigator.platform || navigator.userAgent)
const CHORD = mac ? ['Ctrl', '⌥', '⇧'] : ['Ctrl', 'Alt', 'Shift']
// Chrome and Edge lock the keyboard in full screen, so Esc goes to the game and has to be held to leave.
const keyboardLock = !!navigator.keyboard?.lock
document.documentElement.classList.toggle('is-touch', isTouch)

const S = {
  app: null, title: '', phase: 'connecting', error: null, log: [], capabilities: null, status: 'Ok',
  hud: false, menuOpen: false, played: false, session: null, held: 0, net: 'new',
}

// Reconnects after a lost connection, kept across the reload that does them.
const RECONNECT_KEY = 'nvReconnect'
const MAX_RECONNECTS = 3
function reconnectState() {
  try {
    const r = JSON.parse(sessionStorage.getItem(RECONNECT_KEY) || 'null')
    // Attempts older than two minutes don't count: that was an earlier, separate drop.
    return r && r.url === location.href && Date.now() - r.at < 120000 ? r : { n: 0 }
  } catch { return { n: 0 } }
}
function saveReconnect(n) { try { sessionStorage.setItem(RECONNECT_KEY, JSON.stringify({ n, at: Date.now(), url: location.href })) } catch { /* private mode */ } }
function clearReconnect() { try { sessionStorage.removeItem(RECONNECT_KEY) } catch { /* private mode */ } }

// ------------------------------------------------------------------------------ root
// Everything Nova draws lives in one root that swallows input events, so clicks and keys in the
// menu never reach the stream (upstream listens on document).
const root = el('div', { class: 'nv-stream-ui', id: 'nv-stream-ui' })
for (const type of ['keydown', 'keyup', 'paste', 'mousedown', 'mouseup', 'mousemove', 'wheel', 'contextmenu', 'touchstart', 'touchend', 'touchcancel', 'touchmove']) {
  root.addEventListener(type, (e) => e.stopPropagation())
}

const streamInput = () => S.app?.getStream?.()?.getInput?.()
const refocusStream = () => { document.getElementById('input')?.focus({ preventScroll: true }) }

// Mouse buttons pressed on the game. A button released over Nova's controls, or while the window
// lost focus, never reaches upstream, so it would stay held on the PC: release it here.
// Upstream's buttons are the DOM button + 1 (left 1, middle 2, right 3, back 4, forward 5).
function releaseButtons(mask = S.held) {
  for (let b = 0; b < 5; b++) if (mask & (1 << b)) streamInput()?.sendMouseButton?.(false, b + 1)
  S.held &= ~mask
}
document.addEventListener('mousedown', (e) => { if (e.button < 5 && !root.contains(e.target)) S.held |= 1 << e.button }, true)
addEventListener('mouseup', (e) => {
  const bit = 1 << e.button
  if (!(S.held & bit)) return
  if (root.contains(e.target)) releaseButtons(bit)
  else S.held &= ~bit
}, true)
addEventListener('blur', () => releaseButtons())

// ------------------------------------------------------------------------------ loading / error veil

const veil = (() => {
  const bg = el('div', { class: 'nv-veil__bg', 'aria-hidden': 'true' })
  const artBox = el('div', { class: 'nv-veil__art' }, el('span', { class: 'nv-veil__ring', 'aria-hidden': 'true' }), el('span', { class: 'nv-art' }))
  const badge = el('div', { class: 'nv-veil__badge', 'aria-hidden': 'true' }, icon('alert', 'nv-icon--lg'))
  const title = el('h1', { class: 'nv-veil__title' }, 'Starting your game')
  const status = el('p', { class: 'nv-veil__status', role: 'status', 'aria-live': 'polite' }, 'Connecting to your PC…')
  const steps = el('ol', { class: 'nv-veil__steps', 'aria-hidden': 'true' }, el('li'), el('li'), el('li'))
  const slow = el('p', { class: 'nv-veil__slow', hidden: true })
  const log = el('pre', { class: 'nv-veil__log', 'aria-label': 'Connection log' })
  const logBtn = el('button', { type: 'button', class: 'nv-btn nv-btn--ghost', 'aria-expanded': 'false', onclick: () => toggleLog() }, 'Show details')
  const actions = el('div', { class: 'nv-veil__actions' })
  const node = el('div', { class: 'nv-veil', role: 'dialog', 'aria-modal': 'true', 'aria-labelledby': 'nv-veil-title' },
    bg, el('div', { class: 'nv-veil__card' }, artBox, badge, title, status, steps, slow, actions, log),
    el('div', { class: 'nv-veil__credit' }, creditLine(() => about?.open())))
  title.id = 'nv-veil-title'

  function toggleLog(force) {
    const shown = force ?? !log.classList.contains('is-shown')
    log.classList.toggle('is-shown', shown)
    logBtn.textContent = shown ? 'Hide details' : 'Show details'
    logBtn.setAttribute('aria-expanded', String(shown))
    if (shown) { log.textContent = S.log.join('\n'); log.scrollTop = log.scrollHeight }
  }
  function setStep(n) {
    [...steps.children].forEach((li, i) => { li.className = i < n ? 'is-done' : i === n ? 'is-now' : '' })
  }
  const back = () => el('a', { class: 'nv-btn nv-btn--secondary', href: '/' }, icon('back', 'nv-icon--sm'), 'Back to games')
  function show(mode) {
    node.classList.remove('is-gone', 'is-error', 'is-reconnect')
    if (mode) node.classList.add(mode)
    node.removeAttribute('aria-hidden'); node.removeAttribute('inert')
  }
  actions.replaceChildren(back(), logBtn)
  setStep(0)
  return {
    node,
    setArt(src, name) {
      const box = artBox.querySelector('.nv-art')
      box.replaceChildren()
      if (src) {
        const img = el('img', { src, alt: '' })
        img.addEventListener('error', () => box.replaceChildren(el('span', { class: 'nv-art__placeholder' }, el('span', {}, name || ''))), { once: true })
        box.append(img)
        bg.style.backgroundImage = `url("${src}")`
      } else {
        box.append(el('span', { class: 'nv-art__placeholder' }, el('span', {}, name || '')))
      }
    },
    setTitle(t) { if (S.phase === 'connecting') title.textContent = t },
    status(text, step) { if (S.phase !== 'connecting') return; status.textContent = text; if (step != null) setStep(step) },
    slow(text) { slow.hidden = !text; slow.textContent = text || '' },
    log() { if (log.classList.contains('is-shown')) { log.textContent = S.log.join('\n'); log.scrollTop = log.scrollHeight } },
    hide() { node.classList.add('is-gone'); node.setAttribute('aria-hidden', 'true'); node.setAttribute('inert', '') },
    reconnecting(n, onCancel) {
      show('is-reconnect')
      title.textContent = 'Connection lost'
      status.textContent = `Reconnecting to your PC… (try ${n} of ${MAX_RECONNECTS}). The game keeps running.`
      slow.hidden = true
      setStep(1)
      actions.replaceChildren(
        el('button', { type: 'button', class: 'nv-btn nv-btn--secondary', 'data-autofocus': true, onclick: onCancel }, icon('close', 'nv-icon--sm'), 'Stop'),
        back(), logBtn)
      actions.firstChild.focus()
    },
    error(heading, text) {
      show('is-error')
      title.textContent = heading
      status.textContent = text
      slow.hidden = true
      actions.replaceChildren(
        el('button', { type: 'button', class: 'nv-btn nv-btn--primary', 'data-autofocus': true, onclick: () => location.reload() }, icon('refresh', 'nv-icon--sm'), 'Try again'),
        back(), logBtn)
      actions.firstChild.focus()
    },
  }
})()
root.append(veil.node)

// ------------------------------------------------------------------------------ hint + net pill

const hint = el('div', { class: 'nv-hint', role: 'status', 'aria-live': 'polite' })
let hintTimer = 0
function showHint(content, ms = 3500) {
  hint.replaceChildren(...(Array.isArray(content) ? content : [content]))
  hint.classList.add('is-shown')
  clearTimeout(hintTimer)
  hintTimer = setTimeout(() => hint.classList.remove('is-shown'), ms)
}
const kbd = (k) => el('kbd', { class: 'nv-kbd' }, k)
const chord = (key) => [...CHORD, key].map(kbd)

// Shown over the game while the connection is interrupted (WebRTC is trying to recover by itself).
const netPill = el('div', { class: 'nv-net', role: 'status', 'aria-live': 'polite' }, el('span', { class: 'nv-spinner', 'aria-hidden': 'true' }), 'Connection interrupted · reconnecting…')

// ------------------------------------------------------------------------------ dock
// A small toolbar at the top centre. It shows for a moment when the game starts, then only when
// the pointer rests on the top edge, the shortcut asks for it, or (touch) the handle is tapped.
// Everything outside the dock's own buttons stays the game's.

const dock = (() => {
  const name = el('span', { class: 'nv-dock__name' }, 'Nova')
  const dot = el('span', { class: 'nv-dock__dot', 'aria-hidden': 'true' })
  const state = el('span', { class: 'nv-sr' }, 'Live')
  const btn = (label, iconName, onclick, attrs = {}) => el('button', { type: 'button', class: 'nv-dock__btn', 'aria-label': label, title: label, onclick, ...attrs }, icon(iconName))
  const statsBtn = btn('Stats overlay', 'stats', () => toggleHud(), { 'aria-pressed': 'false' })
  const kbdBtn = isTouch ? btn('Keyboard', 'keyboard', () => showKeyboard()) : null
  const fsBtn = btn('Full screen', 'fullscreen', () => toggleFullscreen())
  const menuBtn = btn(`Menu (${CHORD.join('+')}+M)`, 'menu', () => menu.open(), { 'data-nv-menu-button': true, 'aria-haspopup': 'dialog' })
  const back = el('a', { class: 'nv-dock__btn', href: '/', 'aria-label': 'Back to games (the game keeps running)', title: 'Back to games', onclick: (e) => { e.preventDefault(); disconnect() } }, icon('back'))
  const node = el('div', { class: 'nv-dock', role: 'toolbar', 'aria-label': 'Stream controls' },
    back, el('div', { class: 'nv-dock__title' }, dot, name, state), el('span', { class: 'nv-dock__sep', 'aria-hidden': 'true' }),
    statsBtn, kbdBtn, fsBtn, menuBtn)
  const handle = el('button', { type: 'button', class: 'nv-handle', 'aria-label': 'Show stream controls', onclick: () => reveal(4000) })

  let hideTimer = 0
  let shown = false
  let hovering = false
  node.addEventListener('mouseenter', () => { hovering = true; clearTimeout(hideTimer) })
  node.addEventListener('mouseleave', () => { hovering = false; schedule(900) })
  node.addEventListener('focusin', () => { clearTimeout(hideTimer); show() })
  node.addEventListener('focusout', () => schedule(1500))
  function show() {
    if (S.phase !== 'playing' || document.pointerLockElement) return
    shown = true
    node.classList.add('is-shown')
    handle.classList.remove('is-dim')
  }
  function hide() {
    if (hovering || S.menuOpen || node.contains(document.activeElement)) return
    shown = false
    node.classList.remove('is-shown')
    setTimeout(() => { if (!shown) handle.classList.add('is-dim') }, 2500)
  }
  function schedule(ms) { clearTimeout(hideTimer); hideTimer = setTimeout(hide, ms) }
  function reveal(ms = 2500) { show(); schedule(ms) }
  return {
    node, handle, reveal, show, hide: () => { hovering = false; hide() }, isShown: () => shown,
    setTitle(t) { name.textContent = t },
    setStatus(kind) {
      node.dataset.net = kind
      state.textContent = { ok: 'Live', poor: 'Poor connection', lost: 'Reconnecting' }[kind]
      dot.title = state.textContent
    },
    sync() {
      const fs = !!document.fullscreenElement
      fsBtn.replaceChildren(icon(fs ? 'exitFullscreen' : 'fullscreen'))
      fsBtn.setAttribute('aria-label', fs ? 'Exit full screen' : 'Full screen')
      fsBtn.title = fsBtn.getAttribute('aria-label')
      statsBtn.setAttribute('aria-pressed', String(S.hud))
    },
  }
})()
dock.setStatus('ok')
root.append(dock.node, dock.handle, hint, netPill)

// The dock opens when the pointer rests on the top edge for a moment: passing through on the way
// to the browser's tabs, or a game's own top-edge UI, doesn't pop it up.
let edgeTimer = 0
addEventListener('mousemove', (e) => {
  if (document.pointerLockElement || e.sourceCapabilities?.firesTouchEvents) return
  if (e.clientY <= 3) { if (!edgeTimer && !dock.isShown()) edgeTimer = setTimeout(() => { edgeTimer = 0; dock.reveal(2200) }, 220) }
  else if (edgeTimer) { clearTimeout(edgeTimer); edgeTimer = 0 }
}, { capture: true, passive: true })

// ------------------------------------------------------------------------------ stats

const hud = (() => {
  const items = {}
  const node = el('div', { class: 'nv-hud', 'aria-label': 'Stream stats' })
  for (const [k, label] of [['fps', 'FPS'], ['mbps', 'Mbps'], ['rtt', 'Network ms'], ['decode', 'Decode ms'], ['host', 'Host ms'], ['loss', 'Loss'], ['res', 'Video']]) {
    const v = el('span', { class: 'nv-hud__value' }, '–')
    const item = el('span', { class: 'nv-hud__item' }, v, el('span', { class: 'nv-hud__label' }, label))
    items[k] = { v, item }
    node.append(item)
  }
  node.append(el('button', { type: 'button', class: 'nv-hud__close', 'aria-label': 'Hide stats', title: `Hide stats (${CHORD.join('+')}+S)`, onclick: () => { toggleHud(false); refocusStream() } }, icon('close', 'nv-icon--sm')))
  return { node, items }
})()
root.append(hud.node)

const n1 = (v) => (v == null || Number.isNaN(v) ? '–' : v < 10 ? v.toFixed(1) : String(Math.round(v)))
const CODEC = { H264: 'H.264', H265: 'HEVC', AV1: 'AV1', VP8: 'VP8', VP9: 'VP9' }

// Video stats straight from the browser's WebRTC connection (what this device actually receives),
// plus the PC's encode latency from upstream's own stats.
let last = null
async function readStats() {
  const pc = (window.__novaStreamInfo?.peers || []).filter((p) => p.connectionState !== 'closed').pop()
  const out = {}
  if (pc) {
    let video = null
    let pair = null
    const codecs = {}
    ;(await pc.getStats()).forEach((r) => {
      if (r.type === 'inbound-rtp' && r.kind === 'video') video = r
      else if (r.type === 'candidate-pair' && r.nominated && r.state === 'succeeded') pair = r
      else if (r.type === 'codec') codecs[r.id] = r
    })
    if (video) {
      const now = { t: video.timestamp, bytes: video.bytesReceived, frames: video.framesDecoded, decode: video.totalDecodeTime, recv: video.packetsReceived, lost: video.packetsLost }
      if (last && now.t > last.t) {
        const dt = (now.t - last.t) / 1000
        out.mbps = (8 * (now.bytes - last.bytes)) / dt / 1e6
        const df = now.frames - last.frames
        if (df > 0) out.decode = (1000 * (now.decode - last.decode)) / df
        const got = now.recv - last.recv
        const lost = Math.max(0, now.lost - last.lost)
        if (got + lost > 0) out.loss = (100 * lost) / (got + lost)
      }
      last = now
      out.fps = video.framesPerSecond
      if (video.frameWidth) out.size = `${video.frameWidth}×${video.frameHeight}`
      const mime = codecs[video.codecId]?.mimeType?.split('/')[1]?.toUpperCase()
      out.codec = CODEC[mime] || mime
      out.decoder = video.decoderImplementation
      out.dropped = video.framesDropped
    }
    if (pair?.currentRoundTripTime != null) out.rtt = pair.currentRoundTripTime * 1000
  }
  const d = S.app?.getStream?.()?.getStats?.()?.getCurrentStats?.()
  if (d) {
    out.host = d.avgHostProcessingLatencyMs
    out.rtt ??= d.streamerRttMs ?? d.browserRtt
    out.fps ??= d.videoFps
    if (!out.size && d.videoWidth) out.size = `${d.videoWidth}×${d.videoHeight}`
    out.codec ??= d.videoCodec
  }
  return out
}

function setStatsEnabled(on) {
  const stats = S.app?.getStream?.()?.getStats?.()
  if (stats && stats.isEnabled() !== on) stats.setEnabled(on)
}
function toggleHud(force) {
  S.hud = force ?? !S.hud
  hud.node.classList.toggle('is-shown', S.hud)
  dock.sync()
  menu.sync()
  try { localStorage.setItem('nvStatsHud', S.hud ? '1' : '0') } catch { /* ignore */ }
}

setInterval(async () => {
  // Collected only while the overlay or the menu shows them.
  const want = S.phase === 'playing' && (S.hud || S.menuOpen)
  setStatsEnabled(want)
  if (!want) { last = null; return }
  const s = await readStats().catch(() => null)
  if (!s) return
  const h = hud.items
  h.fps.v.textContent = s.fps != null ? Math.round(s.fps) : '–'
  h.mbps.v.textContent = n1(s.mbps)
  h.rtt.v.textContent = n1(s.rtt)
  h.decode.v.textContent = n1(s.decode)
  h.host.v.textContent = n1(s.host)
  h.host.item.hidden = s.host == null
  h.loss.v.textContent = s.loss == null ? '–' : `${s.loss.toFixed(1)}%`
  h.loss.item.classList.toggle('is-warn', (s.loss || 0) >= 2)
  h.res.v.textContent = [s.size, s.codec].filter(Boolean).join(' ') || '–'
  menu.stats(s)
}, 1000)

// ------------------------------------------------------------------------------ actions

async function toggleFullscreen() {
  if (!S.app) return
  if (S.app.isFullscreen()) {
    S.app.markManualFullscreenExitRequested?.()
    await S.app.exitFullscreen()
  } else {
    // false: Nova says how to leave full screen itself (upstream's notice is a separate popup).
    await S.app.requestFullscreen(false)
    if (S.app.isFullscreen() && !document.pointerLockElement) {
      showHint(keyboardLock ? ['Full screen · hold ', kbd('Esc'), ' to exit'] : ['Full screen · press ', kbd('Esc'), ' to exit'], 3500)
    }
  }
  dock.sync(); menu.sync()
}

function showKeyboard() {
  menu.close()
  const kb = S.app?.sidebar?.getScreenKeyboard?.()
  if (kb) kb.show()
  else toast('The keyboard is not available yet')
}

async function captureMouse() {
  menu.close()
  try {
    await S.app?.requestPointerLock(true)
  } catch {
    toast("This browser didn't allow capturing the mouse", { tone: 'warning' })
  }
}
const toggleCapture = () => (document.pointerLockElement ? document.exitPointerLock() : captureMouse())

function setMouseMode(mode) {
  if (!S.app) return
  if (mode === 'relative') { captureMouse(); return }
  if (document.pointerLockElement) document.exitPointerLock()
  const cfg = S.app.getInputConfig()
  cfg.mouseMode = mode
  S.app.setInputConfig(cfg)
  menu.sync()
}

function setTouchMode(mode) {
  if (!S.app) return
  const cfg = S.app.getInputConfig()
  cfg.touchMode = mode
  S.app.setInputConfig(cfg)
}

function sendCombo(keys) {
  const input = streamInput()
  if (!input) return
  // Modifier flags follow the keys held so far, as a real keyboard would send them.
  const MOD = { 16: 1, 17: 2, 18: 4, 91: 8 }
  let mods = 0
  for (const k of keys) { mods |= MOD[k] || 0; input.sendKey(true, k, mods) }
  for (const k of [...keys].reverse()) { mods &= ~(MOD[k] || 0); input.sendKey(false, k, mods) }
  toast('Sent to the PC')
}

async function stopStream() {
  S.leaving = true
  clearReconnect()
  try { await S.app?.getStream?.()?.stop() } catch { /* the page is leaving anyway */ }
}

async function disconnect() {
  await stopStream()
  location.assign('/')
}

async function quitGame() {
  await stopStream()
  try {
    await postJson('/api/host/cancel', { host_id: hostId })
  } catch {
    toast("Couldn't quit the game on the PC", { tone: 'danger' })
    await new Promise((r) => setTimeout(r, 1200))
  }
  location.assign('/')
}

async function reconnect() {
  await stopStream()
  location.reload()
}

// Quitting closes the game on the PC, so it takes a second press within a few seconds.
function quitButton() {
  const title = el('span', { class: 'nv-choice__title' }, 'Quit game')
  const sub = el('span', { class: 'nv-choice__sub' }, 'Closes it on the PC')
  let armed = 0
  const b = el('button', { type: 'button', class: 'nv-choice nv-choice--danger', 'data-nv-quit': true }, icon('power'), el('span', { class: 'nv-choice__text' }, title, sub))
  b.addEventListener('click', () => {
    if (armed) { clearTimeout(armed); quitGame(); return }
    title.textContent = 'Press again to quit'
    sub.textContent = 'Unsaved progress is lost'
    armed = setTimeout(() => { armed = 0; title.textContent = 'Quit game'; sub.textContent = 'Closes it on the PC' }, 4000)
  })
  return b
}

// ------------------------------------------------------------------------------ menu

const menu = (() => {
  const sheet = el('aside', { class: 'nv-sheet nv-smenu', role: 'dialog', 'aria-modal': 'true', 'aria-labelledby': 'nv-menu-title' })
  const o = overlay(sheet, {
    onClose: () => { S.menuOpen = false; refocusStream(); dock.reveal(1200) },
  })
  const title = el('h2', { class: 'nv-sheet__title', id: 'nv-menu-title' }, 'Nova')
  const chips = el('div', { class: 'nv-smenu__chips' })
  const band = el('div', { class: 'nv-statband' })
  const vals = {}
  for (const [k, label] of [['fps', 'FPS'], ['mbps', 'Mbps'], ['rtt', 'Network'], ['loss', 'Loss']]) {
    vals[k] = el('div', { class: 'nv-statband__value' }, '–')
    band.append(el('div', {}, vals[k], el('div', { class: 'nv-statband__label' }, label)))
  }
  const line = el('div', { class: 'nv-statband__line' }, 'Collecting…')
  band.append(line)

  const tile = (iconName, label, onclick) => {
    const state = el('span', { class: 'nv-qt__state' })
    const b = el('button', { type: 'button', class: 'nv-qt', onclick }, el('span', { class: 'nv-qt__icon' }, icon(iconName)), el('span', { class: 'nv-qt__title' }, label), state)
    b.stateEl = state
    return b
  }
  const tFull = tile('fullscreen', 'Full screen', () => toggleFullscreen())
  const tKbd = isTouch ? tile('keyboard', 'Keyboard', () => showKeyboard()) : null
  const tMouse = tile('mouse', 'Capture mouse', toggleCapture)
  const tStats = tile('stats', 'Stats overlay', () => toggleHud())
  const tKeys = tile('command', 'Special keys', () => { keysRow.hidden = !keysRow.hidden; tKeys.setAttribute('aria-expanded', String(!keysRow.hidden)) })
  const tHome = tile('back', 'Games', () => disconnect())
  tKeys.setAttribute('aria-expanded', 'false')
  tHome.stateEl.textContent = 'Keeps running'
  if (tKbd) tKbd.stateEl.textContent = 'On screen'
  tKeys.stateEl.textContent = 'Ctrl+Alt+Del…'
  const K = { ctrl: 17, alt: 18, shift: 16, win: 91, del: 46, tab: 9, esc: 27, f4: 115, prt: 44 }
  const keysRow = el('div', { class: 'nv-keys', hidden: true },
    ...[['Ctrl+Alt+Del', [K.ctrl, K.alt, K.del]], ['Alt+Tab', [K.alt, K.tab]], ['Win', [K.win]], ['Esc', [K.esc]], ['Alt+F4', [K.alt, K.f4]], ['Print Screen', [K.prt]]]
      .map(([label, keys]) => el('button', { type: 'button', class: 'nv-btn nv-btn--secondary', onclick: () => sendCombo(keys) }, label)))

  const mouseSeg = segmented('Mouse', [
    { value: 'follow', label: 'Pointer' }, { value: 'relative', label: 'Captured' }, { value: 'localCursor', label: 'Local cursor' }, { value: 'pointAndDrag', label: 'Drag' },
  ], 'follow', setMouseMode, { block: true })
  const touchSeg = segmented('Touch', [
    { value: 'mouseRelative', label: 'Trackpad' }, { value: 'pointAndDrag', label: 'Direct' }, { value: 'touch', label: 'Touch' }, { value: 'localCursor', label: 'Cursor' },
  ], 'mouseRelative', setTouchMode, { block: true })

  const apply = el('div', { class: 'nv-apply' },
    el('button', { type: 'button', class: 'nv-btn nv-btn--primary nv-btn--block', onclick: () => reconnect() }, icon('refresh', 'nv-icon--sm'), 'Reconnect to apply'))
  const quality = el('div')
  const summary = el('span', { class: 'nv-field__hint' })

  const section = (label, ...children) => el('section', { class: 'nv-section' }, el('h3', { class: 'nv-section__title' }, label), ...children)
  const body = el('div', { class: 'nv-sheet__body' },
    section('Connection', band),
    section('Controls', el('div', { class: 'nv-tiles' }, tFull, tMouse, tStats, tKbd, tKeys, tHome), keysRow),
    section('Mouse', mouseSeg, el('p', { class: 'nv-field__hint', style: { marginTop: '8px' } },
      'Pointer suits the desktop and menus. Captured sends raw movement for 3D games; ', ...chord('Z'), ' or Esc gives the pointer back.')),
    isTouch ? section('Touch', touchSeg) : null,
    section('Quality', summary, quality, apply),
    !isTouch ? section('Shortcuts', el('dl', { class: 'nv-shortcuts' },
      el('dt', {}, chord('M')), el('dd', {}, 'Open or close this menu'),
      el('dt', {}, chord('F')), el('dd', {}, 'Full screen'),
      el('dt', {}, chord('Z')), el('dd', {}, 'Capture or release the mouse'),
      el('dt', {}, chord('S')), el('dd', {}, 'Stats overlay'),
      el('dt', {}, chord('Q')), el('dd', {}, 'Disconnect, the game keeps running'))) : section('Gestures', el('dl', { class: 'nv-shortcuts' },
      el('dt', {}, 'Handle at the top'), el('dd', {}, 'Controls and this menu'),
      el('dt', {}, 'Three-finger tap'), el('dd', {}, 'Keyboard'),
      el('dt', {}, 'Two-finger drag'), el('dd', {}, 'Scroll'))),
  )
  const foot = el('div', { class: 'nv-sheet__foot' },
    el('div', { class: 'nv-exit' },
      el('button', { type: 'button', class: 'nv-choice', 'data-nv-disconnect': true, onclick: () => disconnect() }, icon('close'),
        el('span', { class: 'nv-choice__text' }, el('span', { class: 'nv-choice__title' }, 'Disconnect'), el('span', { class: 'nv-choice__sub' }, 'Game keeps running'))),
      quitButton()),
    creditLine(() => about?.open()))
  sheet.append(
    el('div', { class: 'nv-sheet__head' }, title, el('button', { type: 'button', class: 'nv-icon-btn', 'aria-label': 'Close menu', 'data-autofocus': true, onclick: () => o.close() }, icon('close'))),
    chips, body, foot)
  o.mount(root)

  function renderQuality() {
    const start = JSON.stringify(readSettings())
    summary.textContent = `Now: ${qualitySummary()}. Changes apply when you reconnect; the game keeps running.`
    quality.replaceChildren(qualityFields(() => { apply.classList.toggle('is-shown', JSON.stringify(readSettings()) !== start) }))
    apply.classList.remove('is-shown')
  }

  return {
    open() {
      if (S.phase !== 'playing') return
      hint.classList.remove('is-shown')
      // Keys held on the PC stay held while the menu has the keyboard: let them go now.
      streamInput()?.raiseAllKeys?.()
      releaseButtons()
      if (document.pointerLockElement) document.exitPointerLock()
      S.menuOpen = true
      renderQuality()
      this.sync()
      o.open()
    },
    close: () => o.close(),
    toggle() { if (o.isOpen()) o.close(); else this.open() },
    isOpen: () => o.isOpen(),
    setTitle(t) { title.textContent = t },
    sync() {
      const fs = !!document.fullscreenElement
      tFull.setAttribute('aria-pressed', String(fs)); tFull.stateEl.textContent = fs ? 'On' : 'Off'
      const locked = !!document.pointerLockElement
      tMouse.setAttribute('aria-pressed', String(locked)); tMouse.stateEl.textContent = locked ? 'On' : 'Off'
      tMouse.disabled = isTouch && !('requestPointerLock' in document.body)
      tStats.setAttribute('aria-pressed', String(S.hud)); tStats.stateEl.textContent = S.hud ? 'On' : 'Off'
      const cfg = S.app?.getInputConfig?.()
      if (cfg) { mouseSeg.setValue(cfg.mouseMode); touchSeg.setValue(cfg.touchMode) }
      const touchBtn = touchSeg.querySelector('[data-value="touch"]')
      if (touchBtn && S.capabilities) touchBtn.disabled = !S.capabilities.touch
      const poor = S.status !== 'Ok'
      chips.replaceChildren(
        el('span', { class: `nv-chip ${poor ? 'nv-chip--warning' : 'nv-chip--success'}` }, el('span', { class: 'nv-dot' }), poor ? 'Poor connection' : 'Live'),
        display ? el('span', { class: 'nv-chip nv-chip--accent' }, DISPLAY_LABEL[display] || display) : null,
        el('span', { class: 'nv-chip nv-num' }, formatMbps(readSettings().bitrate)))
    },
    stats(s) {
      if (!o.isOpen()) return
      vals.fps.textContent = s.fps != null ? Math.round(s.fps) : '–'
      vals.mbps.textContent = n1(s.mbps)
      vals.rtt.textContent = s.rtt == null ? '–' : `${n1(s.rtt)} ms`
      vals.loss.textContent = s.loss == null ? '–' : `${s.loss.toFixed(1)}%`
      line.textContent = [s.size, s.codec, s.decode != null && `decode ${n1(s.decode)} ms`, s.host != null && `PC ${n1(s.host)} ms`,
        s.decoder && `decoder ${s.decoder}`, s.dropped != null && `${s.dropped} frames dropped`].filter(Boolean).join(' · ') || 'Collecting…'
    },
  }
})()

let about = null

// ------------------------------------------------------------------------------ shortcuts

// Ctrl+Alt+Shift+<key>, the chord Moonlight clients use. Caught before upstream sends keys to the
// PC; the modifiers that already went out are released so nothing stays held on the PC.
addEventListener('keydown', (e) => {
  if (!(e.ctrlKey && e.altKey && e.shiftKey)) return
  const action = { KeyM: () => menu.toggle(), KeyQ: () => disconnect(), KeyS: () => toggleHud(), KeyF: () => toggleFullscreen(), KeyX: () => toggleFullscreen(),
    KeyZ: toggleCapture }[e.code]
  if (!action) return
  e.preventDefault()
  e.stopImmediatePropagation()
  streamInput()?.raiseAllKeys?.()
  action()
}, { capture: true })

document.addEventListener('fullscreenchange', () => { dock.sync(); menu.sync() })
document.addEventListener('pointerlockchange', () => {
  menu.sync()
  if (document.pointerLockElement) {
    dock.hide()
    // In full screen with the keyboard locked, Esc goes to the game: say what releases the mouse.
    showHint(document.fullscreenElement && keyboardLock
      ? ['Mouse captured · ', ...chord('Z'), ' releases it']
      : ['Mouse captured · press ', kbd('Esc'), ' to release'], 3500)
  } else if (S.phase === 'playing') {
    hint.classList.remove('is-shown')
  }
})

// ------------------------------------------------------------------------------ connection

function setNet(stateName) {
  if (S.net === stateName) return
  S.net = stateName
  const lost = S.phase === 'playing' && stateName === 'disconnected'
  netPill.classList.toggle('is-shown', lost)
  dock.setStatus(lost ? 'lost' : S.status !== 'Ok' ? 'poor' : 'ok')
}
function watchPeer(pc) {
  pc.addEventListener('connectionstatechange', () => setNet(pc.connectionState))
}

// ------------------------------------------------------------------------------ stream events

const LINE_HINTS = [
  [/Completed Stage: Launch Streamer/, 'Starting the game on your PC…', 1],
  [/WebRTC negotiation success|Trying Web Socket transport/, 'Setting up video…', 1],
  [/Using video pipeline/, 'Waiting for the first picture…', 2],
]

function onInfo(event) {
  const d = event.detail || {}
  if (d.type === 'app' && d.app?.title) {
    setTitle(d.app.title)
    // Upstream names the tab "Stream: …" from this same event, right after Nova's listener.
    setTimeout(() => { document.title = `${S.title} · Nova` })
  } else if (d.type === 'connectionComplete') {
    S.capabilities = d.capabilities
    veil.status('Waiting for the first picture…', 2)
    menu.sync()
  } else if (d.type === 'videoReady') {
    ready()
  } else if (d.type === 'connectionStatus') {
    const ok = d.status !== 'Poor'
    if ((S.status === 'Ok') !== ok) {
      S.status = d.status
      dock.setStatus(S.net === 'disconnected' ? 'lost' : ok ? 'ok' : 'poor')
      if (!ok && S.phase === 'playing') { toast('The connection is poor. A lower bitrate may help.', { tone: 'warning' }); dock.reveal(3000) }
      menu.sync()
    }
  } else if (d.type === 'serverMessage') {
    S.log.push(`Server: ${d.message}`)
    veil.status(String(d.message))
  } else if (d.type === 'addDebugLine') {
    const line = String(d.line || '').trim()
    if (!line) return
    S.log.push(line)
    if (S.log.length > 400) S.log.splice(0, S.log.length - 400)
    veil.log()
    const kind = d.additional?.type
    if (kind === 'fatal' || kind === 'fatalDescription') fail(line)
    else if (kind === 'informError') toast(line, { tone: 'warning' })
    else for (const [re, text, step] of LINE_HINTS) if (re.test(line)) veil.status(text, step)
  }
}

function setTitle(t) {
  if (!t || S.title === t) return
  S.title = t
  document.title = `${t} · Nova`
  dock.setTitle(t)
  menu.setTitle(t)
  veil.setTitle(`Starting ${t}`)
}

function ready() {
  if (S.phase === 'playing') return
  S.phase = 'playing'
  S.played = true
  clearReconnect()
  // The PC draws its own pointer in the video: hide the browser's over the stream (see stream.css).
  document.body.classList.add('nv-playing')
  veil.hide()
  refocusStream()
  dock.reveal(3500)
  if (!isTouch) setTimeout(() => showHint(['Menu: ', ...chord('M'), ' or rest the pointer on the top edge'], 4000), 600)
  else setTimeout(() => showHint('Tap the handle at the top for the menu', 4000), 600)
  startSound()
}

// Upstream keeps the sound muted until the first click or key on the game (the browser's autoplay
// rule). Most browsers allow sound right away on a site the user has used, so try that first; if
// the browser says no, keep it muted and say how to turn it on.
function startSound() {
  const a = document.querySelector('audio.audio-stream')
  if (!a || !a.muted) return
  a.muted = false
  setTimeout(() => {
    if (!a.paused || S.phase !== 'playing') return
    a.muted = true
    a.play().catch(() => {})
    setTimeout(() => showHint(['Sound is off · ', isTouch ? 'tap the game' : 'click the game or press a key', ' to turn it on'], 6000), 4800)
  }, 400)
}

// A lost connection (not the PC ending the stream) is retried by reloading the page, a few times.
const RETRYABLE = /no connection was possible|Peer State to failed|WebRTC|transport/i
const FINAL = /ConnectionTerminated|host was not found|codec|video format|video pipeline/i
let failTimer = 0

function fail(line) {
  if (S.leaving) return
  S.error = S.error || []
  S.error.push(line)
  if (S.phase === 'error' || S.phase === 'reconnecting') {
    // More lines of the same failure: keep the message current, never re-decide what happened.
    if (S.decided === 'error') veil.error(S.played ? 'The stream ended' : "Couldn't start the stream", friendly(S.error))
    return
  }
  if (menu.isOpen()) menu.close()
  dock.hide()
  netPill.classList.remove('is-shown')
  if (document.pointerLockElement) document.exitPointerLock()
  document.body.classList.remove('nv-playing')
  // Upstream reports a failure as several lines in a row: decide once they are all in.
  S.phase = 'error'
  clearTimeout(failTimer)
  failTimer = setTimeout(decide, 300)
}

function decide() {
  const all = S.error.join('\n')
  const n = reconnectState().n
  if (S.played || n > 0) {
    if (RETRYABLE.test(all) && !FINAL.test(all) && n < MAX_RECONNECTS) {
      S.phase = 'reconnecting'
      S.decided = 'reconnect'
      saveReconnect(n + 1)
      const timer = setTimeout(() => location.reload(), 1500 + n * 1500)
      veil.reconnecting(n + 1, () => { clearTimeout(timer); clearReconnect(); S.phase = 'error'; S.decided = 'error'; veil.error('The stream ended', friendly(S.error)) })
      return
    }
    clearReconnect()
  }
  S.decided = 'error'
  veil.error(S.played || n > 0 ? 'The stream ended' : "Couldn't start the stream", friendly(S.error))
}

function friendly(lines) {
  const all = lines.join('\n')
  const played = S.played || reconnectState().n > 0
  if (/host was not found/i.test(all)) return "This stream link points to a PC the browser client doesn't know. Go back to your games and start it from there."
  if (/codec|video pipeline|video format/i.test(all)) return 'This browser cannot decode the chosen video format. Pick H.264 under Quality in the stream settings, then try again.'
  if (/ConnectionTerminated/i.test(all)) return 'The PC closed the stream. The game may have quit, or another device took over.'
  if (played && RETRYABLE.test(all)) return "The connection to your PC dropped and didn't come back. Check this device's network, then try again; the game is still running on the PC."
  if (RETRYABLE.test(all)) return "The video connection couldn't be set up. Check that this device is on the same network as the PC and that the PC's firewall allows the browser client's ports."
  return lines[lines.length - 1]
}

// Slow start: say what is going on instead of spinning forever.
setTimeout(() => { if (S.phase === 'connecting') veil.slow('This is taking longer than usual. A game that is still starting on the PC can take a minute.') }, 20000)
setTimeout(() => { if (S.phase === 'connecting') veil.slow('Still waiting. If nothing happens, go back and try again, or open the details to see what the connection is doing.') }, 60000)

// ------------------------------------------------------------------------------ boot

document.body.append(root)
{
  const n = reconnectState().n
  if (n > 0) { veil.setTitle('Reconnecting'); veil.status(`Reconnecting to your PC… (try ${n} of ${MAX_RECONNECTS})`, 0) }
}

// Game title and artwork for the loading screen.
;(async () => {
  let title = ''
  try {
    const apps = (await getJson(`/api/apps?host_id=${hostId}`)).apps || []
    title = apps.find((a) => a.app_id === appId)?.title || ''
  } catch { /* the stream reports the title too */ }
  if (title) setTitle(title)
  let src = ''
  try {
    const lib = await getJson('/nova/library')
    const entry = (lib.apps || []).find((a) => a.name === (S.title || title))
    if (entry?.poster) src = `/nova/art?index=${entry.index}&kind=poster`
  } catch { /* no artwork: the placeholder shows */ }
  veil.setArt(src, S.title || title)
  try {
    S.session = await getJson('/nova/session')
    about = aboutDialog(S.session)
  } catch { about = aboutDialog(null) }
})()

try { if (localStorage.getItem('nvStatsHud') === '1') toggleHud(true) } catch { /* ignore */ }

// Stream events and WebRTC connections: early.js recorded them from the first one; replay those,
// then follow live.
const hub = window.__novaStreamInfo
if (hub) {
  for (const e of hub.events.splice(0)) onInfo(e)
  hub.listeners.push(onInfo)
  hub.peers.forEach(watchPeer)
  hub.onPeer = watchPeer
}

// Upstream's ViewerApp (window.app) drives the controls.
const started = performance.now()
;(function waitForApp() {
  const app = window.app
  const stream = app?.getStream?.()
  if (stream) {
    S.app = app
    if (!hub) stream.addInfoListener(onInfo)
    menu.sync()
    return
  }
  if (performance.now() - started > 30000) {
    fail('The stream page did not start. Reload the page, or go back to your games.')
    return
  }
  setTimeout(waitForApp, 50)
})()

// Leaving the tab: tell the PC so the session ends cleanly (the game keeps running).
addEventListener('pagehide', () => { if (S.phase === 'playing') S.app?.getStream?.()?.stop?.() })
