(() => {
  "use strict";

  const GAMES = { sophie: "Sophie", firis: "Firis", lydie: "Lydie & Suelle" };
  const GAME_TITLES = { sophie: "Atelier Sophie DX", firis: "Atelier Firis DX", lydie: "Atelier Lydie & Suelle DX" };
  const CATEGORIES = [
    { id: "fixes", name: "Fixes & comfort" },
    { id: "gameplay", name: "Gameplay" },
    { id: "looks", name: "Looks & restored content" },
    { id: "tools", name: "In-game tools" },
  ];
  // Texts that are not an option in the menu.
  const EXTRA = {
    "gallery-fixes":"Also fixes the painting map: no more streaks past its frame in English and Chinese. Always on.",
  };
  const HIGHLIGHTS = [
    { plugin: "graphics" },
    { plugin: "improvements", option: "Gathering balloon" },
    { plugin: "improvements", option: "Event icon on characters" },
    { plugin: "improvements", option: "Fast travel from the world map" },
    { plugin: "suellegun" },
    { plugin: "twinfollow" },
  ];

  const data = window.BARREL_DATA;
  const plugins = data.plugins;
  const byId = new Map(plugins.map((p) => [p.id, p]));
  const state = { game: "all", cat: "all", q: "" };
  const cards = new Map();

  const $ = (sel) => document.querySelector(sel);
  function el(tag, cls, text) {
    const e = document.createElement(tag);
    if (cls) e.className = cls;
    if (text != null) e.textContent = text;
    return e;
  }
  function describe(p, game) {
    const d = p.description;
    if (!d || typeof d === "string") return d || "";
    return d[game] || d[p.games[0]] || Object.values(d)[0];
  }
  function gamePill(g, small) {
    const s = el("span", "g " + g + (small ? " small" : ""), GAMES[g]);
    s.title = GAME_TITLES[g];
    return s;
  }
  function norm(s) {
    return (s || "").toLowerCase().normalize("NFD").replace(/[\u0300-\u036f]/g, "");
  }

  // ── Highlights ───────────────────────────────────────
  function renderHighlights() {
    const box = $("#highlights");
    for (const h of HIGHLIGHTS) {
      const p = byId.get(h.plugin);
      if (!p) continue;
      const o = h.option ? p.options.find((x) => x.label === h.option) : null;
      if (h.option && !o) continue;
      const games = o ? o.games : p.games;
      const b = el("button", "hl");
      b.type = "button";
      b.dataset.game = games.length === 1 ? games[0] : "";
      const top = el("span", "hl-top");
      top.append(el("span", "hl-kicker", o ? p.name : "Barrel Plugin"));
      top.append(el("span", "tag " + (p.released ? "in" : "soon"), p.released ? "In the download" : "Not released yet"));
      b.append(top);
      b.append(el("span", "hl-name", o ? o.label : p.name));
      b.append(el("span", "hl-text", o ? o.help : describe(p)));
      const g = el("span", "games");
      games.forEach((x) => g.append(gamePill(x, true)));
      b.append(g);
      b.addEventListener("click", () => openPlugin(p.id, o ? o.label : null));
      box.append(b);
    }
  }

  // ── Category chips ───────────────────────────────────
  function renderChips() {
    const box = $("#cat-filter");
    const all = [{ id: "all", name: "All" }, ...CATEGORIES];
    for (const c of all) {
      const b = el("button", null, c.name);
      b.type = "button";
      b.dataset.cat = c.id;
      b.setAttribute("aria-pressed", String(c.id === state.cat));
      b.addEventListener("click", () => {
        state.cat = c.id;
        update();
      });
      box.append(b);
    }
  }

  // ── Cards ────────────────────────────────────────────
  function optionItem(o) {
    const li = el("li");
    const head = el("div", "opt-head");
    head.append(el("strong", null, o.label));
    if (o.ini) head.append(el("code", null, o.ini));
    li.append(head);
    if (o.help) li.append(el("p", "opt-help", o.help));
    if (o.about && o.about !== o.help) li.append(el("p", "opt-about", o.about));
    const meta = el("div", "opt-meta");
    (o.choices || []).forEach((c) => meta.append(el("span", "choice", c)));
    if (o.restart) meta.append(el("span", "restart", "Needs a restart"));
    li.append(meta);
    const gm = el("div", "opt-meta opt-games");
    li.append(gm);
    li._games = gm;
    li._opt = o;
    li._text = norm([o.label, o.help, o.about, o.ini, (o.choices || []).join(" ")].join(" "));
    return li;
  }

  function renderCards() {
    const grid = $("#grid");
    for (const c of CATEGORIES) {
      const t = el("h3", "cat-title", c.name);
      t.dataset.cat = c.id;
      grid.append(t);
      for (const p of plugins.filter((x) => x.category === c.id)) {
        const card = el("article", "card" + (p.released ? " is-released" : ""));
        card.id = "plugin-" + p.id;
        const top = el("div", "card-top");
        top.append(el("span", "hl-kicker", c.name));
        top.append(el("span", "tag " + (p.released ? "in" : "soon"), p.released ? "In the download" : "Not released yet"));
        card.append(top);
        const h = el("h3");
        const a = el("a", null, p.name);
        a.href = "#plugin-" + p.id;
        h.append(a);
        card.append(h);
        card.append(el("p", "dll", p.menu !== p.name ? `${p.dll} · "${p.menu}" in the menu` : p.dll));
        const desc = el("p", "desc", describe(p));
        card.append(desc);
        if (EXTRA[p.id]) card.append(el("p", "extra", EXTRA[p.id]));
        const games = el("div", "games");
        p.games.forEach((g) => games.append(gamePill(g)));
        card.append(games);

        let list = null;
        let toggle = null;
        if (p.options.length) {
          toggle = el("button", "opts-toggle");
          toggle.type = "button";
          toggle.setAttribute("aria-expanded", "false");
          const label = el("span", null, "F10 options");
          const n = el("span", "n", String(p.options.length));
          label.append(n);
          toggle.append(label, el("span", "chev", "▾"));
          list = el("ul", "opts");
          list.id = "opts-" + p.id;
          list.hidden = true;
          toggle.setAttribute("aria-controls", list.id);
          p.options.forEach((o) => list.append(optionItem(o)));
          toggle.addEventListener("click", () => setOpen(p.id, list.hidden));
          card.append(toggle, list);
        }
        grid.append(card);
        cards.set(p.id, {
          p, card, desc, list, toggle,
          count: toggle ? toggle.querySelector(".n") : null,
          text: norm([p.name, p.menu, p.dll, JSON.stringify(p.description), EXTRA[p.id], c.name,
            p.games.map((g) => GAMES[g] + " " + GAME_TITLES[g]).join(" ")].join(" ")),
        });
      }
    }
  }

  function setOpen(id, open) {
    const c = cards.get(id);
    if (!c || !c.list) return;
    c.list.hidden = !open;
    c.toggle.setAttribute("aria-expanded", String(open));
  }

  // ── Filtering ────────────────────────────────────────
  function update() {
    document.querySelectorAll("#game-filter button").forEach((b) =>
      b.setAttribute("aria-pressed", String(b.dataset.game === state.game)));
    document.querySelectorAll("#cat-filter button").forEach((b) =>
      b.setAttribute("aria-pressed", String(b.dataset.cat === state.cat)));

    const words = norm(state.q).split(/\s+/).filter(Boolean);
    let shown = 0;
    const catsShown = new Set();
    for (const c of cards.values()) {
      const p = c.p;
      const inGame = state.game === "all" || p.games.includes(state.game);
      const inCat = state.cat === "all" || p.category === state.cat;
      let visibleOpts = 0;
      let hits = 0;
      const optTexts = [];
      if (c.list) {
        for (const li of c.list.children) {
          const o = li._opt;
          const show = state.game === "all" || o.games.includes(state.game);
          li.hidden = !show;
          li._games.replaceChildren();
          if (show) {
            visibleOpts++;
            optTexts.push(li._text);
            // Only when the option is not in every game of the plugin.
            if (state.game === "all" && o.games.length !== p.games.length)
              o.games.forEach((g) => li._games.append(gamePill(g, true)));
          }
        }
        c.count.textContent = String(visibleOpts);
      }
      const matches = words.every((w) => c.text.includes(w) || optTexts.some((t) => t.includes(w)));
      if (c.list) {
        for (const li of c.list.children) {
          const hit = words.length > 0 && !li.hidden && words.some((w) => li._text.includes(w)) && !words.every((w) => c.text.includes(w));
          li.classList.toggle("hit", hit);
          if (hit) hits++;
        }
        if (words.length && hits) setOpen(p.id, true);
      }
      c.desc.textContent = describe(p, state.game === "all" ? null : state.game);
      const show = inGame && inCat && matches;
      c.card.hidden = !show;
      if (show) {
        shown++;
        catsShown.add(p.category);
      }
    }
    document.querySelectorAll(".cat-title").forEach((t) => (t.hidden = !catsShown.has(t.dataset.cat)));
    const where = state.game === "all" ? "" : ` for ${GAMES[state.game]}`;
    $("#count").textContent = `${shown} ${shown === 1 ? "plugin" : "plugins"}${where}`;
    $("#empty").hidden = shown > 0;
  }

  // ── Opening a plugin from a link ─────────────────────
  function openPlugin(id, optionLabel) {
    const c = cards.get(id);
    if (!c) return;
    if (c.card.hidden) {
      state.game = "all";
      state.cat = "all";
      state.q = "";
      $("#search").value = "";
      update();
    }
    setOpen(id, true);
    if (c.list) {
      for (const li of c.list.children) li.classList.toggle("hit", !!optionLabel && li._opt.label === optionLabel);
    }
    const top = document.querySelector(".top").offsetHeight;
    const filters = document.querySelector(".filters");
    const pad = top + (getComputedStyle(filters).position === "sticky" ? filters.offsetHeight : 0) + 14;
    const target = optionLabel && c.list ? [...c.list.children].find((li) => li._opt.label === optionLabel) : c.card;
    const y = (target || c.card).getBoundingClientRect().top + window.scrollY - pad;
    window.scrollTo({ top: Math.max(0, y), behavior: matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth" });
    c.card.classList.remove("flash");
    void c.card.offsetWidth;
    c.card.classList.add("flash");
    setTimeout(() => c.card.classList.remove("flash"), 1600);
    if (location.hash !== "#plugin-" + id) history.replaceState(null, "", "#plugin-" + id);
  }

  function fromHash() {
    const m = location.hash.match(/^#plugin-(.+)$/);
    if (m && cards.has(m[1])) openPlugin(m[1]);
  }

  // ── Start ────────────────────────────────────────────
  renderHighlights();
  renderChips();
  renderCards();
  document.querySelectorAll("#game-filter button").forEach((b) =>
    b.addEventListener("click", () => {
      state.game = b.dataset.game;
      update();
    }));
  $("#search").addEventListener("input", (e) => {
    state.q = e.target.value;
    update();
  });
  document.addEventListener("click", (e) => {
    const a = e.target.closest('a[href^="#plugin-"]');
    if (!a) return;
    e.preventDefault();
    openPlugin(a.getAttribute("href").slice(8));
  });
  window.addEventListener("hashchange", fromHash);
  update();
  if (location.hash) requestAnimationFrame(fromHash);
})();
