// Chordpeggio web version: the page. The plug-in's engine (WebAssembly, engine.js) runs in an
// AudioWorklet; this file builds the controls and talks to it with messages.
'use strict';

// the SoundFont: a copy next to the page if there is one, else the bank's own pinned release
const SF_REMOTE = 'https://raw.githubusercontent.com/mrbumpy409/GeneralUser-GS/684543d5e5efaef08d02be50dcda8d552478fa60/GeneralUser-GS.sf2';
// inside claude.ai the page saves files through the platform (only some file types: MIDI and WAV go in a zip)
const IN_CLAUDE = typeof window.claude !== 'undefined';
const SF_URLS = [new URLSearchParams (location.search).get ('sf'), IN_CLAUDE ? 'GeneralUser-GS.sf2' : null, SF_REMOTE].filter (Boolean);
let claudeDownloads = null;
if (IN_CLAUDE) Promise.resolve ().then (() => window.claude.use ('downloads')).then (d => { claudeDownloads = d; }).catch (() => {});
const store = {
    get (k) { try { return localStorage.getItem (k); } catch (e) { return null; } },
    set (k, v) { try { localStorage.setItem (k, v); } catch (e) {} },
};
const SF_SIZE = 32319396;
const SONG_KEY = 'chordpeggio-web-song';
const FIRST_PRESET = 'Heroic - Legend Begins';
const PFX = ['arp', 'chd', 'rec', 'mel', 'bas', 'cnt', 'drm'];
const TRACKS = [
    { s: 3, name: 'Melody', c: '#4cf08a', list: 'melody' },
    { s: 0, name: 'Arp', c: '#4fd1c5', list: 'arp' },
    { s: 1, name: 'Chord', c: '#b794f4', list: 'progressions' },
    { s: 4, name: 'Bass', c: '#c46cf5', list: 'bass' },
    { s: 5, name: 'Counter', c: '#8f9cf5', list: 'counter' },
    { s: 6, name: 'Drums', c: '#ff9a52', list: 'drums' },
];
const NOTE_NAMES = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'Ab', 'A', 'Bb', 'B'];

const $ = (sel, el) => (el || document).querySelector (sel);
const el = (tag, props, ...kids) =>
{
    const e = document.createElement (tag);
    if (props) for (const [k, v] of Object.entries (props))
    {
        if (k === 'class') e.className = v;
        else if (k === 'style') e.style.cssText = v;
        else if (k.startsWith ('on')) e.addEventListener (k.slice (2), v);
        else if (k in e && typeof v !== 'string') e[k] = v;
        else e.setAttribute (k, v);
    }
    for (const k of kids) if (k != null) e.append (k);
    return e;
};

let ctx, node, info, state, status;
const pidx = {};                  // parameter id -> index
const binds = new Map ();         // parameter id -> [update functions]
const cards = {};                 // section -> card parts
const viewK = [0, 0, 0, 0, 0, 0, 0];
const patterns = {};              // section -> pattern json (the one shown)
const pending = new Map ();
let nextId = 1;
let sfBuffer = null;

// ---- talking to the engine ------------------------------------------------------------------
function call (fn, args, withState)
{
    return new Promise ((resolve, reject) =>
    {
        const id = nextId++;
        pending.set (id, { resolve, reject });
        node.port.postMessage ({ id, fn, args: args || [], withState: withState !== false });
    });
}

function onEngineMessage (e)
{
    const m = e.data;
    if (m.type === 'status') { status = JSON.parse (m.status); showStatus (); return; }
    if (m.type === 'reply')
    {
        const p = pending.get (m.id);
        pending.delete (m.id);
        if (m.state) applyState (JSON.parse (m.state));
        if (p) m.error ? p.reject (new Error (m.error)) : p.resolve (m.result);
    }
}

const val = (id) => state ? state.values[pidx[id]] : 0;
const txt = (id) => state ? state.texts[pidx[id]] : '';
const sid = (s, name) => PFX[s] + '_' + name;
const param = (id) => info.params[pidx[id]];

function bind (id, fn) { if (! binds.has (id)) binds.set (id, []); binds.get (id).push (fn); }

async function act (fn, args, opts)
{
    // a user action: run it, show its message, redraw the patterns, remember it for undo
    try
    {
        const r = await call (fn, args, true);
        if (typeof r === 'string' && r) say (r);
        if (! opts || opts.patterns !== false) await refreshPatterns ();
        snapshot ();
        return r;
    }
    catch (err) { say ('Error: ' + err.message); }
}

async function setParam (id, plain, final)
{
    await call ('set', [id, plain], !! final);
    if (final) { snapshot (); if (/(_bars|_rate|_patterns|tsNum|tsDen)$/.test (id)) refreshPatterns (); }
}

function say (t) { $('#msg').textContent = t; }

// ---- controls bound to parameters -----------------------------------------------------------
function toNorm (p, v)
{
    let x = Math.min (1, Math.max (0, (v - p.min) / (p.max - p.min)));
    return p.skew !== 1 ? Math.pow (x, p.skew) : x;
}
function fromNorm (p, x)
{
    x = Math.min (1, Math.max (0, x));
    if (p.skew !== 1 && x > 0) x = Math.exp (Math.log (x) / p.skew);
    let v = p.min + (p.max - p.min) * x;
    if (p.step > 0) v = p.min + p.step * Math.round ((v - p.min) / p.step);
    return Math.min (p.max, Math.max (p.min, v));
}

function fillSelect (sel, p)
{
    sel.innerHTML = '';
    if (p.kind === 'choice') p.choices.forEach ((c, i) => sel.append (el ('option', { value: i }, c)));
    else for (let v = p.min; v <= p.max; v += 1) sel.append (el ('option', { value: v }, String (v)));
}

