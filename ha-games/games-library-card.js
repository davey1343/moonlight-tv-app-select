// Games library card for the Main Dash "Games" page.
// Reads sensor.beast_games (sent by steam-games-to-ha.ps1 on BEAST).
// Installed games: tap to play (script.pc_play_game). Not installed: greyed out, tap to install (script.pc_install_game).
// Config: hidden: [game names] (Edit button hides/shows games, saved to the dashboard), covers: {game name: image url}.
// Controllers: each game's controller type lives in Vibepollo (app field "gamepad"); set here with the Controllers
// button or on first launch (script.game_set_controller), or on the TV (Options on a tile). Badge = its own type.
// Controller outline icons (original line drawings, same as the Moonlight TV app's badges)
const GLC_PAD_ICONS = {
  ds5: 'data:image/png;base64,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',
  ds4: 'data:image/png;base64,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',
  xbox: 'data:image/png;base64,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',
  xbox_one: 'data:image/png;base64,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',
  switch: 'data:image/png;base64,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',
};
const GLC_PADS = [['ds5', 'DualSense'], ['ds4', 'DualShock 4'], ['xbox', 'Xbox Series'], ['xbox_one', 'Xbox One'], ['switch', 'Switch Pro']];

class GamesLibraryCard extends HTMLElement {
  setConfig(config) {
    this._config = Object.assign({
      title: 'Games',
      entity: 'sensor.beast_games',
      play_script: 'script.pc_play_game',
      install_script: 'script.pc_install_game',
      stop_script: 'script.gaming_stop',
      end_stream_script: 'script.gaming_end_stream',
      refresh_entity: 'button.beast_refresh_game_list',
      dashboard: 'main-dash',
      view: 'games',
      hidden: [],
      covers: {},
      controller_script: 'script.game_set_controller',
      default_controller: 'Xbox Series',
    }, config || {});
    this._padSet = {};   // controller types just chosen here, shown until BEAST resends the list
    this._hidden = new Set((this._config.hidden || []).map(String));
    this._edit = !!window.__glcEdit;   // survives the dashboard reload that saving the hidden list causes
    this._q = '';
    this._sort = this._load('sort', 'recent'); if (this._sort !== 'az') this._sort = 'recent';
    this._show = this._load('show', 'all');          // all | installed | not
    this._stores = this._load('stores', ['steam', 'epic', 'xbox']);
    this._busy = null;
    this._sig = '';
  }

  _load(k, d) { try { const v = localStorage.getItem('glc_' + k); return v ? JSON.parse(v) : d; } catch (e) { return d; } }
  _save(k, v) { try { localStorage.setItem('glc_' + k, JSON.stringify(v)); } catch (e) { /* ignore */ } }

  set hass(hass) {
    this._hass = hass;
    if (!this.shadowRoot) this._build();
    const c = this._config;
    const st = (e) => hass.states[e] && hass.states[e].state;
    const g = hass.states[c.entity];
    const updated = g && g.attributes.updated;
    const sig = [updated, st('input_boolean.moonlight_streaming'), st('input_number.moonlight_latency'),
      st('input_number.moonlight_fps'), st('input_text.moonlight_app'), st(c.play_script), st(c.install_script),
      st('script.pc_gaming_on_tv')].join('|');
    if (sig === this._sig) return;
    const listChanged = !this._sig || updated !== this._lastUpdated;
    this._sig = sig;
    this._lastUpdated = updated;
    this._renderStatus();
    if (listChanged) this._renderGrid();
  }

  getCardSize() { return 12; }

