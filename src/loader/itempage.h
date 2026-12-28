// Página de objetos del menú (BarrelItemPage de la API): dos hojas, la lista a
// la izquierda y el objeto elegido a la derecha. Es parte de ui.cpp: solo él la
// incluye, dentro de su espacio anónimo.
#pragma once

constexpr float kSheetY = 40, kSheetH = 640;
constexpr float kLeftX = 16, kLeftW = 648, kLeftInX = kLeftX + 34, kLeftInW = kLeftW - 68;
constexpr float kRightX = 672, kRightW = 592, kRightInX = kRightX + 36, kRightInW = kRightW - 72;
constexpr float kTabsY = kSheetY + 84, kPageRowsY = kSheetY + 120, kPageRowH = 27;
constexpr int kPageRows = 18;
constexpr float kPageBarX = kLeftInX + kLeftInW - 24, kPageBarY = kPageRowsY - 6;
constexpr float kPageBarH = kPageRowH * kPageRows + 12;
constexpr float kPageRowW = kPageBarX - 6 - kLeftInX;
constexpr float kFormY = 392, kFormStep = 33, kFormValueX = kRightInX + 330, kFormValueW = 270;
constexpr int kFieldAmount = 0, kFieldQuality = 1, kFieldTrait = 2, kFieldAdd = 5, kFieldBack = 6, kFields = 7;

// Una de las dos listas de la hoja izquierda. `rows`: índices de los datos del
// plugin (-1 = "None", solo en los rasgos).
struct PageList {
  std::string query;
  std::vector<int> rows;
  int sel = 0, top = 0;
  void Clamp() { top = std::clamp(top, 0, std::max(0, static_cast<int>(rows.size()) - kPageRows)); }
  void Show() {
    if (sel < top) top = sel;
    if (sel >= top + kPageRows) top = sel - kPageRows + 1;
    Clamp();
  }
  int Current() const { return sel < static_cast<int>(rows.size()) ? rows[sel] : -2; }
};

enum PageFocus { kOnItems, kOnForm, kOnTraits };

// Se queda como estaba al cerrar el menú o salir de la página.
struct PageState {
  int page = -1;
  PageFocus focus = kOnItems;
  uint32_t category = 0;
  PageList items, traits;
  std::vector<std::string> itemHay, traitHay;  // para buscar
  std::vector<char> fits;                      // por rasgo, con el objeto elegido
  int item = -1;                               // el de la hoja derecha
  int field = kFieldAdd;
  int amount = 1, quality = 0, trait[3] = {-1, -1, -1};
  bool fresh = true;  // el siguiente dígito empieza el número de nuevo
  bool dragging = false;
  int held = 0;  // veces seguidas que izquierda o derecha se repitió
  ULONGLONG heldAt = 0, itemAt = 0;
  std::string status;
} g_page;

const BarrelItemPage& Page() { return g_pages[g_page.page]; }

const BarrelPick* Picks(const BarrelPick* (*get)(uint32_t*), int* count) {
  uint32_t n = 0;
  const BarrelPick* p = get(&n);
  *count = p ? static_cast<int>(n) : 0;
  return p;
}

void SetPageItem(int item) {
  if (g_page.item == item) return;
  g_page.item = item;
  g_page.itemAt = GetTickCount64();
  g_page.amount = 1;
  g_page.quality = Page().quality;
  g_page.fresh = true;
  g_page.status.clear();
  int n;
  const BarrelPick* p = Picks(Page().items, &n);
  for (int k = 0; k < 3; ++k) g_page.trait[k] = item >= 0 && item < n ? p[item].traits[k] : -1;
}

std::vector<std::string> PageHay(const BarrelPick* p, int n) {
  std::vector<std::string> hay;
  hay.reserve(n);
  for (int i = 0; i < n; ++i)
    hay.push_back(SearchText(p[i].name) + "\t" + SearchText(std::string(p[i].kind) + " " + p[i].tag + " " + p[i].text));
  return hay;
}