/** Wires an existing input / select to a parameter. */
function wire (input, id)
{
    const p = param (id);
    if (! p) { console.warn ('no parameter', id); return; }
    if (input.tagName === 'SELECT')
    {
        if (! input.options.length) fillSelect (input, p);
        input.addEventListener ('change', () => setParam (id, +input.value, true));
        bind (id, () => { const v = String (Math.round (val (id))); if (input.value !== v) input.value = v; });
    }
    else if (input.type === 'checkbox')
    {
        input.addEventListener ('change', () => setParam (id, input.checked ? 1 : 0, true));
        bind (id, () => { input.checked = val (id) > 0.5; });
    }
    else if (input.type === 'range')
    {
        input.min = 0; input.max = 1000; input.step = 1;
        input.addEventListener ('input', () => setParam (id, fromNorm (p, input.value / 1000), false));
        input.addEventListener ('change', () => setParam (id, fromNorm (p, input.value / 1000), true));
        bind (id, () => { if (document.activeElement !== input) input.value = Math.round (toNorm (p, val (id)) * 1000); input.title = p.name + ': ' + txt (id); });
    }
    else if (input.type === 'number')
    {
        input.addEventListener ('change', () => setParam (id, Math.min (p.max, Math.max (p.min, +input.value || p.def)), true));
        bind (id, () => { if (document.activeElement !== input) input.value = Math.round (val (id) * 10) / 10; });
    }
}

/** A labelled control for any parameter (the "more settings" panels). */
function paramControl (id, label)
{
    const p = param (id);
    if (! p) return null;
    const name = label || p.name;
    if (p.kind === 'bool')
    {
        const cb = el ('input', { type: 'checkbox' });
        wire (cb, id);
        return el ('label', { class: 'param bool tog' }, cb, name);
    }
    if (p.kind === 'choice' || (p.kind === 'int' && p.max - p.min <= 32))
    {
        const sel = el ('select');
        fillSelect (sel, p);
        wire (sel, id);
        return el ('div', { class: 'param' }, el ('label', null, name), sel);
    }
    const r = el ('input', { type: 'range' });
    wire (r, id);
    const b = el ('b');
    bind (id, () => { b.textContent = txt (id); });
    return el ('div', { class: 'param' }, el ('label', null, name, b), r);
}

// ---- state from the engine -------------------------------------------------------------------
function applyState (st)
{
    state = st;
    for (const [id, fns] of binds) for (const f of fns) f ();
    $('#play').classList.toggle ('on', val ('play') > 0.5);
    $('#play').textContent = val ('play') > 0.5 ? 'STOP' : 'PLAY';
    for (const t of TRACKS) updateCard (t.s);
}

async function refreshState () { applyState (JSON.parse (await call ('state', [], false))); }

async function refreshPatterns (only)
{
    for (const t of TRACKS)
    {
        if (only !== undefined && only !== t.s) continue;
        patterns[t.s] = JSON.parse (await call ('pattern', [t.s, viewK[t.s]], false));
        drawGrid (t.s);
    }
}

// ---- top bar ---------------------------------------------------------------------------------
function buildTop ()
{
    document.querySelectorAll ('[data-param]').forEach (e => wire (e, e.dataset.param));
    // song length menu reads better as words
    const sp = $('#songParts');
    [...sp.options].forEach (o => { o.textContent = +o.value === 0 ? 'Length: auto' : o.value + (o.value === '1' ? ' pattern' : ' patterns'); });
    const ds = $('#diceStyle');
    [...ds.options].forEach ((o, i) => { o.textContent = i === 0 ? 'Style: Random' : 'Style: ' + o.textContent; });

    // factory presets by category ("Undead - Lich King's Crypt" -> Undead)
    const cats = [];
    const byCat = {};
    info.presets.forEach ((n, i) =>
    {
        const c = n.includes (' - ') ? n.split (' - ')[0] : 'Classic';
        if (! byCat[c]) { byCat[c] = []; cats.push (c); }
        byCat[c].push (i);
    });
    const pc = $('#presetCat'), ps = $('#preset');
    cats.forEach (c => pc.append (el ('option', { value: c }, c + ' (' + byCat[c].length + ')')));
    const fillPresets = () =>
    {
        ps.innerHTML = '';
        ps.append (el ('option', { value: -1 }, 'Presets…'));
        byCat[pc.value].forEach (i => ps.append (el ('option', { value: i }, info.presets[i].split (' - ').slice (-1)[0])));
    };
    pc.addEventListener ('change', fillPresets);
    const choose = async (i) =>
    {
        i = (i + info.presets.length) % info.presets.length;
        const n = info.presets[i];
        pc.value = n.includes (' - ') ? n.split (' - ')[0] : 'Classic';
        fillPresets ();
        ps.value = i;
        TRACKS.forEach (t => { viewK[t.s] = 0; });
        await act ('apply_preset', [i]);
    };
    ps.addEventListener ('change', () => { if (+ps.value >= 0) choose (+ps.value); });
    $('#prevPreset').onclick = () => choose ((+ps.value >= 0 ? +ps.value : 0) - 1);
    $('#nextPreset').onclick = () => choose ((+ps.value >= 0 ? +ps.value : -1) + 1);
    pc.value = cats.includes ('Heroic') ? 'Heroic' : cats[0];
    fillPresets ();
    buildTop.choose = choose;

    $('#rollAll').onclick = () => { TRACKS.forEach (t => { viewK[t.s] = 0; }); ps.value = -1; act ('roll_all', [seed ()]); };
    const ar = $('#arrange');
    ar.append (el ('option', { value: -1 }, 'Arrangement…'));
    info.arrangements.forEach ((n, i) => ar.append (el ('option', { value: i }, n)));
    ar.addEventListener ('change', async () => { if (+ar.value >= 0) await act ('arrangement', [+ar.value]); ar.value = -1; });

    $('#play').onclick = togglePlay;
    $('#panic').onclick = () => { call ('panic', [], false); say ('All notes off'); };
    $('#undo').onclick = undo;
    $('#redo').onclick = redo;
    $('#exportMidi').onclick = () => exportSong ('midi');
    $('#exportWav').onclick = () => exportSong ('wav');
    $('#saveFile').onclick = saveFile;
    $('#loadFile').onclick = () => $('#fileInput').click ();
    $('#fileInput').onchange = openFile;
    $('#share').onclick = shareLink;
    if (IN_CLAUDE) $('#share').hidden = true;   // links with a song in them only work on the GitHub Pages copy
}