  _build() {
    const root = this.attachShadow({ mode: 'open' });
    root.innerHTML = `
    <style>
      :host{display:block}
      .wrap{max-width:1300px;margin:0 auto;padding:16px}
      .bar{display:flex;align-items:center;gap:10px;margin-bottom:10px;flex-wrap:wrap}
      .tt{font-size:20px;font-weight:800;flex:1;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
      .tt.nt{order:99;flex:1 1 100%;font-size:12px;font-weight:500}
      .bar input[type=search]{flex:1 1 100%;min-width:0;box-sizing:border-box}
      .bar .btn{flex:1 1 0;text-align:center}
      .tt.nt .cnt{margin-left:0}
      .cnt{font-size:12px;opacity:.6;font-weight:500;margin-left:6px}
      input{padding:9px 13px;border-radius:12px;border:1px solid rgba(255,255,255,.12);background:rgba(255,255,255,.06);color:var(--primary-text-color);font-size:14px;outline:none;width:220px;max-width:100%}
      .btn{padding:8px 12px;border-radius:12px;background:rgba(255,255,255,.08);cursor:pointer;font-size:13px;font-weight:600;user-select:none;white-space:nowrap}
      .btn:active{transform:scale(.97)}
      .filters{display:flex;gap:8px;flex-wrap:wrap;margin-bottom:14px;align-items:center}
      .chip{padding:6px 11px;border-radius:999px;background:rgba(255,255,255,.06);border:1px solid rgba(255,255,255,.08);cursor:pointer;font-size:12px;font-weight:600;user-select:none;opacity:.65}
      .chip.on{background:rgba(255,255,255,.16);border-color:rgba(255,255,255,.22);opacity:1}
      .sep{width:1px;height:20px;background:rgba(255,255,255,.12);margin:0 4px}
      .status{display:none;align-items:center;gap:12px;padding:10px 14px;margin-bottom:14px;border-radius:14px;background:rgba(76,175,80,.12);border:1px solid rgba(76,175,80,.25);font-size:14px}
      .status.show{display:flex}
      .status.starting{background:rgba(255,255,255,.06);border-color:rgba(255,255,255,.1)}
      .status .msg{flex:1;min-width:0;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
      .grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(130px,1fr));gap:16px}
      .it{cursor:pointer;min-width:0}
      .it:active .ps{transform:scale(.97)}
      .it.busy .ps{outline:2px solid rgba(76,175,80,.7)}
      .ps{aspect-ratio:2/3;border-radius:12px;overflow:hidden;background:rgba(255,255,255,.06);box-shadow:0 6px 18px rgba(0,0,0,.35);transition:transform .15s;position:relative}
      .ps img{position:absolute;inset:0;z-index:1;width:100%;height:100%;object-fit:cover;display:block}
      .ps img.land{object-fit:contain;z-index:2}
      .ps .bgb{position:absolute;inset:-12px;z-index:1;background-size:cover;background-position:center;filter:blur(14px) brightness(.45);transform:scale(1.1)}
      .it.ni .ps .bgb{filter:blur(14px) grayscale(1) brightness(.3)}
      .it.ni .ps img{filter:grayscale(1) brightness(.55)}
      .it.ni .ph{filter:grayscale(1);opacity:.5}
      .it.hid .ps{opacity:.35}
      .it .eh{display:none;position:absolute;z-index:4;top:6px;right:6px;padding:4px 9px;border-radius:999px;font-size:11px;font-weight:700;background:rgba(0,0,0,.7);border:1px solid rgba(255,255,255,.25);color:#ddd;cursor:pointer}
      .editing .it .eh{display:block}
      .editing .it.hid .eh{background:rgba(76,175,80,.55)}
      .btn.edit.on{background:rgba(255,255,255,.18)}
      .it.ni .nm{opacity:.55}
      .ph{position:absolute;inset:0;display:grid;place-items:center;padding:12px;text-align:center;font-weight:800;font-size:15px;line-height:1.2;
          background:linear-gradient(160deg,rgba(90,110,255,.25),rgba(0,190,170,.12) 60%,rgba(255,160,0,.12));}
      .tag{z-index:2;position:absolute;left:6px;top:6px;font-size:10px;font-weight:700;padding:2px 6px;border-radius:6px;background:rgba(0,0,0,.6);opacity:.9;letter-spacing:.02em}
      .dl{z-index:2;position:absolute;inset:auto 0 0 0;padding:6px;text-align:center;font-size:11px;font-weight:700;background:linear-gradient(transparent,rgba(0,0,0,.75))}
      .nm{font-size:13px;font-weight:600;margin-top:7px;line-height:1.25;display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden}
      .sub{font-size:11px;opacity:.55;margin-top:2px}
      .empty{opacity:.6;padding:40px 0;text-align:center;line-height:1.6}
      .it{-webkit-touch-callout:none;user-select:none;-webkit-user-select:none}
      .it img{-webkit-user-drag:none;pointer-events:none}
      .hold{z-index:3;position:absolute;inset:auto 0 0 0;height:0;background:rgba(76,175,80,.35);pointer-events:none}
      .it.holding .hold{height:100%;transition:height var(--hold,700ms) linear}
      .it.ni.holding .hold{background:rgba(120,160,255,.35)}
      .toast{position:fixed;left:50%;bottom:24px;transform:translateX(-50%);z-index:30;background:#1d2024;color:#c9ccd1;padding:9px 16px;border-radius:12px;font-size:13px;font-weight:600;opacity:0;transition:opacity .2s;pointer-events:none}
      .toast.show{opacity:1}
      .sd{display:none;position:fixed;inset:0;z-index:25;background:rgba(0,0,0,.6);align-items:center;justify-content:center;padding:16px}
      .sd.open{display:flex}
      .sd .box{background:#16181c;border:1px solid #23262c;border-radius:18px;padding:18px;width:100%;max-width:380px;display:flex;flex-direction:column;gap:12px}
      .sd .t{font-size:17px;font-weight:800}
      .sd .hb{position:relative;overflow:hidden;border-radius:14px;padding:14px 16px;background:#1f2227;cursor:pointer;user-select:none;-webkit-user-select:none;touch-action:none;-webkit-touch-callout:none}
      .sd .hb b{display:block;font-size:15px;position:relative;z-index:1}
      .sd .hb span{display:block;font-size:12px;opacity:.6;margin-top:3px;position:relative;z-index:1}
      .sd .hb::before{content:'';position:absolute;inset:0 auto 0 0;width:0;background:rgba(255,255,255,.12)}
      .sd .hb.off::before{background:rgba(229,115,115,.35)}
      .sd .hb.holding::before{width:100%;transition:width var(--hold,1200ms) linear}
      .sd .cancel{text-align:center;padding:8px;opacity:.6;cursor:pointer;font-size:13px}
      .tp{display:none;position:fixed;inset:0;z-index:20;background:#0b0c0e;flex-direction:column;padding:10px;gap:10px;box-sizing:border-box;
          padding-top:max(10px,env(safe-area-inset-top));padding-bottom:max(10px,env(safe-area-inset-bottom))}
      .tp.open{display:flex}
      .tp .row{display:flex;gap:8px;align-items:center;flex-wrap:wrap}
      .tp .btn{background:#1a1c20;color:#c9ccd1}
      .tp .dot{width:9px;height:9px;border-radius:50%;background:#7a5b2a;flex:none}
      .tp .dot.ok{background:#3f7d4a}
      .tp .st{flex:1;min-width:0;font-size:12px;color:#8a8d93;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
      .tp .area{flex:1;border-radius:16px;background:#121418;border:1px solid #1f2227;touch-action:none;position:relative;user-select:none;-webkit-user-select:none}
      .tp .hint{position:absolute;inset:auto 0 14px 0;text-align:center;font-size:12px;color:#4b4f56;pointer-events:none;line-height:1.5}
      .tp .mb{display:grid;grid-template-columns:1fr 1fr;gap:8px;height:64px}
      .tp .mb div{border-radius:14px;background:#16181c;border:1px solid #1f2227;display:grid;place-items:center;color:#8a8d93;font-size:13px;font-weight:600;touch-action:none;user-select:none;-webkit-user-select:none}
      .tp .mb div.down{background:#23262c}
      .tp .kb{position:absolute;opacity:0;width:1px;height:1px;left:-100px;pointer-events:none}
      .pb{z-index:3;position:absolute;right:6px;bottom:6px;padding:4px 6px;border-radius:8px;background:rgba(0,0,0,.55);line-height:0}
      .pb img{position:static;width:30px;height:20px;opacity:.75;object-fit:contain}
      .cp,.fl{display:none;position:fixed;inset:0;z-index:26;background:rgba(0,0,0,.7);align-items:center;justify-content:center;padding:16px}
      .cp.open,.fl.open{display:flex}
      .cp .box,.fl .box{background:#16181c;border:1px solid #23262c;border-radius:18px;padding:18px;width:100%;max-width:560px;max-height:85vh;display:flex;flex-direction:column;gap:12px;box-sizing:border-box}
      .cp .t,.fl .t{font-size:17px;font-weight:800}
      .cp .sub2,.fl .sub2{font-size:12px;opacity:.6;margin-top:-6px}
      .cp .list{overflow:auto;display:flex;flex-direction:column;gap:8px}
      .cp .row{display:flex;align-items:center;gap:12px;padding:8px;border-radius:12px;background:#1b1e22}
      .cp .row img.cv{width:44px;height:62px;object-fit:cover;border-radius:6px;flex:none;background:#23262c}
      .cp .row .rn{flex:1;min-width:0;font-size:14px;font-weight:600;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
      .cp .row img.ic{width:33px;height:22px;opacity:.6;flex:none}
      .cp select{flex:none;padding:8px 10px;border-radius:10px;border:1px solid rgba(255,255,255,.12);background:#23262c;color:#d6d8dc;font-size:13px}
      .fl .hdr{display:flex;gap:14px;align-items:center}
      .fl .hdr img{width:70px;height:100px;object-fit:cover;border-radius:8px;flex:none;background:#23262c}
      .fl .opts{display:grid;grid-template-columns:1fr 1fr;gap:8px}
      .fl .opt{display:flex;align-items:center;gap:10px;padding:12px;border-radius:12px;background:#1f2227;cursor:pointer;font-size:14px;font-weight:600;user-select:none}
      .fl .opt:active{transform:scale(.97)}
      .fl .opt img{width:36px;height:24px;opacity:.75}
      .cp .cancel,.fl .cancel{text-align:center;padding:8px;opacity:.6;cursor:pointer;font-size:13px}
    </style>
    <div class="wrap">
      <div class="bar">
        <div class="tt${this._config.title ? '' : ' nt'}">${this._esc(this._config.title || '')}<span class="cnt"></span></div>
        <input type="search" placeholder="Search games" />
        <div class="btn sort"></div>
        <div class="btn edit" title="Hide or show games">Edit</div>
        <div class="btn pads" title="Choose the controller type for each game">Controllers</div>
        <div class="btn refresh" title="Ask BEAST to resend its game list">Refresh</div>
        <div class="btn padbtn" title="Use this screen as a touchpad for BEAST">Touchpad</div>
      </div>
      <div class="filters">
        <div class="chip show" data-v="all">All</div>
        <div class="chip show" data-v="installed">Installed</div>
        <div class="chip show" data-v="not">Not installed</div>
        <div class="sep"></div>
        <div class="chip store" data-v="steam">Steam</div>
        <div class="chip store" data-v="epic">Epic</div>
        <div class="chip store" data-v="xbox">Xbox</div>
      </div>
      <div class="status"><div class="msg"></div><div class="btn stop">Stop gaming</div></div>
      <div class="grid"></div>
    </div>
    <div class="sd">
      <div class="box">
        <div class="t">Stop gaming</div>
        <div class="hb end"><b>End stream</b><span>Hold — closes Moonlight. The PC and TV stay on.</span></div>
        <div class="hb off"><b>Shut down PC</b><span>Hold — ends the stream, turns the TV off and shuts BEAST down.</span></div>
        <div class="cancel">Cancel</div>
      </div>
    </div>
    <div class="cp">
      <div class="box">
        <div class="t">Controllers</div>
        <div class="sub2">The controller Vibepollo pretends to be for each game. Saved on BEAST, so the TV uses it however the game starts.</div>
        <div class="list"></div>
        <div class="cancel">Close</div>
      </div>
    </div>
    <div class="fl">
      <div class="box">
        <div class="hdr"><img alt=""><div><div class="t"></div><div class="sub2">First launch — which controller should it use? You can change it later under Controllers, or with Options on the TV.</div></div></div>
        <div class="opts"></div>
        <div class="cancel">Skip — use the default</div>
      </div>
    </div>
    <div class="toast"></div>
    <div class="tp">
      <div class="row">
        <div class="btn close">✕ Close</div>
        <div class="dot"></div><div class="st">Connecting…</div>
        <div class="btn key" data-k="esc">Esc</div>
        <div class="btn key" data-k="enter">Enter</div>
        <div class="btn key" data-k="back">⌫</div>
        <div class="btn key" data-k="alt+tab">Alt+Tab</div>
        <div class="btn key" data-k="win">Win</div>
        <div class="btn kbd">⌨ Keyboard</div>
      </div>
      <div class="area"><div class="hint">Drag to move · tap to click · two-finger tap to right-click · two fingers to scroll</div></div>
      <div class="mb"><div data-b="l">Left</div><div data-b="r">Right</div></div>
      <input class="kb" autocomplete="off" autocorrect="off" autocapitalize="off" spellcheck="false" />
    </div>`;
    const input = root.querySelector('input');
    input.addEventListener('input', () => { this._q = input.value; this._renderGrid(); });
    const sortBtn = root.querySelector('.sort');
    const sortLabel = () => { sortBtn.textContent = { recent: 'Recent', az: 'A–Z' }[this._sort] || 'Recent'; };
    sortLabel();
    sortBtn.addEventListener('click', () => {
      this._sort = { recent: 'az', az: 'recent' }[this._sort] || 'recent'; this._save('sort', this._sort); sortLabel(); this._renderGrid();
    });
    root.querySelectorAll('.chip.show').forEach(ch => ch.addEventListener('click', () => {
      this._show = ch.dataset.v; this._save('show', this._show); this._renderChips(); this._renderGrid();
    }));
    root.querySelectorAll('.chip.store').forEach(ch => ch.addEventListener('click', () => {
      const v = ch.dataset.v;
      const set = new Set(this._stores);
      if (set.has(v) && set.size > 1) set.delete(v); else set.add(v);
      this._stores = [...set]; this._save('stores', this._stores); this._renderChips(); this._renderGrid();
    }));
    this._renderChips();
    root.querySelector('.refresh').addEventListener('click', () => this._refresh());
    const editBtn = root.querySelector('.edit');
    const applyEdit = () => {
      editBtn.classList.toggle('on', this._edit);
      editBtn.textContent = this._edit ? 'Done' : 'Edit';
      root.querySelector('.wrap').classList.toggle('editing', this._edit);
    };
    applyEdit();
    editBtn.addEventListener('click', () => {
      this._edit = window.__glcEdit = !this._edit;
      applyEdit();
      if (this._edit) this._toast('Tap Hide / Show on a game');
      this._renderGrid();
    });
    const sd = root.querySelector('.sd');
    root.querySelector('.stop').addEventListener('click', () => sd.classList.add('open'));
    sd.querySelector('.cancel').addEventListener('click', () => sd.classList.remove('open'));
    sd.addEventListener('click', (e) => { if (e.target === sd) sd.classList.remove('open'); });
    this._holdify(sd.querySelector('.hb.end'), 1200, () => { sd.classList.remove('open'); this._script(this._config.end_stream_script, {}); this._toast('Ending the stream'); });
    this._holdify(sd.querySelector('.hb.off'), 1200, () => { sd.classList.remove('open'); this._script(this._config.stop_script, {}); this._toast('Shutting down BEAST'); });
    this._setupPad(root);
    this._setupControllers(root);
    // Games: press and hold a cover to play (or install); a quick tap just shows a hint
    const grid = root.querySelector('.grid');
    let hold = null;
    const cancelHold = () => { if (hold) { clearTimeout(hold.timer); hold.it.classList.remove('holding'); hold = null; } };
    grid.addEventListener('contextmenu', (e) => { if (e.target.closest('.it')) e.preventDefault(); });
    grid.addEventListener('click', (e) => {
      const eh = e.target.closest('.eh');
      if (!eh || !this._edit) return;
      const g = this._games()[Number(eh.closest('.it').dataset.i)];
      if (g) this._toggleHidden(g);
    });
    grid.addEventListener('pointerdown', (e) => {
      const it = e.target.closest('.it');
      if (!it || (e.pointerType === 'mouse' && e.button !== 0)) return;
      if (this._edit) return;
      cancelHold();
      const g = this._games()[Number(it.dataset.i)];
      if (!g) return;
      it.style.setProperty('--hold', '700ms');
      it.classList.add('holding');
      hold = { it, x: e.clientX, y: e.clientY, at: e.timeStamp, done: false,
               timer: setTimeout(() => { hold.done = true; it.classList.remove('holding'); if (navigator.vibrate) navigator.vibrate(30); this._tap(g); }, 700) };
    });
    grid.addEventListener('pointermove', (e) => { if (hold && Math.hypot(e.clientX - hold.x, e.clientY - hold.y) > 10) cancelHold(); });
    grid.addEventListener('pointerup', () => {
      if (this._edit) return;
      if (hold && !hold.done) {
        const it = hold.it, g = this._games()[Number(it.dataset.i)];
        this._toast(g && !this._isInstalled(g) ? 'Hold to install' : 'Hold to play');
      }
      cancelHold();
    });
    grid.addEventListener('pointercancel', cancelHold);
    grid.addEventListener('pointerleave', cancelHold);
  }