// Lo que cumple la búsqueda: primero lo que la trae en el nombre, luego en lo demás.
std::vector<int> PageMatches(const std::vector<std::string>& hay, const std::string& query) {
  const auto words = Words(query);
  std::vector<int> name, rest;
  for (int i = 0; i < static_cast<int>(hay.size()); ++i) {
    const size_t end = hay[i].find('\t');
    bool all = true, inName = true;
    for (const auto& w : words) {
      const size_t at = hay[i].find(w);
      all = all && at != std::string::npos;
      inName = inName && at < end;
    }
    if (all) (inName ? name : rest).push_back(i);
  }
  name.insert(name.end(), rest.begin(), rest.end());
  return name;
}

void FilterItems() {
  int n;
  const BarrelPick* p = Picks(Page().items, &n);
  if (static_cast<int>(g_page.itemHay.size()) != n) g_page.itemHay = PageHay(p, n);
  auto& l = g_page.items;
  l.rows = PageMatches(g_page.itemHay, l.query);
  std::erase_if(l.rows, [&](int i) { return !(p[i].categories >> g_page.category & 1); });
  const auto at = std::find(l.rows.begin(), l.rows.end(), g_page.item);
  l.sel = l.query.empty() && at != l.rows.end() ? static_cast<int>(at - l.rows.begin()) : 0;
  l.top = l.sel - kPageRows / 2;
  l.Clamp();
  SetPageItem(l.Current());
}

// "None", los que el juego pondría en ese objeto, los demás y los huecos.
void FilterTraits() {
  int n;
  const BarrelPick* p = Picks(Page().traits, &n);
  auto& l = g_page.traits;
  l.rows = PageMatches(g_page.traitHay, l.query);
  std::stable_sort(l.rows.begin(), l.rows.end(), [&](int a, int b) {
    auto rank = [&](int i) { return p[i].tag[0] ? 2 : g_page.fits[i] ? 0 : 1; };
    return rank(a) < rank(b);
  });
  if (l.query.empty()) l.rows.insert(l.rows.begin(), -1);
  const auto at = std::find(l.rows.begin(), l.rows.end(), g_page.trait[g_page.field - kFieldTrait]);
  l.sel = at != l.rows.end() ? static_cast<int>(at - l.rows.begin()) : 0;
  l.top = l.sel - kPageRows / 2;
  l.Clamp();
}

void OpenTraits() {
  int n;
  const BarrelPick* p = Picks(Page().traits, &n);
  if (!p || g_page.item < 0) return;
  if (static_cast<int>(g_page.traitHay.size()) != n) g_page.traitHay = PageHay(p, n);
  g_page.fits.resize(n);
  for (int i = 0; i < n; ++i) g_page.fits[i] = Page().traitFits(g_page.item, i);
  g_page.traits.query.clear();
  g_page.focus = kOnTraits;
  FilterTraits();
}

void OpenPage(int page) {
  if (g_page.page != page) {
    g_page = {};
    g_page.page = page;
  }
  g_page.dragging = false;
  g_view = kPage;
  input::SetTextMode(true);
  // Los datos pueden llegar después (al cargar una partida): ver UpdatePage.
}

void ClosePage() {
  ShowMod(g_mod);
  const auto rows = Rows(Mods());
  for (int i = 0; i < static_cast<int>(rows.size()); ++i)
    if (rows[i].kind == kRowPage && rows[i].index == g_page.page) g_sel = i;
}

int MaxAmount() { return g_page.item < 0 ? 1 : std::max(1, Page().maxAmount(g_page.item)); }

void AddPageItem() {
  if (g_page.item < 0 || Page().blocked()) return;
  BarrelItemRequest r{g_page.item, std::clamp(g_page.amount, 1, MaxAmount()), g_page.quality,
                      {g_page.trait[0], g_page.trait[1], g_page.trait[2]}};
  g_page.status = "Adding it.";
  Page().add(&r);
}