function seed () { return (Math.random () * 0x7fffffff) | 0; }

function togglePlay ()
{
    setParam ('play', val ('play') > 0.5 ? 0 : 1, true);
}

// ---- track cards -----------------------------------------------------------------------------
function groupedOptions (sel, items, placeholder)
{
    // items: [[category, name], ...] -> optgroups; option value = index
    sel.innerHTML = '';
    if (placeholder) sel.append (el ('option', { value: -1 }, placeholder));
    let g = null, cat = null;
    items.forEach ((it, i) =>
    {
        if (it[0] !== cat) { cat = it[0]; g = el ('optgroup', { label: cat }); sel.append (g); }
        g.append (el ('option', { value: i }, it[1]));
    });
}

function buildCard (t)
{
    const s = t.s;
    const card = el ('section', { class: 'card', style: '--c:' + t.c });
    const parts = { card, color: t.c };

    // header: name, on, mute, solo, die, volume, meter
    const en = el ('input', { type: 'checkbox', title: 'Track on / off' });
    wire (en, sid (s, 'enabled'));
    const mute = el ('button', { title: 'Mute', onclick: () => setParam (sid (s, 'mute'), val (sid (s, 'mute')) > 0.5 ? 0 : 1, true) }, 'M');
    const solo = el ('button', { title: 'Solo', onclick: () => setParam (sid (s, 'solo'), val (sid (s, 'solo')) > 0.5 ? 0 : 1, true) }, 'S');
    bind (sid (s, 'mute'), () => mute.classList.toggle ('on', val (sid (s, 'mute')) > 0.5));
    bind (sid (s, 'solo'), () => solo.classList.toggle ('on', val (sid (s, 'solo')) > 0.5));
    const die = el ('button', { title: 'Roll this track: a random pattern and sound (in the dice style)', onclick: () => { viewK[s] = 0; act ('roll_section', [s, seed ()]); } }, '🎲');
    const vol = el ('input', { type: 'range', class: 'vol' });
    wire (vol, sid (s, 'vol'));
    const meter = el ('span', { class: 'meter' }, el ('i'));
    parts.meter = meter.firstChild;
    card.append (el ('div', { class: 'card-h' }, el ('label', { class: 'tog' }, en, el ('h2', null, t.name)), mute, solo, die,
                     el ('span', { class: 'lbl' }, 'Vol'), vol, meter));

    // sound and source
    const snd = el ('select', { title: 'Built-in sound' });
    if (s === 6) groupedOptions (snd, info.kits.map (k => ['Drum kits', k]));
    else groupedOptions (snd, info.sounds);
    snd.addEventListener ('change', () =>
    {
        const name = s === 6 ? info.kits[+snd.value] : info.sounds[+snd.value][1];
        act ('sound', [s, name], { patterns: false });
    });
    const src = el ('select', { title: 'Built-in synth, or a real instrument from the SoundFont' });
    src.append (el ('option', { value: -2 }, 'Built-in synth'));
    src.append (el ('option', { value: -1 }, 'SoundFont: Auto'));
    if (s === 6) info.gmKits.forEach (k => src.append (el ('option', { value: k[0] }, 'SoundFont kit: ' + k[1])));
    else info.gm.forEach ((n, i) => src.append (el ('option', { value: i }, 'SoundFont: ' + (i + 1) + ' ' + n)));
    src.addEventListener ('change', () =>
    {
        const v = +src.value;
        act ('source', [s, v >= -1 ? 1 : 0, v >= -1 ? v : -1], { patterns: false });
    });
    parts.snd = snd; parts.src = src;
    parts.label = el ('span', { class: 'lbl' });
    card.append (el ('div', { class: 'line' }, snd, src), parts.label);

    // pattern presets and tools
    const pre = el ('select', { title: 'Pattern presets' });
    const list = info[t.list];
    groupedOptions (pre, list.map (x => [x[0], x[1]]), list.length + (s === 1 ? ' progressions…' : ' presets…'));
    let rhy = null;
    if (s === 1)
    {
        rhy = el ('select', { title: 'Chord rhythm' });
        rhy.append (el ('option', { value: -1 }, 'Its own rhythm'));
        info.rhythms.forEach ((n, i) => rhy.append (el ('option', { value: i }, n)));
    }
    const loadPre = () => { if (+pre.value >= 0) { viewK[s] = 0; act ('section_preset', [s, +pre.value, rhy ? +rhy.value : -1]); } };
    pre.addEventListener ('change', loadPre);
    if (rhy) rhy.addEventListener ('change', loadPre);
    parts.pre = pre;
    const tools = el ('span', { class: 'grp' },
        el ('button', { title: 'A new pattern made up on the spot', onclick: () => { viewK[s] = 0; act ('generate', [s, seed ()]); } }, 'Generate'),
        el ('button', { title: 'A variation of the pattern shown', onclick: () => act ('vary', [s, viewK[s], seed ()]) }, 'Vary'),
        el ('button', { title: s === 1 ? 'Random inversions' : 'Turn the pattern upside down', onclick: () => act ('invert', [s, viewK[s], seed ()]) }, 'Invert'),
        el ('button', { title: 'Clear the pattern shown (draw your own)', onclick: () => act ('clear_pattern', [s, viewK[s]]) }, 'Clear'));
    card.append (el ('div', { class: 'line' }, pre, rhy, tools));

    // pattern squares 1-6, Var, plays in 1-6
    const sqWrap = el ('span', { class: 'squares', title: 'Patterns 1-6: click one to see and edit it (a dim one adds patterns up to it)' });
    parts.sq = [];
    for (let k = 0; k < 6; ++k)
    {
        const b = el ('button', { class: 'sq', onclick: async () =>
        {
            if (k + 1 > val (sid (s, 'patterns'))) await setParam (sid (s, 'patterns'), k + 1, true);
            viewK[s] = k;
            updateCard (s);
            refreshPatterns (s);
        } }, String (k + 1));
        parts.sq.push (b); sqWrap.append (b);
    }
    const varBtn = el ('button', { title: 'Var: the pattern shown plays as written the first time, then variations of it', onclick: () =>
    {
        const id = viewK[s] === 0 ? sid (s, 'varLoop') : sid (s, 'var' + (viewK[s] + 1));
        setParam (id, val (id) > 0.5 ? 0 : 1, true);
    } }, 'Var');
    parts.varBtn = varBtn;
    const inWrap = el ('span', { class: 'squares', title: 'Plays in song patterns 1-6 (off = silent there)' }, el ('span', { class: 'lbl' }, 'Plays in'));
    parts.inb = [];
    for (let k = 0; k < 6; ++k)
    {
        const id = sid (s, 'in' + (k + 1));
        const b = el ('button', { class: 'in', onclick: () => setParam (id, val (id) > 0.5 ? 0 : 1, true) }, String (k + 1));
        parts.inb.push (b); inWrap.append (b);
    }
    card.append (el ('div', { class: 'line' }, el ('span', { class: 'lbl' }, 'Pattern'), sqWrap, varBtn, inWrap));

    // the grid
    const cv = el ('canvas', { class: 'grid', title: 'Click to add or remove a note' });
    cv.addEventListener ('pointerdown', (e) => gridClick (s, e));
    parts.cv = cv;
    card.append (cv);

    // everything else about the track
    const more = el ('details');
    more.append (el ('summary', null, 'More ' + t.name + ' settings'));
    const box = el ('div', { class: 'params' });
    const hide = new Set (['enabled', 'mute', 'solo', 'vol', 'src', 'sfprog', 'chan', 'varLoop', 'patterns']);
    for (let k = 1; k <= 6; ++k) { hide.add ('in' + k); hide.add ('var' + k); }
    const strip = new RegExp ('^' + t.name + ' ');
    const fx = [];
    info.params.forEach (p =>
    {
        if (! p.id.startsWith (PFX[s] + '_')) return;
        const short = p.id.slice (4);
        if (hide.has (short)) return;
        const c = paramControl (p.id, p.name.replace (strip, ''));
        if (! c) return;
        if (short.startsWith ('fx') || short === 'pan') fx.push (c); else box.append (c);
    });
    const order = el ('input', { type: 'text', placeholder: '1 2 1 3', title: 'The order the patterns play in (empty = 1 2 3 ... in turn)' });
    order.addEventListener ('change', () => act ('order', [s, order.value]));
    parts.order = order;
    box.append (el ('div', { class: 'param' }, el ('label', null, 'Pattern order'), order));
    box.append (el ('h4', null, 'FX'));
    const fxSel = el ('select');
    fxSel.append (el ('option', { value: '' }, 'FX preset…'));
    info.fxPresets.forEach (n => fxSel.append (el ('option', { value: n }, n)));
    fxSel.addEventListener ('change', async () => { if (fxSel.value) await act ('fx_preset', [s, fxSel.value], { patterns: false }); fxSel.value = ''; });
    box.append (el ('div', { class: 'param' }, el ('label', null, 'FX preset'), fxSel));
    fx.forEach (c => box.append (c));
    more.append (box);
    card.append (more);

    cards[s] = parts;
    return card;
}