  // ---------- Touchpad for BEAST (talks straight to beast-touchpad.ps1 on the PC) ----------
  _setupPad(root) {
    const tp = root.querySelector('.tp'), area = tp.querySelector('.area'), kb = tp.querySelector('.kb');
    const padBtn = root.querySelector('.padbtn');
    if (!this._config.touchpad_key) { padBtn.style.display = 'none'; return; }
    padBtn.addEventListener('click', () => this._padOpen(true));
    tp.querySelector('.close').addEventListener('click', () => this._padOpen(false));
    tp.querySelectorAll('.key').forEach(b => b.addEventListener('click', () => this._padSend('k ' + b.dataset.k)));
    tp.querySelector('.kbd').addEventListener('click', () => { kb.value = ''; kb.focus(); });
    kb.addEventListener('keydown', (e) => {
      const map = { Enter: 'enter', Backspace: 'back', Escape: 'esc', Tab: 'tab', ArrowUp: 'up', ArrowDown: 'down', ArrowLeft: 'left', ArrowRight: 'right' };
      if (map[e.key]) { e.preventDefault(); this._padSend('k ' + map[e.key]); }
    });
    kb.addEventListener('input', (e) => {
      if (e.inputType === 'deleteContentBackward') this._padSend('k back');
      else if (e.data) this._padSend('t ' + e.data);
      else if (kb.value) this._padSend('t ' + kb.value);
      kb.value = '';
    });

    // Mouse buttons: press and hold Left with one finger while moving with another to drag
    tp.querySelectorAll('.mb div').forEach(b => {
      b.addEventListener('pointerdown', (e) => { e.preventDefault(); b.classList.add('down'); this._padSend('bd ' + b.dataset.b); });
      const up = () => { if (b.classList.contains('down')) { b.classList.remove('down'); this._padSend('bu ' + b.dataset.b); } };
      b.addEventListener('pointerup', up); b.addEventListener('pointercancel', up); b.addEventListener('pointerleave', up);
    });

    // Pad gestures
    const pts = new Map();
    let acc = { x: 0, y: 0, w: 0 }, raf = 0, gesture = null;
    const sens = Number(this._config.touchpad_speed || 1.6);
    const flush = () => {
      raf = 0;
      const dx = Math.trunc(acc.x), dy = Math.trunc(acc.y), w = Math.trunc(acc.w);
      let msg = [];
      if (dx || dy) { msg.push(`m ${dx} ${dy}`); acc.x -= dx; acc.y -= dy; }
      if (w) { msg.push(`w ${w}`); acc.w -= w; }
      if (msg.length) this._padSend(msg.join('\n'));
    };
    const queue = () => { if (!raf) raf = requestAnimationFrame(flush); };
    area.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      area.setPointerCapture(e.pointerId);
      pts.set(e.pointerId, { x: e.clientX, y: e.clientY, t: e.timeStamp });
      if (pts.size === 1) gesture = { start: e.timeStamp, moved: 0, max: 1 };
      else if (gesture) gesture.max = Math.max(gesture.max, pts.size);
    });
    area.addEventListener('pointermove', (e) => {
      const p = pts.get(e.pointerId);
      if (!p) return;
      const dx = e.clientX - p.x, dy = e.clientY - p.y, dt = Math.max(1, e.timeStamp - p.t);
      p.x = e.clientX; p.y = e.clientY; p.t = e.timeStamp;
      if (gesture) gesture.moved += Math.abs(dx) + Math.abs(dy);
      if (pts.size === 1) {
        const speed = Math.hypot(dx, dy) / dt;                 // px per ms
        const f = sens * (1 + Math.min(speed, 2.5) * 0.9);      // light acceleration
        acc.x += dx * f; acc.y += dy * f;
      } else if (pts.size === 2) {
        acc.w += -dy * 2.5;                                      // two fingers: scroll (half per finger)
      }
      queue();
    });
    const end = (e) => {
      if (!pts.has(e.pointerId)) return;
      pts.delete(e.pointerId);
      if (pts.size === 0 && gesture) {
        const quick = e.timeStamp - gesture.start < 250 && gesture.moved < 12;
        if (quick) this._padSend(gesture.max >= 2 ? 'c r' : 'c l');
        gesture = null;
      }
    };
    area.addEventListener('pointerup', end);
    area.addEventListener('pointercancel', end);
  }

  _padOpen(open) {
    const tp = this.shadowRoot.querySelector('.tp');
    tp.classList.toggle('open', open);
    if (open) this._padConnect();
    else { this._padWanted = false; clearTimeout(this._padRetry); if (this._ws) { try { this._ws.close(); } catch (e) {} this._ws = null; } }
  }

  _padStatus(text, ok) {
    const tp = this.shadowRoot.querySelector('.tp');
    tp.querySelector('.st').textContent = text;
    tp.querySelector('.dot').classList.toggle('ok', !!ok);
  }

  async _padConnect() {
    this._padWanted = true;
    if ((this._ws && this._ws.readyState <= 1) || this._padConnecting) return;
    this._padStatus('Connecting to BEAST…');
    let url;
    if (this._config.touchpad_relay !== false) {
      // Through Home Assistant (custom_components/beastpad): works on the app's secure/Tailscale address too
      this._padConnecting = true;
      try {
        const signed = await this._hass.callWS({ type: 'auth/sign_path', path: '/api/beastpad', expires: 60 });
        url = (location.protocol === 'https:' ? 'wss://' : 'ws://') + location.host + signed.path;
      } catch (e) {
        this._padStatus('Touchpad relay not available in Home Assistant: ' + (e.message || e));
        return;
      } finally {
        this._padConnecting = false;
      }
      if (!this._padWanted) return;
    } else {
      if (location.protocol === 'https:') {
        this._padStatus('The touchpad only works on home Wi-Fi: open Home Assistant at http://192.168.1.133:8123');
        return;
      }
      url = (this._config.touchpad_url || 'ws://192.168.1.105:9876/') + '?k=' + encodeURIComponent(this._config.touchpad_key);
    }
    let ws;
    try { ws = new WebSocket(url); } catch (e) { this._padStatus('Couldn\'t connect: ' + e.message); return; }
    this._ws = ws;
    ws.onopen = () => {
      this._padFails = 0;
      this._padStatus('Connected to BEAST', true);
      clearInterval(this._padPing);
      this._padPing = setInterval(() => { if (ws.readyState === 1) ws.send('p'); }, 20000);
    };
    ws.onclose = () => {
      clearInterval(this._padPing);
      if (this._ws === ws) this._ws = null;
      if (!this._padWanted) return;
      this._padFails = (this._padFails || 0) + 1;
      const pcOn = !['unavailable', 'unknown', undefined].includes(this._hass && this._hass.states['sensor.beast_cpuload'] && this._hass.states['sensor.beast_cpuload'].state);
      if (!pcOn) this._padStatus('BEAST is off');
      else if (this._padFails === 2) {
        // Listener not running yet: the game-list refresh on BEAST starts it
        this._padStatus('Starting the touchpad on BEAST…');
        this._refresh();
      } else this._padStatus(this._padFails > 6 ? 'Can\'t reach BEAST (check its firewall allowed PowerShell on private networks)' : 'Reconnecting…');
      this._padRetry = setTimeout(() => this._padConnect(), this._padFails > 2 ? 5000 : 1500);
    };
  }

  _padSend(msg) {
    if (this._ws && this._ws.readyState === 1) this._ws.send(msg);
  }

  // Press-and-hold button: fill animates while held, action runs when it completes
  _holdify(el, ms, done) {
    let t = null;
    el.style.setProperty('--hold', ms + 'ms');
    const stop = () => { clearTimeout(t); t = null; el.classList.remove('holding'); };
    el.addEventListener('contextmenu', (e) => e.preventDefault());
    el.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      stop(); el.classList.add('holding');
      t = setTimeout(() => { stop(); if (navigator.vibrate) navigator.vibrate(40); done(); }, ms);
    });
    el.addEventListener('pointerup', () => { if (t) this._toast('Keep holding to confirm'); stop(); });
    el.addEventListener('pointerleave', stop);
    el.addEventListener('pointercancel', stop);
  }

  _toast(msg) {
    const el = this.shadowRoot.querySelector('.toast');
    el.textContent = msg; el.classList.add('show');
    clearTimeout(this._toastT); this._toastT = setTimeout(() => el.classList.remove('show'), 1800);
  }

  _renderChips() {
    const root = this.shadowRoot;
    root.querySelectorAll('.chip.show').forEach(ch => ch.classList.toggle('on', ch.dataset.v === this._show));
    root.querySelectorAll('.chip.store').forEach(ch => ch.classList.toggle('on', this._stores.includes(ch.dataset.v)));
  }

  _games() {
    const g = this._hass && this._hass.states[this._config.entity];
    if (!g) return [];
    const a = g.attributes;
    return [a.games, a.games2, a.games3, a.games4].filter(Array.isArray).flat();
  }

  _isInstalled(g) { return g.installed !== false; }
  _store(g) { return g.store || (g.src === 'shortcut' ? 'steam' : (g.src || 'steam')); }

  _renderStatus() {
    const root = this.shadowRoot; if (!root) return;
    const st = (e) => this._hass.states[e] && this._hass.states[e].state;
    const box = root.querySelector('.status'), msg = root.querySelector('.msg');
    const streaming = st('input_boolean.moonlight_streaming') === 'on';
    const starting = st(this._config.play_script) === 'on' || st('script.pc_gaming_on_tv') === 'on';
    const installing = st(this._config.install_script) === 'on';
    box.classList.toggle('show', streaming || starting || installing);
    box.classList.toggle('starting', !streaming);
    root.querySelector('.stop').style.display = installing && !streaming ? 'none' : '';
    if (streaming) {
      const lat = Math.round(Number(st('input_number.moonlight_latency') || 0));
      const fps = Math.round(Number(st('input_number.moonlight_fps') || 0));
      const app = this._busy ? this._busy.name : (st('input_text.moonlight_app') || 'Moonlight');
      msg.textContent = `Streaming ${app}` + (fps > 0 ? `  ·  ~${lat} ms  ·  ${fps} fps` : '');
    } else if (installing) {
      msg.textContent = `Opening the install for ${this._busy ? this._busy.name : 'the game'} on BEAST…`;
    } else if (starting) {
      msg.textContent = `Starting ${this._busy ? this._busy.name : 'gaming'}… waking BEAST and the TV`;
    }
    const all = this._games();
    const inst = all.filter(g => this._isInstalled(g)).length;
    const hid = all.filter(g => this._hidden.has(String(g.name))).length;
    root.querySelector('.cnt').textContent = all.length ? `${inst} installed · ${all.length} total` + (hid ? ` · ${hid} hidden` : '') : '';
  }

  _renderGrid() {
    const root = this.shadowRoot; if (!root || !this._hass) return;
    const grid = root.querySelector('.grid');
    const all = this._games();
    if (!this._hass.states[this._config.entity] || !all.length) {
      grid.innerHTML = `<div class="empty" style="grid-column:1/-1">No game list yet.<br>It arrives from BEAST when the PC is on — press Refresh.</div>`;
      return;
    }
    const q = this._q.trim().toLowerCase();
    let list = all.map((g, i) => ({ g, i })).filter(({ g }) => {
      if (q && !String(g.name).toLowerCase().includes(q)) return false;
      if (!this._edit && this._hidden.has(String(g.name))) return false;
      const inst = this._isInstalled(g);
      if (this._show === 'installed' && !inst) return false;
      if (this._show === 'not' && inst) return false;
      return this._stores.includes(this._store(g));
    });
    list.sort((a, b) => {
      if (this._sort === 'az') return String(a.g.name).localeCompare(String(b.g.name));
      const ia = this._isInstalled(a.g), ib = this._isInstalled(b.g);
      if (ia !== ib) return ia ? -1 : 1;                          // installed first
      return (Number(b.g.last_played) || 0) - (Number(a.g.last_played) || 0) || String(a.g.name).localeCompare(String(b.g.name));
    });
    if (!list.length) {
      grid.innerHTML = `<div class="empty" style="grid-column:1/-1">No games match these filters.</div>`;
      return;
    }
    const label = { steam: 'Steam', epic: 'Epic', xbox: 'Xbox' };
    grid.innerHTML = list.map(({ g, i }) => {
      const inst = this._isInstalled(g);
      const played = inst && Number(g.last_played) > 0 ? this._ago(Number(g.last_played)) : '';
      const sub = inst ? played : (g.gamepass ? 'Game Pass · not installed' : (g.install ? 'Not installed' : 'Not installed · install in the store app'));
      const ov = (this._config.covers || {})[g.name];
      const src = ov || g.cover, fb = ov ? (g.cover || '') : (g.fallback || '');
      const cover = src ? `<img loading="lazy" src="${this._esc(src)}" data-fb="${this._esc(fb)}" alt="">` : '';
      const hid = this._hidden.has(String(g.name));
      const busy = this._busy && this._busy.key === this._key(g) ? ' busy' : '';
      return `<div class="it${inst ? '' : ' ni'}${busy}${hid ? ' hid' : ''}" data-i="${i}">
        <div class="ps"><div class="ph">${this._esc(g.name)}</div>${cover}<div class="hold"></div><div class="tag">${g.gamepass && !inst ? 'Game Pass' : (label[this._store(g)] || 'Steam')}</div>${inst ? '' : '<div class="dl">⬇ Install</div>'}<div class="eh">${hid ? 'Show' : 'Hide'}</div>${this._badge(g)}</div>
        <div class="nm">${this._esc(g.name)}</div>${sub ? `<div class="sub">${sub}</div>` : ''}
      </div>`;
    }).join('');
    grid.querySelectorAll('.ps > img').forEach(img => {
      // Wide covers (banners, N64/SNES boxes): show the whole image over a blurred copy instead of cropping
      const fit = () => {
        if (!img.naturalWidth || img.naturalWidth <= img.naturalHeight * 1.05 || img.classList.contains('land')) return;
        img.classList.add('land');
        const bg = document.createElement('div'); bg.className = 'bgb';
        bg.style.backgroundImage = `url("${img.currentSrc || img.src}")`;
        img.parentNode.insertBefore(bg, img);
      };
      if (img.complete) fit(); else img.addEventListener('load', fit);
      img.addEventListener('error', () => {
        const fb = img.dataset.fb;
        if (fb) { img.dataset.fb = ''; img.src = fb; } else img.remove();
      });
    });
  }

  _key(g) { return String(g.id); }

  // Hide/show a game and save the list into this card's config on the dashboard (shared by every screen)
  async _toggleHidden(g) {
    const n = String(g.name);
    if (this._hidden.has(n)) this._hidden.delete(n); else this._hidden.add(n);
    this._renderGrid(); this._renderStatus();
    try {
      const url = this._config.dashboard;
      const cfg = await this._hass.callWS({ type: 'lovelace/config', url_path: url });
      const view = (cfg.views || []).find(v => v.path === this._config.view);
      let found = null;
      const walk = (c) => { if (!c || found) return; if (c.type === 'custom:games-library-card') { found = c; return; } (c.cards || []).forEach(walk); if (c.card) walk(c.card); };
      (view ? (view.cards || []) : []).forEach(walk);
      if (!found) throw new Error('card not found in dashboard');
      found.hidden = [...this._hidden].sort();
      await this._hass.callWS({ type: 'lovelace/config/save', url_path: url, config: cfg });
      this._toast(this._hidden.has(n) ? `${n} hidden` : `${n} shown again`);
    } catch (e) {
      this._toast('Could not save the hidden list: ' + (e.message || e));
    }
  }

  _tap(g) {
    if (this._busy && Date.now() - this._busy.at < 8000) return;
    const inst = this._isInstalled(g);
    if (!inst) {
      if (!g.install) { alert(`${g.name} can't be installed from here — open the store app on BEAST to install it.`); return; }
      this._toast(`Opening the installer for ${g.name} on BEAST — confirm it there`);
      this._busy = { key: this._key(g), name: g.name, at: Date.now() };
      this._script(this._config.install_script, { url: g.install, game_name: g.name });
    } else if (g.vp && !this._pad(g) && !this._skipAsk) {
      this._firstLaunch(g);
      return;
    } else {
      this._busy = { key: this._key(g), name: g.name, at: Date.now() };
      const vars = { game_name: g.name };
      if (g.launch) vars.url = g.launch; else vars.game_id = String(g.id);
      if (g.vp) vars.app = g.name;   // has its own Vibepollo app: Moonlight opens it directly
      this._script(this._config.play_script, vars);
    }
    this._renderGrid();
    this._renderStatus();
  }

  // ---------- Controller types (stored in Vibepollo; see script.game_set_controller) ----------
  // '' = never chosen, 'default', or ds5 / ds4 / xbox / xbox_one / switch
  _pad(g) {
    const n = String(g.name);
    const v = n in this._padSet ? this._padSet[n] : String(g.gamepad || '');
    return v.replace(/^vhf_/, '');
  }

  _padIcon(id) { return GLC_PAD_ICONS[id] || ''; }

  _badge(g) {
    const p = this._pad(g);
    return GLC_PAD_ICONS[p] ? `<div class="pb"><img src="${GLC_PAD_ICONS[p]}" alt=""></div>` : '';
  }

  _padOptions(sel) {
    const opts = [['default', `Default (${this._config.default_controller})`], ...GLC_PADS];
    if (!sel) opts.unshift(['', 'Not chosen yet']);
    return opts.map(([v, l]) => `<option value="${v}"${v === sel ? ' selected' : ''}>${this._esc(l)}</option>`).join('');
  }

  async _setController(g, id) {
    const n = String(g.name);
    const before = this._padSet[n];
    this._padSet[n] = id;
    this._renderGrid();
    try {
      // Calling the script directly waits for it to finish
      const [domain, service] = this._config.controller_script.split('.');
      await this._hass.callService(domain, service, { game: n, controller: id });
      const label = id === 'default' ? `the default (${this._config.default_controller})` : (GLC_PADS.find(p => p[0] === id) || [id, id])[1];
      this._toast(`${n}: ${label} controller`);
      return true;
    } catch (e) {
      if (before === undefined) delete this._padSet[n]; else this._padSet[n] = before;
      this._renderGrid();
      this._toast('Could not save it — is BEAST on? ' + (e.message || ''));
      return false;
    }
  }

  _setupControllers(root) {
    const cp = root.querySelector('.cp');
    const close = () => cp.classList.remove('open');
    root.querySelector('.btn.pads').addEventListener('click', () => { this._renderControllers(); cp.classList.add('open'); });
    cp.querySelector('.cancel').addEventListener('click', close);
    cp.addEventListener('click', (e) => { if (e.target === cp) close(); });
    cp.querySelector('.list').addEventListener('change', (e) => {
      const sel = e.target.closest('select');
      if (!sel || !sel.value) return;
      const g = this._games()[Number(sel.dataset.i)];
      if (!g) return;
      const ic = sel.parentNode.querySelector('img.ic');
      if (ic) { ic.src = this._padIcon(sel.value); ic.style.visibility = this._padIcon(sel.value) ? '' : 'hidden'; }
      this._setController(g, sel.value);
    });
    const fl = root.querySelector('.fl');
    fl.querySelector('.cancel').addEventListener('click', () => {
      fl.classList.remove('open');
      const g = this._flGame; this._flGame = null;
      if (g) { this._skipAsk = true; this._tap(g); this._skipAsk = false; }
    });
    fl.addEventListener('click', (e) => { if (e.target === fl) { fl.classList.remove('open'); this._flGame = null; } });
    fl.querySelector('.opts').addEventListener('click', async (e) => {
      const opt = e.target.closest('.opt');
      const g = this._flGame;
      if (!opt || !g) return;
      fl.classList.remove('open');
      this._flGame = null;
      this._toast(`Saving the controller for ${g.name}…`);
      await this._setController(g, opt.dataset.v);
      // Launch either way: if saving failed the TV just uses the default
      this._skipAsk = true; this._tap(g); this._skipAsk = false;
    });
  }

  _renderControllers() {
    const list = this.shadowRoot.querySelector('.cp .list');
    const games = this._games().map((g, i) => ({ g, i }))
      .filter(({ g }) => g.vp && this._isInstalled(g) && !this._hidden.has(String(g.name)))
      .sort((a, b) => String(a.g.name).localeCompare(String(b.g.name)));
    if (!games.length) { list.innerHTML = '<div class="empty">No games with their own Vibepollo app yet.</div>'; return; }
    list.innerHTML = games.map(({ g, i }) => {
      const ov = (this._config.covers || {})[g.name];
      const p = this._pad(g), ic = this._padIcon(p);
      return `<div class="row"><img class="cv" src="${this._esc(ov || g.cover || '')}" alt="" onerror="this.style.visibility='hidden'">
        <div class="rn">${this._esc(g.name)}</div>
        <img class="ic" src="${ic}" alt="" style="${ic ? '' : 'visibility:hidden'}">
        <select data-i="${i}">${this._padOptions(p)}</select></div>`;
    }).join('');
  }

  _firstLaunch(g) {
    const fl = this.shadowRoot.querySelector('.fl');
    this._flGame = g;
    const ov = (this._config.covers || {})[g.name];
    const img = fl.querySelector('.hdr img');
    img.src = ov || g.cover || '';
    fl.querySelector('.t').textContent = g.name;
    fl.querySelector('.opts').innerHTML = [...GLC_PADS, ['default', `Default (${this._config.default_controller})`]].map(([v, l]) =>
      `<div class="opt" data-v="${v}">${GLC_PAD_ICONS[v] ? `<img src="${GLC_PAD_ICONS[v]}" alt="">` : ''}${this._esc(l)}</div>`).join('');
    fl.classList.add('open');
  }

  _refresh() {
    const e = this._config.refresh_entity;
    if (this._hass.states[e]) this._hass.callService('button', 'press', { entity_id: e });
  }

  _script(entity, vars) {
    this._hass.callService('script', 'turn_on', { entity_id: entity, variables: vars });
  }

  _ago(ts) {
    const d = (Date.now() / 1000 - ts) / 86400;
    if (d < 1) return 'Played today';
    if (d < 2) return 'Played yesterday';
    if (d < 30) return `Played ${Math.floor(d)} days ago`;
    if (d < 365) return `Played ${Math.floor(d / 30)} mo ago`;
    return '';
  }

  _esc(s) {
    return String(s == null ? '' : s).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
  }
}
customElements.define('games-library-card', GamesLibraryCard);
window.customCards = window.customCards || [];
window.customCards.push({ type: 'games-library-card', name: 'Games library', description: 'BEAST game library with launch and install' });