float TabX(uint32_t tab) {
  float x = kLeftInX;
  for (uint32_t i = 0; i < tab; ++i) x += render::TextWidth(Page().categories[i], 18) + 20;
  return x;
}
int TabAt(float mx, float my) {
  if (g_page.focus == kOnTraits || my < kTabsY - 6 || my >= kTabsY + 26) return -1;
  for (uint32_t i = 0; i < Page().categoryCount; ++i)
    if (mx >= TabX(i) - 8 && mx < TabX(i + 1) - 8) return static_cast<int>(i);
  return -1;
}
int PageRowAt(const PageList& l, float mx, float my) {
  if (mx < kLeftInX - 8 || mx >= kLeftInX + kPageRowW || my < kPageRowsY - 4) return -1;
  const int i = static_cast<int>((my - (kPageRowsY - 4)) / kPageRowH);
  return i < kPageRows && l.top + i < static_cast<int>(l.rows.size()) ? l.top + i : -1;
}
int FieldAt(float mx, float my) {
  if (mx < kRightInX - 10 || mx >= kRightInX + kRightInW + 10 || my < kFormY - 6) return -1;
  const int i = static_cast<int>((my - (kFormY - 6)) / kFormStep);
  return i < kFields ? i : -1;
}

void ChangeNumber(int delta) {
  if (g_page.field == kFieldAmount) g_page.amount = std::clamp(g_page.amount + delta, 1, MaxAmount());
  if (g_page.field == kFieldQuality) g_page.quality = std::clamp(g_page.quality + delta, 0, Page().maxQuality);
  g_page.fresh = true;
}

void ActivateField() {
  if (g_page.field == kFieldAdd) AddPageItem();
  else if (g_page.field == kFieldBack) ClosePage();
  else if (g_page.field >= kFieldTrait) OpenTraits();
  else ChangeNumber(1);
}

// Escribir en Amount o Quality pone el número; en lo demás, busca un objeto.
void TypeInForm(const input::State& in) {
  if (g_page.field <= kFieldQuality && (in.erase || isdigit(static_cast<unsigned char>(in.typed[0])))) {
    int& v = g_page.field == kFieldAmount ? g_page.amount : g_page.quality;
    const int lo = g_page.field == kFieldAmount ? 1 : 0;
    const int hi = g_page.field == kFieldAmount ? MaxAmount() : Page().maxQuality;
    int now = in.erase ? v / 10 : g_page.fresh ? 0 : v;
    for (const char* c = in.typed; isdigit(static_cast<unsigned char>(*c)); ++c) now = std::min(now * 10 + *c - '0', hi);
    g_page.fresh = now < lo;
    v = std::max(now, lo);
  } else if (in.typed[0]) {
    g_page.focus = kOnItems;
    g_page.items.query = in.typed;
    FilterItems();
  }
}