function updateCard (s)
{
    const c = cards[s];
    if (! c || ! state) return;
    const sec = state.sections[s];
    c.card.classList.toggle ('off', val (sid (s, 'enabled')) < 0.5);
    const sound = sec.sound.replace (/\*+$/, '');
    const idx = s === 6 ? info.kits.indexOf (sound) : info.sounds.findIndex (x => x[1] === sound);
    if (idx >= 0) c.snd.value = idx;
    const prog = val (sid (s, 'sfprog'));
    c.src.value = sec.wantsSf ? String (Math.round (prog)) : '-2';
    if (c.src.value === '' ) c.src.value = '-1';
    const auto = c.src.querySelector ('option[value="-1"]');
    const autoName = sec.autoProgram >= 0 ? (s === 6 ? (info.gmKits.find (k => k[0] === sec.autoProgram) || [0, ''])[1] : info.gm[sec.autoProgram]) : 'none for this sound';
    auto.textContent = 'SoundFont: Auto (' + autoName + ')';
    c.label.textContent = 'Plays: ' + sec.label + (sec.wantsSf && ! sec.usesSf ? (sfBuffer ? '  (no SoundFont instrument: built-in synth)' : '  (built-in synth until the SoundFont has loaded)') : '');
    const count = Math.round (val (sid (s, 'patterns')));
    if (viewK[s] >= count) viewK[s] = 0;
    c.sq.forEach ((b, k) =>
    {
        b.classList.toggle ('exists', k < count);
        b.classList.toggle ('view', k === viewK[s]);
        b.classList.toggle ('owned', k > 0 && sec.owned[k - 1] === 1);
    });
    const vid = viewK[s] === 0 ? sid (s, 'varLoop') : sid (s, 'var' + (viewK[s] + 1));
    c.varBtn.classList.toggle ('on', val (vid) > 0.5);
    c.inb.forEach ((b, k) =>
    {
        b.classList.toggle ('on', val (sid (s, 'in' + (k + 1))) > 0.5);
        b.classList.toggle ('dim', k >= state.songLength);
    });
    if (document.activeElement !== c.order) c.order.value = sec.order;
}

