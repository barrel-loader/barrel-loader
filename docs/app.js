(() => {
  "use strict";

  const GAME_TITLES = { sophie: "Atelier Sophie DX", firis: "Atelier Firis DX", lydie: "Atelier Lydie & Suelle DX" };
  // Inside the zip: one card each. The Fixes card shows the Fixes of the picked game.
  const FIXES = { sophie: "sophie-fixes", firis: "journey-fixes", lydie: "gallery-fixes" };
  const INSIDE = ["fixes", "graphics", "controller"];
  const LINKS = {
    "sophie-fixes": ["fixes", "sophie"],
    "journey-fixes": ["fixes", "firis"],
    "gallery-fixes": ["fixes", "lydie"],
    "graphics": ["graphics", null],
    "controller": ["controller", null],
  };

  const byId = new Map(window.BARREL_DATA.plugins.map((p) => [p.id, p]));
  let zip = "sophie";

  function el(tag, cls, text) {
    const e = document.createElement(tag);
    if (cls) e.className = cls;
    if (text != null) e.textContent = text;
    return e;
  }
  function describe(p, game) {
    const d = p.description;
    if (!d || typeof d === "string" || Array.isArray(d)) return d || "";
    return d[game] || d[p.games[0]] || Object.values(d)[0];
  }

  // The name, and the version of its zip for the game shown.
  function title(tag, p, game) {
    const h = el(tag, null, p.name + " ");
    h.append(el("span", "v", "v" + p.version[game]));
    return h;
  }

  // What F10 says about the plugin, and then about its options.
  function about(p, list) {
    const box = el("div", "about");
    if (p.about) box.append(el("p", "desc", p.about));
    if (p.description) box.append(list);
    return box;
  }

  // A list of short lines; **words** between double asterisks go in bold.
  function points(lines) {
    if (!Array.isArray(lines)) return el("p", "desc", lines);
    const ul = el("ul", "feats");
    for (const line of lines) {
      const li = el("li");
      line.split("**").forEach((part, i) => { if (part) li.append(i % 2 ? el("strong", null, part) : part); });
      ul.append(li);
    }
    return ul;
  }

  function render() {
    document.querySelectorAll("#zip-game button").forEach((b) =>
      b.setAttribute("aria-pressed", String(b.dataset.game === zip)));
    const grid = document.getElementById("inside-grid");
    grid.replaceChildren();
    for (const key of INSIDE) {
      const p = byId.get(key === "fixes" ? FIXES[zip] : key);
      if (!p || !p.games.includes(zip)) continue;
      const card = el("article", "card");
      card.id = "plugin-" + key;
      const img = el("img", "card-img");
      img.width = 960;
      img.height = 540;
      img.src = `img/previews/${zip}-${key}.jpg`;
      img.alt = `${p.name} in ${GAME_TITLES[zip]}`;
      card.append(img, title("h3", p, zip), about(p, points(describe(p, zip))));
      const fixes = p.fixes && p.fixes[zip];
      if (fixes) {
        const more = el("details", "more");
        const sum = el("summary", null, "What else it fixes ");
        sum.append(el("span", "count", String(fixes.length)));
        const ul = el("ul");
        for (const f of fixes) ul.append(el("li", null, f));
        more.append(sum, ul);
        card.append(more);
      }
      grid.append(card);
    }
  }

  function scrollToCard(card) {
    const pad = document.querySelector(".top").offsetHeight + 14;
    const y = card.getBoundingClientRect().top + window.scrollY - pad;
    window.scrollTo({ top: Math.max(0, y), behavior: matchMedia("(prefers-reduced-motion: reduce)").matches ? "auto" : "smooth" });
    card.classList.remove("flash");
    void card.offsetWidth;
    card.classList.add("flash");
    setTimeout(() => card.classList.remove("flash"), 1600);
  }

  function openPlugin(id, game) {
    const link = LINKS[id];
    if (!link) {
      const card = document.getElementById("plugin-" + id);
      if (card) scrollToCard(card);
      return;
    }
    zip = link[1] || game || zip;
    render();
    const card = document.getElementById("plugin-" + link[0]);
    if (card) scrollToCard(card);
    if (location.hash !== "#plugin-" + id) history.replaceState(null, "", "#plugin-" + id);
  }

  function fromHash() {
    const m = location.hash.match(/^#plugin-(.+)$/);
    if (m) openPlugin(m[1], null);
  }

  // ── Extras: one zip per game; the picture follows the game you point at ──
  const ZIPS = { sophie: "AtelierSophieDX", firis: "AtelierFirisDX", lydie: "AtelierLydieSuelleDX" };
  const SHORT = { sophie: "Sophie", firis: "Firis", lydie: "Lydie & Suelle" };
  const RELEASES = "https://github.com/barrel-loader/barrel-loader/releases/download/more-mods/";
  function extraCard(p) {
      const card = el("article", "card");
      card.id = "plugin-" + p.id;
      const img = el("img", "card-img");
      img.width = 960;
      img.height = 540;
      img.loading = "lazy";
      // A game without a picture of its own keeps the one already shown.
      const pics = p.previews || p.games;
      // A plugin that does different things in each game lists the ones of the game you point at.
      let desc = el("p");
      const name = title("h4", p, p.games[0]);
      const show = (g) => {
        name.lastChild.textContent = "v" + p.version[g];
        const next = about(p, points(describe(p, g)));
        desc.replaceWith(next);
        desc = next;
        if (!pics.includes(g)) return;
        img.src = `img/previews/${g}-${p.id}.jpg`;
        img.alt = `${p.name} in ${GAME_TITLES[g]}`;
      };
      card.append(img, name, desc);
      show(pics[0]);
      const get = el("div", "get");
      get.append(el("span", "get-label", "Download .zip"));
      for (const g of p.games) {
        const a = el("a", "button small " + g, SHORT[g]);
        a.href = RELEASES + `${p.zip}-${ZIPS[g]}.zip`;
        a.addEventListener("mouseenter", () => show(g));
        a.addEventListener("focus", () => show(g));
        get.append(a);
      }
      card.append(get);
      return card;
  }

  function renderExtras() {
    const box = document.getElementById("extras-groups");
    const extras = window.BARREL_DATA.extras || [];
    for (const g of window.BARREL_DATA.extraGroups || []) {
      const list = extras.filter((p) => p.category === g.id);
      if (!list.length) continue;
      const group = el("div", "extras-group");
      group.append(el("h3", "group-title", g.title));
      if (g.line) group.append(el("p", "group-line", g.line));
      const grid = el("div", "grid");
      for (const p of list) grid.append(extraCard(p));
      group.append(grid);
      box.append(group);
    }
  }

  render();
  renderExtras();
  document.querySelectorAll("#zip-game button").forEach((b) =>
    b.addEventListener("click", () => {
      zip = b.dataset.game;
      render();
    }));
  document.addEventListener("click", (e) => {
    const a = e.target.closest('a[href^="#plugin-"]');
    if (!a) return;
    e.preventDefault();
    const band = a.closest(".band");
    openPlugin(a.getAttribute("href").slice(8), band ? band.dataset.game : null);
  });
  window.addEventListener("hashchange", fromHash);
  if (location.hash) requestAnimationFrame(fromHash);
})();