void UpdatePage(const input::State& in) {
  char text[128];
  if (Page().result(text, sizeof text)) g_page.status = text;
  int n;
  Picks(Page().items, &n);
  if (n && g_page.itemHay.empty()) FilterItems();

  const bool onTraits = g_page.focus == kOnTraits;
  PageList& l = onTraits ? g_page.traits : g_page.items;
  auto filter = [&] { onTraits ? FilterTraits() : FilterItems(); };
  // La hoja derecha sigue a la selección, no al ratón: así se puede ir hacia
  // ella pasando por encima de la lista sin cambiar de objeto.
  auto select = [&](int to) {
    l.sel = to;
    if (!onTraits) SetPageItem(l.Current());
  };
  auto choose = [&] {
    if (l.rows.empty()) return;
    if (onTraits) {
      g_page.trait[g_page.field - kFieldTrait] = l.Current();
    } else {
      g_page.field = kFieldAdd;
    }
    g_page.focus = kOnForm;
  };

  if (in.typed[0] || in.erase) {
    if (g_page.focus == kOnForm) {
      TypeInForm(in);
      return;
    }
    if (in.erase && !l.query.empty()) l.query.pop_back();
    if (l.query.size() < 32) l.query += in.typed;
    filter();
    return;
  }

  const int count = static_cast<int>(l.rows.size());
  const bool click = (in.pressed & input::kClick) != 0;
  float mx = -1, my = -1;
  if (in.mouseX >= 0) render::ToVirtual(in.mouseX, in.mouseY, &mx, &my);

  // La barra y la rueda mueven la hoja, no la selección.
  if (!(in.down & input::kClick)) g_page.dragging = false;
  if (click && count > kPageRows && mx >= kPageBarX - 4 && mx < kPageBarX + kBarW + 4 && my >= kPageBarY &&
      my < kPageBarY + kPageBarH)
    g_page.dragging = true;
  if (g_page.dragging) {
    const float f = std::clamp((my - kPageBarY - 30) / (kPageBarH - 60), 0.0f, 1.0f);
    l.top = static_cast<int>(f * static_cast<float>(count - kPageRows) + 0.5f);
    l.Clamp();
    return;
  }
  if (in.wheel) {
    l.top -= in.wheel * 3;
    l.Clamp();
  }

  if (click) {
    const int row = PageRowAt(l, mx, my), tab = TabAt(mx, my), field = FieldAt(mx, my);
    if (row >= 0) {
      select(row);
      choose();
    } else if (tab >= 0) {
      g_page.category = static_cast<uint32_t>(tab);
      g_page.focus = kOnItems;
      FilterItems();
    } else if (field == kFieldBack || (field >= 0 && g_page.item >= 0)) {
      g_page.focus = kOnForm;
      g_page.field = field;
      g_page.fresh = true;
      if (field > kFieldQuality) ActivateField();
      else if (mx >= kFormValueX - kFormValueW / 2 - 40 && mx < kFormValueX - 50) ChangeNumber(-1);
      else if (mx > kFormValueX + 50) ChangeNumber(1);
    }
    return;
  }

  const int page = (in.pressed & input::kPrevPage) ? -1 : (in.pressed & input::kNextPage) ? 1 : 0;
  const int side = (in.pressed & input::kLeft) ? -1 : (in.pressed & input::kRight) ? 1 : 0;
  const int move = (in.pressed & input::kUp) ? -1 : (in.pressed & input::kDown) ? 1 : 0;

  if (g_page.focus == kOnForm) {
    if (move) {
      g_page.field = (g_page.field + move + kFields) % kFields;
      g_page.fresh = true;
    }
    if (page) ChangeNumber(page * 10);
    if (side) {  // al dejarla apretada va de 10 en 10
      const ULONGLONG now = GetTickCount64();
      g_page.held = now - g_page.heldAt < 150 ? g_page.held + 1 : 0;
      g_page.heldAt = now;
      ChangeNumber(side * (g_page.held > 15 ? 10 : 1));
    }
    if (in.pressed & input::kAccept) ActivateField();
    else if (in.pressed & input::kBack) g_page.focus = kOnItems, g_page.items.Show();
    return;
  }

  if (side && !onTraits) {
    const int tabs = static_cast<int>(Page().categoryCount);
    g_page.category = static_cast<uint32_t>((static_cast<int>(g_page.category) + side + tabs) % tabs);
    FilterItems();
    return;
  }
  int by = move ? move : page * (kPageRows - 1);
  if (in.anyKey == VK_HOME) by = -count;
  if (in.anyKey == VK_END) by = count;
  if (by && count) {  // de uno en uno da la vuelta; las páginas se detienen en la orilla
    select(move ? (l.sel + move + count) % count : std::clamp(l.sel + by, 0, count - 1));
    l.Show();
  }
  if (in.pressed & input::kAccept) {
    choose();
  } else if (in.pressed & input::kBack) {
    if (!l.query.empty()) l.query.clear(), filter();
    else if (onTraits) g_page.focus = kOnForm;
    else ClosePage();
  }
}

// ---------------------------------------------------------------------------

// Un texto en una caja: achica la letra hasta que quepa; si ni así, corta.
void TextBox(const std::string& text, float x, float y, float w, float h, float size, float minSize, Color c) {
  std::vector<std::string> lines;
  for (;; size -= 1) {
    lines = Wrap(text, size, w);
    if (static_cast<float>(lines.size()) * size * 1.25f <= h || size <= minSize) break;
  }
  const size_t fit = static_cast<size_t>(h / (size * 1.25f));
  for (size_t i = 0; i < lines.size() && i < fit; ++i) {
    std::string s = lines[i];
    if (i + 1 == fit && lines.size() > fit) s += " " + lines[i + 1];
    FitText(s, x, y + size * 1.25f * static_cast<float>(i), size, size, w, c);
  }
}