// ---- pattern grid ----------------------------------------------------------------------------
function gridGeom (s)
{
    const p = patterns[s];
    const cv = cards[s].cv;
    const steps = Math.max (1, p.perBar * p.bars);
    return { p, cv, steps, w: cv.width / steps, h: cv.height / p.rows };
}

function drawGrid (s)
{
    const c = cards[s];
    const p = patterns[s];
    if (! c || ! p) return;
    const cv = c.cv;
    const dpr = window.devicePixelRatio || 1;
    const W = Math.max (100, Math.round (cv.clientWidth * dpr)), H = Math.max (60, Math.round (cv.clientHeight * dpr));
    if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
    const g = cv.getContext ('2d');
    const { steps, w, h } = gridGeom (s);
    const accent = c.color;
    g.clearRect (0, 0, W, H);
    // rows: the tonic / root row of melody and bass lines stands out
    for (let r = 0; r < p.rows; ++r)
    {
        const y = H - (r + 1) * h;
        if (p.rowOffset > 0 && (r - p.rowOffset) % 7 === 0) { g.fillStyle = 'rgba(255,255,255,0.06)'; g.fillRect (0, y, W, h); }
        else if (r % 2) { g.fillStyle = 'rgba(255,255,255,0.02)'; g.fillRect (0, y, W, h); }
    }
    for (let i = 0; i <= steps; ++i)
    {
        const bar = i % p.perBar === 0;
        g.fillStyle = bar ? 'rgba(255,255,255,0.25)' : 'rgba(255,255,255,0.06)';
        g.fillRect (Math.round (i * w), 0, bar ? 2 : 1, H);
    }
    // play head (when the pattern shown is the one playing)
    let head = -1;
    if (status && status.steps[s] >= 0)
    {
        const pat = status.variants[s] >= 0 ? Math.floor (status.variants[s] / 4) : 0;   // the plug-in's squares: variant / 4
        if (pat === viewK[s]) head = status.steps[s] % steps;
    }
    if (head >= 0) { g.fillStyle = 'rgba(255,255,255,0.12)'; g.fillRect (head * w, 0, w, H); }
    for (const n of p.notes)
    {
        const x = n[0] * w, y = H - (n[2] + 1) * h;
        if (n[2] < 0 || n[2] >= p.rows) continue;
        g.globalAlpha = 0.45 + 0.55 * Math.min (1, n[3]);
        g.fillStyle = accent;
        g.fillRect (x + 1, y + 1, Math.max (2, n[1] * w - 2), Math.max (2, h - 2));
    }
    g.globalAlpha = 1;
}

function gridClick (s, e)
{
    const p = patterns[s];
    if (! p) return;
    const r = cards[s].cv.getBoundingClientRect ();
    const steps = p.perBar * p.bars;
    const step = Math.floor ((e.clientX - r.left) / r.width * steps);
    const row = p.rows - 1 - Math.floor ((e.clientY - r.top) / r.height * p.rows);
    if (step < 0 || step >= steps || row < 0 || row >= p.rows) return;
    act ('toggle_note', [s, viewK[s], step, row, 1]);
}

// ---- what is playing now ---------------------------------------------------------------------
function chordName (notes)
{
    if (! notes || ! notes.length) return '—';
    const pcs = [...new Set (notes.map (n => ((n % 12) + 12) % 12))];
    const shapes = [['', [0, 4, 7]], ['m', [0, 3, 7]], ['dim', [0, 3, 6]], ['aug', [0, 4, 8]], ['sus4', [0, 5, 7]], ['sus2', [0, 2, 7]],
                    ['7', [0, 4, 7, 10]], ['maj7', [0, 4, 7, 11]], ['m7', [0, 3, 7, 10]], ['m7b5', [0, 3, 6, 10]], ['dim7', [0, 3, 6, 9]],
                    ['add9', [0, 2, 4, 7]], ['m(add9)', [0, 2, 3, 7]], ['6', [0, 4, 7, 9]], ['m6', [0, 3, 7, 9]], ['5', [0, 7]]];
    const bass = ((Math.min (...notes) % 12) + 12) % 12;
    let best = null;
    for (const root of pcs)
        for (const [nm, iv] of shapes)
        {
            const set = iv.map (i => (root + i) % 12);
            if (set.length === pcs.length && pcs.every (x => set.includes (x)))
                if (! best || root === bass) best = NOTE_NAMES[root] + nm + (root !== bass ? '/' + NOTE_NAMES[bass] : '');
        }
    return best || pcs.map (x => NOTE_NAMES[x]).join (' ');
}

function showStatus ()
{
    if (! status || ! state) return;
    $('#chordName').textContent = chordName (status.chord);
    for (const t of TRACKS)
    {
        const c = cards[t.s];
        c.meter.style.width = Math.min (100, Math.sqrt (status.meters[t.s]) * 160) + '%';
        const part = status.parts[t.s];
        const pat = status.steps[t.s] >= 0 && status.variants[t.s] >= 0 ? Math.floor (status.variants[t.s] / 4) : -1;
        c.sq.forEach ((b, k) => b.classList.toggle ('playing', pat === k));
        c.inb.forEach ((b, k) => b.classList.toggle ('now', status.steps[t.s] >= 0 && part === k));
        drawGrid (t.s);
    }
}