// Lo que dicen los personajes, con sus cabezas y los renglones del juego. Los
// que no caben ni con letra chica siguen abajo. Devuelve dónde acaba.
float DrawTalk(const BarrelPick& it, float x, float y, float w) {
  constexpr float kHead = 27, kRow = 24, kGap = 6, kMin = 13;
  float hw, hh;
  const int sheet = Page().heads ? render::GameImageFor(Page().heads) : -1;
  const bool ready = sheet >= 0 && render::ImageSize(sheet, &hw, &hh);
  const std::string talk = it.talk;
  bool any = false;
  for (const int32_t h : it.heads) any |= h >= 0;
  const float textX = any ? x + kHead + kGap : x, textW = w - (textX - x);
  size_t p = 0;
  for (int line = 0; p <= talk.size(); ++line) {
    const size_t e = std::min(talk.find('\n', p), talk.size());
    const std::string s = talk.substr(p, e - p);
    p = e + 1;
    const int32_t h = line < 4 ? it.heads[line] : -1;
    if (h >= 0 && ready) {
      const Rect src{Page().headX + Page().headStep * static_cast<float>(h % Page().headsPerRow),
                     Page().headY + Page().headStep * static_cast<float>(h / Page().headsPerRow), Page().headSize,
                     Page().headSize};
      render::ImagePart(sheet, {x, y - 5, kHead, kHead}, src);
    }
    if (render::TextWidth(s.c_str(), kMin) <= textW) {
      FitText(s, textX, y, 17, kMin, textW, kBrown);
      y += kRow;
      continue;
    }
    const auto parts = Wrap(s, kMin, textW);
    for (size_t i = 0; i < parts.size(); ++i, y += i < parts.size() ? 16.f : kRow - 3)
      render::Text(parts[i].c_str(), textX, y, kMin, kBrown);
  }
  return y;
}