// ---- global settings -------------------------------------------------------------------------
function buildGlobal ()
{
    const box = $('#globalParams');
    const groups = [
        ['Play & harmony', ['thru', 'thruSrc', 'followSrc', 'followTgt', 'followMode', 'gOctave', 'retrig', 'tsNum', 'tsDen', 'scaleLock']],
        ['Chords, melody & bass', ['chordType', 'inversion', 'voicing', 'chordStyle', 'arpMode', 'melMode', 'bassMode', 'bassDouble', 'cntMode']],
        ['Master', ['mOn', 'mRumble', 'mLow', 'mMud', 'mPres', 'mAir', 'mHiss', 'mThresh', 'mRatio', 'mAttack', 'mRelease', 'mMakeup', 'mLimit', 'mCeil', 'mWidth']],
    ];
    for (const [title, ids] of groups)
    {
        box.append (el ('h4', null, title));
        ids.forEach (id => { const c = paramControl (id); if (c) box.append (c); });
    }
    box.append (el ('h4', null, 'Bars'));
    box.append (el ('div', { class: 'param' }, el ('label', null, 'Every track'),
        el ('span', { class: 'grp' }, el ('button', { onclick: () => act ('bars', [-1]) }, 'Bars −'), el ('button', { onclick: () => act ('bars', [1]) }, 'Bars +'))));
}

// ---- keyboard, computer keys, MIDI in --------------------------------------------------------
let baseNote = 48;
const held = new Set ();
function noteOn (n, v) { if (held.has (n)) return; held.add (n); node.port.postMessage ({ fn: 'midi', args: [0x90, n, v || 100] }); keyShow (n, true); }
function noteOff (n) { if (! held.has (n)) return; held.delete (n); node.port.postMessage ({ fn: 'midi', args: [0x80, n, 0] }); keyShow (n, false); }
function keyShow (n, on) { const k = document.querySelector ('.key[data-n="' + n + '"]'); if (k) k.classList.toggle ('down', on); }

function buildKeyboard ()
{
    const kb = $('#keyboard');
    const draw = () =>
    {
        kb.innerHTML = '';
        const whites = [];
        for (let n = baseNote; n <= baseNote + 24; ++n) if (! [1, 3, 6, 8, 10].includes (n % 12)) whites.push (n);
        const ww = 100 / whites.length;
        whites.forEach ((n, i) =>
        {
            const k = el ('div', { class: 'key w', style: 'left:' + (i * ww) + '%;width:' + ww + '%' });
            k.dataset.n = n;
            if (n % 12 === 0) k.append (el ('span', null, 'C' + (n / 12 - 1)));
            kb.append (k);
            if ([0, 2, 5, 7, 9].includes (n % 12) && n < baseNote + 24)
            {
                const b = el ('div', { class: 'key b', style: 'left:' + ((i + 1) * ww - ww * 0.3) + '%;width:' + (ww * 0.6) + '%' });
                b.dataset.n = n + 1;
                kb.append (b);
            }
        });
        $('#octLabel').textContent = 'C' + (baseNote / 12 - 1);
    };
    draw ();
    const down = new Map ();
    kb.addEventListener ('pointerdown', (e) =>
    {
        const k = e.target.closest ('.key');
        if (! k) return;
        kb.setPointerCapture (e.pointerId);
        down.set (e.pointerId, +k.dataset.n);
        noteOn (+k.dataset.n, 100);
    });
    const up = (e) => { if (down.has (e.pointerId)) { noteOff (down.get (e.pointerId)); down.delete (e.pointerId); } };
    kb.addEventListener ('pointerup', up);
    kb.addEventListener ('pointercancel', up);
    $('#octDown').onclick = () => { held.forEach (noteOff); baseNote = Math.max (24, baseNote - 12); draw (); };
    $('#octUp').onclick = () => { held.forEach (noteOff); baseNote = Math.min (84, baseNote + 12); draw (); };

    const map = { a: 0, w: 1, s: 2, e: 3, d: 4, f: 5, t: 6, g: 7, y: 8, h: 9, u: 10, j: 11, k: 12, o: 13, l: 14, p: 15 };
    const typing = (e) => /^(INPUT|SELECT|TEXTAREA)$/.test (e.target.tagName) && e.target.type !== 'checkbox' && e.target.type !== 'range';
    window.addEventListener ('keydown', (e) =>
    {
        if (! node || typing (e)) return;
        if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase () === 'z') { e.preventDefault (); e.shiftKey ? redo () : undo (); return; }
        if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase () === 'y') { e.preventDefault (); redo (); return; }
        if (e.ctrlKey || e.metaKey || e.altKey) return;
        if (e.code === 'Space') { e.preventDefault (); if (! e.repeat) togglePlay (); return; }
        const k = map[e.key.toLowerCase ()];
        if (k !== undefined && ! e.repeat) noteOn (baseNote + 12 + k, 100);
    });
    window.addEventListener ('keyup', (e) =>
    {
        const k = map[e.key.toLowerCase ()];
        if (k !== undefined) noteOff (baseNote + 12 + k);
    });
    window.addEventListener ('blur', () => held.forEach (noteOff));

    $('#midiIn').onclick = async () =>
    {
        if (! navigator.requestMIDIAccess) { say ('This browser has no Web MIDI (try Chrome or Edge)'); return; }
        try
        {
            const access = await navigator.requestMIDIAccess ();
            const hook = () =>
            {
                let names = [];
                access.inputs.forEach (inp =>
                {
                    names.push (inp.name);
                    inp.onmidimessage = (m) =>
                    {
                        const [st, d1, d2] = m.data;
                        const t = st & 0xf0;
                        if (t === 0x90 || t === 0x80 || t === 0xb0 || t === 0xe0)
                        {
                            node.port.postMessage ({ fn: 'midi', args: [st, d1 || 0, d2 || 0] });
                            if (t === 0x90 && d2 > 0) keyShow (d1, true);
                            else if (t === 0x80 || t === 0x90) keyShow (d1, false);
                        }
                    };
                });
                say (names.length ? 'MIDI in: ' + names.join (', ') : 'No MIDI input found - plug one in');
                $('#midiIn').classList.toggle ('on', names.length > 0);
            };
            access.onstatechange = hook;
            hook ();
        }
        catch (err) { say ('MIDI not allowed: ' + err.message); }
    };
}

// ---- undo, saving, sharing -------------------------------------------------------------------
const history = [];
let histPos = -1, snapTimer = 0;
function snapshot ()
{
    clearTimeout (snapTimer);
    snapTimer = setTimeout (async () =>
    {
        const song = await call ('save', [], false);
        if (history[histPos] === song) return;
        history.splice (histPos + 1);
        history.push (song);
        if (history.length > 80) history.shift ();
        histPos = history.length - 1;
        store.set (SONG_KEY, song);
        updateUndo ();
    }, 250);
}
function updateUndo () { $('#undo').disabled = histPos <= 0; $('#redo').disabled = histPos >= history.length - 1; }
async function loadSong (song)
{
    const ok = await call ('load', [song], true);
    TRACKS.forEach (t => { viewK[t.s] = 0; });
    await refreshPatterns ();
    return ok;
}
async function undo () { if (histPos <= 0) return; histPos--; await loadSong (history[histPos]); updateUndo (); store.set (SONG_KEY, history[histPos]); say ('Undo'); }
async function redo () { if (histPos >= history.length - 1) return; histPos++; await loadSong (history[histPos]); updateUndo (); store.set (SONG_KEY, history[histPos]); say ('Redo'); }

// a zip with one stored (uncompressed) file
function zipOne (name, data)
{
    const bytes = data instanceof Uint8Array ? data : new Uint8Array (data);
    const nm = new TextEncoder ().encode (name);
    let crc = -1;
    for (let i = 0; i < bytes.length; ++i)
    {
        crc ^= bytes[i];
        for (let k = 0; k < 8; ++k) crc = (crc >>> 1) ^ (0xEDB88320 & -(crc & 1));
    }
    crc = (crc ^ -1) >>> 0;
    const local = new DataView (new ArrayBuffer (30)), central = new DataView (new ArrayBuffer (46)), end = new DataView (new ArrayBuffer (22));
    const put = (dv, fields) => { let o = 0; for (const [v, n] of fields) { n === 2 ? dv.setUint16 (o, v, true) : dv.setUint32 (o, v, true); o += n; } };
    put (local, [[0x04034b50, 4], [20, 2], [0x0800, 2], [0, 2], [0, 2], [0x21, 2], [crc, 4], [bytes.length, 4], [bytes.length, 4], [nm.length, 2], [0, 2]]);
    put (central, [[0x02014b50, 4], [20, 2], [20, 2], [0x0800, 2], [0, 2], [0, 2], [0x21, 2], [crc, 4], [bytes.length, 4], [bytes.length, 4],
                   [nm.length, 2], [0, 2], [0, 2], [0, 2], [0, 2], [0, 4], [0, 4]]);
    const cdOff = 30 + nm.length + bytes.length;
    put (end, [[0x06054b50, 4], [0, 2], [0, 2], [1, 2], [1, 2], [46 + nm.length, 4], [cdOff, 4], [0, 2]]);
    return new Blob ([local, nm, bytes, central, nm, end], { type: 'application/zip' });
}