void DrawPageList(const input::State& in) {
  const bool onTraits = g_page.focus == kOnTraits;
  const PageList& l = onTraits ? g_page.traits : g_page.items;
  int total;
  const BarrelPick* p = Picks(onTraits ? Page().traits : Page().items, &total);
  const int n = static_cast<int>(l.rows.size());
  Slice9(render::kWindow0, {kLeftX, kSheetY, kLeftW, kSheetH}, g_skin->paper);

  render::Text(onTraits ? ("Trait " + std::to_string(g_page.field - kFieldTrait + 1)).c_str() : Page().label, kLeftInX,
               kSheetY + 18, 26, kBrown);
  char count[32];
  snprintf(count, sizeof count, "%d", n - (onTraits && n && l.rows[0] < 0 ? 1 : 0));
  render::Text(count, kLeftInX + kLeftInW, kSheetY + 26, 16, kFaded, 2);
  if (l.query.empty()) render::Text("Type to search", kLeftInX, kSheetY + 54, 16, kFaded);
  else render::Text(("Search: " + l.query + "_").c_str(), kLeftInX, kSheetY + 54, 16, kBrown);
  render::Fill({kLeftInX, kSheetY + 77, kLeftInW, 1}, kFaded);

  if (onTraits) {
    render::Text("Every trait in the game. The ones made for this item go first.", kLeftInX, kTabsY + 2, 15, kFaded);
  } else {
    for (uint32_t i = 0; i < Page().categoryCount; ++i) {
      const bool now = i == g_page.category;
      const float x = TabX(i);
      render::Text(Page().categories[i], x, kTabsY, 18, now ? kMain : kSoft);
      if (now) render::Fill({x, kTabsY + 23, render::TextWidth(Page().categories[i], 18), 2}, kMain);
    }
  }

  if (!p) {
    const char* why = Page().blocked();
    TextBox(why ? why : "Reading the items.", kLeftInX, kPageRowsY, kPageRowW, 120, 19, 15, kBrown);
    return;
  }
  float mx = -1, my = -1;
  if (in.mouseX >= 0) render::ToVirtual(in.mouseX, in.mouseY, &mx, &my);
  const int hover = PageRowAt(l, mx, my);
  for (int i = l.top; i < std::min(n, l.top + kPageRows); ++i) {
    const float y = kPageRowsY + kPageRowH * static_cast<float>(i - l.top);
    const Rect bar{kLeftInX - 8, y - 5, kPageRowW + 8, kPageRowH + 4};
    if (i == l.sel) Slice9(render::kWindow2, bar, g_skin->highlight, {1, 1, 1, g_page.focus == kOnForm ? 0.55f : 1});
    else if (i == hover) Slice9(render::kWindow2, bar, g_skin->highlight, {1, 1, 1, 0.35f});
    const int v = l.rows[i];
    if (v < 0) {
      render::Text("None", kLeftInX + 4, y, 18, kBrown);
      continue;
    }
    if (onTraits) {
      const bool fits = g_page.fits[v] != 0;
      FitText(p[v].name, kLeftInX + 4, y, 18, 13, 196, fits ? kBrown : kFaded);
      const std::string note = p[v].tag[0] ? p[v].tag : fits ? p[v].text : std::string("Not for this item. ") + p[v].text;
      FitText(note, kLeftInX + 210, y + 2, 15, 13, kPageRowW - 222, p[v].tag[0] ? kWarn : fits ? kSoft : kFaded);
    } else {
      const float kindX = kLeftInX + kPageRowW - 12;
      const float tagX = kindX - 150;
      FitText(p[v].name, kLeftInX + 4, y, 18, 13, tagX - 76 - kLeftInX, kBrown);
      if (p[v].tag[0]) render::Text(p[v].tag, tagX, y + 2, 14, kWarn, 2);
      FitText(p[v].kind, kindX, y + 2, 15, 12, 138, kFaded, 2);
    }
  }
  if (!n) render::Text("Nothing matches.", kLeftInX + 4, kPageRowsY, 18, kFaded);
  render::Text(onTraits ? "Enter: choose    Esc: back" : "Left / right: category    Enter: choose    Esc: back", kLeftInX,
               kSheetY + kSheetH - 30, 14, kFaded);

  if (n > kPageRows) {
    Slice9(render::kWindow0, {kPageBarX, kPageBarY, kBarW, kPageBarH}, g_skin->track);
    const float room = kPageBarH - 44;  // sin los adornos de las puntas
    const float h = std::max(36.0f, room * kPageRows / static_cast<float>(n));
    const float at = static_cast<float>(l.top) / static_cast<float>(n - kPageRows);
    Slice9(render::kWindow0, {kPageBarX + (kBarW - 10) / 2, kPageBarY + 22 + (room - h) * at, 10, h}, g_skin->thumb);
  }
}