async function download (data, name, type)
{
    if (claudeDownloads)
    {
        let blob = new Blob ([data], { type }), file = name;
        if (/\.(mid|wav)$/i.test (name)) { blob = zipOne (name, new Uint8Array (await blob.arrayBuffer ())); file = name + '.zip'; }
        else if (/\.chordpeggio$/i.test (name)) file = name + '.txt';
        try { await claudeDownloads.save ({ filename: file, data: blob }); say ('Saved ' + file); }
        catch (err) { say (err && err.code === 'declined' ? 'Not saved' : 'Could not save: ' + (err && err.message || err)); }
        return;
    }
    if (IN_CLAUDE) { say ('Saving files is not available in this view - open Chordpeggio Web on GitHub Pages to export'); return; }
    const a = el ('a', { href: URL.createObjectURL (new Blob ([data], { type })), download: name });
    document.body.append (a); a.click (); a.remove ();
    setTimeout (() => URL.revokeObjectURL (a.href), 10000);
}
const safeName = (n) => n.replace (/[\\/:*?"<>|]+/g, '-');

async function saveFile ()
{
    const song = await call ('save', [], false);
    download (song, safeName (await call ('file_name', [], false)) + '.chordpeggio', 'text/plain');
    say ('Saved');
}
async function openFile (e)
{
    const f = e.target.files[0];
    if (! f) return;
    const text = await f.text ();
    e.target.value = '';
    if (await loadSong (text)) { snapshot (); say ('Opened ' + f.name); }
    else say ('That is not a Chordpeggio web song');
}

async function packSong (song)
{
    if (! window.CompressionStream) return null;
    const cs = new Blob ([song]).stream ().pipeThrough (new CompressionStream ('deflate-raw'));
    const buf = new Uint8Array (await new Response (cs).arrayBuffer ());
    let bin = '';
    for (let i = 0; i < buf.length; ++i) bin += String.fromCharCode (buf[i]);
    return btoa (bin).replace (/\+/g, '-').replace (/\//g, '_').replace (/=+$/, '');
}
async function unpackSong (b64)
{
    const bin = atob (b64.replace (/-/g, '+').replace (/_/g, '/'));
    const buf = Uint8Array.from (bin, c => c.charCodeAt (0));
    const ds = new Blob ([buf]).stream ().pipeThrough (new DecompressionStream ('deflate-raw'));
    return await new Response (ds).text ();
}
async function shareLink ()
{
    const packed = await packSong (await call ('save', [], false));
    if (! packed) { say ('This browser cannot make share links'); return; }
    const url = location.href.split ('#')[0] + '#song=' + packed;
    try { await navigator.clipboard.writeText (url); say ('Link copied (' + url.length + ' characters): it opens this song'); }
    catch (e)
    {
        const box = el ('input', { type: 'text', value: url, style: 'width:100%' });
        $('#msg').replaceChildren (box);
        box.select ();
    }
}

// ---- exports (in a Worker, so playback keeps running) ----------------------------------------
async function exportSong (kind)
{
    const song = await call ('save', [], false);
    const needSf = kind === 'wav' && sfBuffer && state.sections.some (x => x.usesSf);
    say (kind === 'wav' ? 'Rendering the WAV…' : 'Writing the MIDI file…');
    document.body.classList.add ('busy');
    const w = new Worker ('engine.js');
    w.onmessage = (e) =>
    {
        document.body.classList.remove ('busy');
        w.terminate ();
        if (! e.data.ok) { say (e.data.error); return; }
        const name = safeName (e.data.name) + (kind === 'wav' ? '.wav' : '.mid');
        download (e.data.bytes, name, kind === 'wav' ? 'audio/wav' : 'audio/midi');
        say ('Exported ' + name);
    };
    w.onerror = (e) => { document.body.classList.remove ('busy'); say ('Export failed: ' + (e.message || 'error')); };
    const job = { song, kind, section: -1, soundfont: needSf ? sfBuffer.slice (0) : null };
    w.postMessage (job, needSf ? [job.soundfont] : []);
}

// ---- SoundFont -------------------------------------------------------------------------------
async function loadSoundFont ()
{
    const st = $('#sfStatus');
    try
    {
        let buf = null;
        let cache = null;
        try { cache = window.caches ? await caches.open ('chordpeggio-sf2') : null; } catch (e) { cache = null; }
        if (cache) { try { const hit = await cache.match (SF_REMOTE); if (hit) buf = await hit.arrayBuffer (); } catch (e) {} }
        if (! buf)
        {
            let res = null, lastErr = null;
            for (const u of SF_URLS)
            {
                try { res = await fetch (u); if (res.ok) break; lastErr = new Error ('HTTP ' + res.status); res = null; }
                catch (e) { lastErr = e; res = null; }
            }
            if (! res) throw lastErr || new Error ('no SoundFont');
            const total = +res.headers.get ('content-length') || SF_SIZE;
            const reader = res.body.getReader ();
            const chunks = [];
            let got = 0;
            for (;;)
            {
                const { done, value } = await reader.read ();
                if (done) break;
                chunks.push (value); got += value.length;
                st.textContent = 'SoundFont: loading ' + Math.round (got / total * 100) + '%';
            }
            const all = new Uint8Array (got);
            let o = 0;
            for (const c of chunks) { all.set (c, o); o += c.length; }
            buf = all.buffer;
            if (cache) cache.put (SF_REMOTE, new Response (buf.slice (0), { headers: { 'content-type': 'application/octet-stream' } })).catch (() => {});
        }
        st.textContent = 'SoundFont: starting…';
        sfBuffer = buf;
        const copy = buf.slice (0);
        const r = await new Promise ((resolve) =>
        {
            const id = nextId++;
            pending.set (id, { resolve, reject: resolve });
            node.port.postMessage ({ id, fn: 'soundfont', buf: copy, name: 'GeneralUser-GS.sf2', withState: true }, [copy]);
        });
        const res = JSON.parse (r);
        st.textContent = res.ok ? 'SoundFont: GeneralUser GS (' + res.presets.length + ' instruments)' : 'SoundFont: ' + res.error;
        st.title = 'Real instruments: GeneralUser GS by S. Christian Collins';
    }
    catch (err)
    {
        st.textContent = IN_CLAUDE ? 'SoundFont: not in this copy (built-in synth plays everything; the GitHub Pages copy has real instruments)'
                                   : 'SoundFont: not loaded (built-in synth plays everything)';
        st.title = String (err);
    }
}

// ---- start -----------------------------------------------------------------------------------
async function start ()
{
    const btn = $('#startBtn');
    btn.disabled = true;
    btn.textContent = 'Loading…';
    try
    {
        ctx = new (window.AudioContext || window.webkitAudioContext) ({ latencyHint: 'balanced' });
        await ctx.audioWorklet.addModule ('engine.js');
        node = new AudioWorkletNode (ctx, 'chordpeggio', { numberOfInputs: 0, numberOfOutputs: 1, outputChannelCount: [2] });
        node.connect (ctx.destination);
        const ready = new Promise ((resolve, reject) =>
        {
            node.port.onmessage = (e) =>
            {
                if (e.data.type === 'ready') resolve (e.data);
                else if (e.data.type === 'error') reject (new Error (e.data.error));
            };
        });
        const r = await ready;
        node.port.onmessage = onEngineMessage;
        info = JSON.parse (r.info);
        info.params.forEach ((p, i) => { pidx[p.id] = i; });
        if (ctx.state !== 'running') await ctx.resume ();

        buildTop ();
        const tr = $('#tracks');
        TRACKS.forEach (t => tr.append (buildCard (t)));
        buildGlobal ();
        buildKeyboard ();
        await refreshState ();

        // the song from a share link, else the last session, else a showcase preset
        let song = null;
        const m = location.hash.match (/song=([A-Za-z0-9_-]+)/);
        if (m) { try { song = await unpackSong (m[1]); } catch (e) { say ('That link could not be opened'); } }
        if (! song) song = store.get (SONG_KEY);
        if (song && await loadSong (song)) say (m ? 'Opened the shared song' : 'Welcome back: your last song');
        else
        {
            const i = info.presets.indexOf (FIRST_PRESET);
            await buildTop.choose (i >= 0 ? i : 0);
            say ('Press PLAY (or hold a key) to hear it. Try ROLL ALL with a style, or pick a preset.');
        }
        await refreshPatterns ();
        snapshot ();
        $('#start').remove ();
        window.addEventListener ('resize', () => TRACKS.forEach (t => drawGrid (t.s)));
        loadSoundFont ();
    }
    catch (err)
    {
        btn.disabled = false;
        btn.textContent = 'Start';
        $('#startNote').textContent = 'Could not start: ' + err.message + '. This needs a recent Chrome, Edge, Firefox or Safari.';
        console.error (err);
    }
}

$('#startBtn').addEventListener ('click', start);