void DrawPageItem(const input::State& in) {
  Slice9(render::kWindow0, {kRightX, kSheetY, kRightW, kSheetH}, g_skin->paper);
  int items, traits;
  const BarrelPick* p = Picks(Page().items, &items);
  const BarrelPick* t = Picks(Page().traits, &traits);
  const bool any = p && g_page.item >= 0 && g_page.item < items;

  if (any) {
    const BarrelPick& it = p[g_page.item];
    constexpr float kIcon = 128, kTop = kSheetY + 24, kTextX = kRightInX + kIcon + 18, kTextW = kRightInW - kIcon - 18;
    const Rect frame{kRightInX - 4, kTop, kIcon + 8, kIcon + 8};
    Slice9(render::kLibrary, frame, g_skin->photo);
    render::Fill({frame.x + 5, frame.y + 4, frame.w - 10, frame.h - 9}, {0.93f, 0.88f, 0.76f, 1});
    float w, h;
    // Al pasar rápido por la lista no se lee cada imagen.
    if (Page().icon && it.icon >= 0 && GetTickCount64() - g_page.itemAt > 120) {
      char name[128];
      snprintf(name, sizeof name, Page().icon, it.icon);
      const int img = render::GameImageFor(name);
      if (render::ImageSize(img, &w, &h))
        render::Image(img, {frame.x + 6, frame.y + 5, frame.w - 12, frame.h - 11}, render::kWhiteColor, Page().iconW,
                      Page().iconH);
    }
    // Eligiendo un rasgo, el texto es el del rasgo señalado.
    const int trait = g_page.focus == kOnTraits ? g_page.traits.Current() : -2;
    FitText(it.name, kTextX, kTop + 2, 26, 16, kTextW, kBrown);
    FitText(it.kind, kTextX, kTop + 36, 17, 13, kTextW, kFaded);
    if (it.tag[0]) {
      render::Text(it.tag, kTextX, kTop + 60, 16, kWarn);
      TextBox(it.tagWhy, kTextX, kTop + 82, kTextW, 54, 16, 13, kSoft);
    }
    std::string text = it.text;
    if (trait == -1) text = "Leaves this trait empty.";
    if (trait >= 0)
      text = std::string(t[trait].name) + "\n" + (t[trait].tag[0] ? t[trait].tagWhy : t[trait].text) +
             (g_page.fits[trait] || t[trait].tag[0] ? "" : "\nThe game would not put it on this item.");
    render::Fill({kRightInX, kTop + kIcon + 18, kRightInW, 1}, kFaded);
    float y = kTop + kIcon + 28;
    if (trait == -2 && it.talk[0]) y = DrawTalk(it, kRightInX, y, kRightInW) + 3;
    if (!text.empty()) TextBox(text, kRightInX, y, kRightInW, kFormY - 12 - y, 17, 13, trait == -2 && it.talk[0] ? kSoft : kBrown);
  } else {
    TextBox(Page().help, kRightInX, kSheetY + 30, kRightInW, 100, 19, 15, kBrown);
  }

  float mx = -1, my = -1;
  if (in.mouseX >= 0) render::ToVirtual(in.mouseX, in.mouseY, &mx, &my);
  const int hover = FieldAt(mx, my);
  const char* blocked = Page().blocked();
  static const char* kNames[kFields] = {"Amount", "Quality", "Trait 1", "Trait 2", "Trait 3", "Add item", "Back"};
  for (int f = 0; f < kFields; ++f) {
    if (!any && f != kFieldBack) continue;
    const float y = kFormY + kFormStep * static_cast<float>(f);
    const bool sel = g_page.focus != kOnItems && f == g_page.field;
    const Rect bar{kRightInX - 10, y - 7, kRightInW + 20, kFormStep + 3};
    if (sel) Slice9(render::kWindow2, bar, g_skin->highlight);
    else if (f == hover) Slice9(render::kWindow2, bar, g_skin->highlight, {1, 1, 1, 0.35f});
    const bool off = f == kFieldAdd && blocked;
    render::Text(kNames[f], kRightInX, y, kFontSize, off ? kFaded : f == kFieldAdd ? kMain : kBrown);
    if (f <= kFieldQuality) {
      const std::string v = std::to_string(f == kFieldAmount ? g_page.amount : g_page.quality);
      render::Text(v.c_str(), kFormValueX, y, kFontSize, kBrown, 1);
      const Color c = sel ? render::kWhiteColor : Color{1, 1, 1, 0.55f};
      const float w = g_skin->arrowLUv.w * kTexToVirtual * 0.8f, h = g_skin->arrowLUv.h * kTexToVirtual * 0.8f;
      render::Quad(render::kSystem, {kFormValueX - 90, y - 3, w, h}, g_skin->arrowLUv, c);
      render::Quad(render::kSystem, {kFormValueX + 90 - w, y - 3, w, h}, g_skin->arrowRUv, c);
    } else if (f < kFieldAdd) {
      const int v = g_page.trait[f - kFieldTrait];
      FitText(v >= 0 && v < traits ? t[v].name : "None", kFormValueX, y, kFontSize, 13, kFormValueW, v < 0 ? kFaded : kBrown, 1);
    }
  }
  const std::string status = !any ? "" : blocked ? blocked : g_page.status;
  FitText(status, kRightInX, kFormY + kFormStep * kFields - 2, 17, 13, kRightInW, blocked ? kWarn : kSoft);
}

void DrawPage(const input::State& in) {
  render::Fill({render::VirtualLeft(), 0, render::VirtualWidth(), 720}, {0, 0, 0, 0.45f});
  DrawPageList(in);
  DrawPageItem(in);
}
