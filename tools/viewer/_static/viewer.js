/* The band viewer — vanilla JS, one page, no build chain.
 *
 * The house precedent is docs/specs/_static/seed-tree.js (the
 * interactive band-tree UI of the docs), generalized here against
 * live data: the graph JSON of tools/viewer/serve.py drives a
 * compact tile grid (the default — the compactness law), a zoomed
 * row list, a band strip minimap, breadcrumbs, a detail pane and
 * a search. The page never crashes: quirks render as notes, the
 * empty states as text.
 *
 * Round V2 — THE DOCS BROWSE: the band's own documentation reads
 * in place. The "docs" button opens a pane that lists the band's
 * docs entries (the chapters grouped under their chapter module,
 * the docstrings, the notes) with their anchor chips; clicking a
 * doc opens its text in the detail pane (a sealed payload shows
 * the seal chip and unseals), clicking an anchor chip opens the
 * object's detail. The object's own detail answers the reverse
 * question: a "docs" block lists every entry bound to it — its
 * docstring, its notes, the chapters that import it.
 *
 * Round C2 — THE MEMBERSHIP: a team's bag names its members —
 * references, never tree adoptions. The tree pane shows a member
 * once (under its own link.parent); the team's detail answers
 * "who is in" with a "members" chip row of clickable member
 * Faces (the docs chips' own style).
 *
 * Round S4 — THE CLOSING BORDER: the band's last object is a
 * border of weight 0, reserve 0 — it opens NO section, it is the
 * band's end (SECTION_ORDER's last entry, its own swatch; the
 * walk order law: heaviest first, the 0-weight closes). The
 * reserve badge reads the round-S4 law: the room the border's
 * OWN section wants behind its content.
 *
 * Round V3 — THE ID ROUTE & THE PLACEHOLDER CHIPS: a child whose
 * name is absent or collides within its parent routes by id —
 * the graph wires its path '<parent>.#<id>' and the tree sidebar
 * shows the id where the name would be (the hash route, never a
 * name collision). The placeholder mint reads whole (P2A): a
 * placeholder's deep view carries the chip 'placeholder — owned
 * by register <id>' (clickable to the register), the register's
 * deep view carries a chip row of its series (clickable), and
 * the tile/row carries the 'placeholder' kind tag beside the
 * band's own kind string (the tag rides the owner word's flag).
 */
(function () {
  "use strict";

  var FAMS = [
    "type", "version", "ring", "code", "source", "hold", "border",
    "world", "identity", "index", "item", "bag", "inherit", "layout",
    "include", "payload", "access", "magic", "trash", "tier",
    "placeholder"
  ];
  var SECTION_ORDER = ["root", "bootstrap", "core", "stdlib", "driver", "os", "original", "state", "temp", "closing"];

  var state = {
    bands: [],
    bi: 0,
    graph: null,
    by_id: null,     // id -> object (the tooltip's type lookup)
    sel: null,       // the selected object (graph object ref)
    mode: "grid",    // grid | rows
    zoomedSection: null,
    search: "",
    hits: {},        // off -> true (the search matches)
    watch: false,
    mtime: 0,
    openNodes: {},   // id -> true (the tree's open branches)
    autocollapse: false,
    docs: null,      // the docs entries of the loaded band (round V2)
    docsOpen: false, // the docs pane's visibility
    openDoc: null    // the docs entry whose text the detail pane shows
  };

  // ---- tiny helpers -------------------------------------------------------

  function $(id) { return document.getElementById(id); }
  function el(tag, cls, text) {
    var n = document.createElement(tag);
    if (cls) n.className = cls;
    if (text !== undefined) n.textContent = text;
    return n;
  }
  function famColor(fam) {
    return "var(--caps-fam-" + (FAMS.indexOf(fam) >= 0 ? fam : "identity") + ")";
  }
  function idColor(id) {
    // the stable color hash of an id badge (the caps.css id hues)
    var hues = ["#4f46e5", "#ea580c", "#65a30d", "#0284c7", "#e11d48", "#7c3aed", "#0f766e", "#b45309"];
    return hues[(id === null ? 0 : id) % hues.length];
  }
  function fmt(n) {
    return (n === null || n === undefined) ? "—" : n.toLocaleString("en-US");
  }

  // ---- fetch ---------------------------------------------------------------

  function getJSON(url) {
    return fetch(url).then(function (r) {
      if (!r.ok) { throw new Error("HTTP " + r.status + " for " + url); }
      return r.json();
    });
  }

  function loadBands() {
    return getJSON("/api/bands").then(function (ans) {
      state.bands = ans.bands || [];
      var sel = $("bandsel");
      sel.innerHTML = "";
      state.bands.forEach(function (b) {
        var o = el("option", null, b.path + (b.ok ? "" : " — refused"));
        o.value = String(b.i);
        sel.appendChild(o);
      });
      if (state.bands.length) { loadGraph(state.bi); }
      else { setStatus("no band files — start serve.py with band paths"); }
    }, function (err) { setStatus("the band list failed: " + err.message); });
  }

  function loadGraph(i) {
    state.bi = i;
    var entry = state.bands[i];
    if (!entry) return;
    if (!entry.ok) {
      setStatus("refused: " + (entry.error || "no band inside"));
      $("sections").innerHTML = "";
      $("sections").appendChild(el("div", "empty", entry.error || "no band inside"));
      return;
    }
    setStatus("loading…");
    getJSON("/api/band/" + i).then(function (g) {
      state.graph = g;
      state.by_id = {};
      g.objects.forEach(function (o) {
        if (o.id !== null && o.id !== undefined) state.by_id[o.id] = o;
      });
      state.sel = null;
      state.hits = {};
      state.openNodes = {};
      state.zoomedSection = null;
      state.mode = "grid";
      state.openDoc = null;
      state.docs = g.docs || [];
      if (state.docsOpen) renderDocs();
      getJSON("/api/band/" + i + "/mtime").then(function (m) { state.mtime = m.mtime; });
      renderAll();
      setStatus(fmt(g.objects.length) + " objects · " + fmt(g.band_len) + " bytes");
    }, function (err) { setStatus("the graph failed: " + err.message); });
  }

  // ---- the search ------------------------------------------------------------

  function searchMatches(o) {
    var q = state.search.toLowerCase();
    if (!q) return false;
    return (o.name || "").toLowerCase().indexOf(q) >= 0 ||
      (o.path || "").toLowerCase().indexOf(q) >= 0 ||
      (o.id !== null && o.id !== undefined && String(o.id) === q);
  }

  function applySearch() {
    state.hits = {};
    var q = state.search.trim();
    if (q) {
      (state.graph ? state.graph.objects : []).forEach(function (o) {
        if (searchMatches(o)) state.hits[o.off] = true;
      });
    }
  }

  // ---- the tile grid & the rows ----------------------------------------------

  function sectionOf(o) { return o.section || "root"; }

  function renderSections() {
    var root = $("sections");
    root.innerHTML = "";
    var g = state.graph;
    if (!g || !g.objects.length) {
      root.appendChild(el("div", "empty", g && g.quirks && g.quirks.length ?
        "nothing parsed — " + g.quirks.join("; ") : "no objects"));
      return;
    }
    // group by section, keep the walk order inside
    var groups = {};
    var order = [];
    g.objects.forEach(function (o) {
      var s = sectionOf(o);
      if (!groups[s]) { groups[s] = []; order.push(s); }
      groups[s].push(o);
    });
    // the search filter: hits only, one flat group
    var q = state.search.trim();
    if (q) {
      renderRowsSection(root, g.objects.filter(function (o) { return state.hits[o.off]; }),
        "search — " + Object.keys(state.hits).length + " hits", null);
      return;
    }
    order.forEach(function (s) {
      var objects = groups[s];
      if (state.mode === "rows" || state.zoomedSection === s) {
        renderRowsSection(root, objects, s, s);
      } else {
        renderTilesSection(root, objects, s);
      }
    });
  }

  function renderTilesSection(root, objects, s) {
    var sec = el("div", "section");
    var head = el("div", "section-head");
    // THE SWATCH IS THE BORDER: the colored dot before the section
    // name no longer 'represents' the section — it IS the border
    // object (root included: root's weight-255 word makes it the
    // first border). Click it: the border's own detail opens; hover
    // it: the weight and the object info ride the tooltip.
    var border = objects.find(function (o) {
      return o.kind === "border" ||
        (o.kind === "root" && (o.words || []).some(function (w) { return w.field === "weight"; }));
    });
    var sw = el("button", "swatch border-swatch");
    sw.style.setProperty("--sec", "var(--sec-" + s + ", #94a3b8)");
    var w = border
      ? (border.words.find(function (x) { return x.field === "weight"; }) || {value: "?"}).value
      : null;
    if (border) {
      var reserve = (border.words.find(function (x) { return x.field === "reserve"; }) || {value: null}).value;
      sw.title = border.path + " · weight " + w + (reserve ? " · reserve " + fmt(reserve) + " B" : "") + " · id " + border.id + " · " + fmt(border.len) + " B @ " + fmt(border.off);
      (function (b) {
        sw.addEventListener("click", function () { select(b, null); });
        sw.addEventListener("mouseenter", function (ev) { showTip(b, ev); });
        sw.addEventListener("mousemove", function (ev) { moveTip(ev); });
        sw.addEventListener("mouseleave", hideTip);
      })(border);
      objects = objects.filter(function (o) { return o !== border; });
    }
    head.appendChild(sw);
    // THE WEIGHT BADGE: the dot is JUST the dot (the border item,
    // colored, clickable); the weight rides as its own badge like
    // the reserve — same shape, the section's color — and it opens
    // the border object like the dot does (the pointer promises it)
    if (border) {
      var wb = el("span", "weight-badge", String(w));
      wb.title = "band.border.weight " + w + " — the section's scale (click for the border object)";
      (function (b) {
        wb.addEventListener("click", function () { select(b, null); });
        wb.addEventListener("mouseenter", function (ev) { showTip(b, ev); });
        wb.addEventListener("mousemove", function (ev) { moveTip(ev); });
        wb.addEventListener("mouseleave", hideTip);
      })(border);
      head.appendChild(wb);
    }
    head.appendChild(el("span", "name", s));
    var bytes = 0;
    objects.forEach(function (o) { bytes += o.len; });
    // THE HONEST COUNT: the border/root IS an object of its section —
    // the census counts it (the tile grid holds the members; the
    // count names every object the section carries)
    var total = objects.length + (border ? 1 : 0);
    var totalBytes = bytes + (border ? border.len : 0);
    head.appendChild(el("span", "meta",
      fmt(total) + " objects · " + fmt(totalBytes) + " bytes"));
    // THE RESERVE BADGE: at the END of the line (before zoom) — the
    // policy word's face, its own badge, out of the way. Round S4:
    // the reserve points inward — the room the border's OWN section
    // wants behind its content (the closing border carries none:
    // reserve 0 shows no badge — behind the band's end is nothing)
    if (border && reserve) {
      var rb = el("span", "reserve-badge", "+" + fmt(reserve) + " B");
      rb.title = "border.reserve — the section's own room: " + fmt(reserve) + " bytes wanted behind this border's content (the room its objects grow into; alloc places)";
      head.appendChild(rb);
    }
    var zoom = el("button", "zoom", "zoom in");
    zoom.title = "one row per object";
    zoom.addEventListener("click", function () {
      state.zoomedSection = s;
      renderSections();
    });
    head.appendChild(zoom);
    sec.appendChild(head);
    var tiles = el("div", "tiles");
    objects.forEach(function (o) {
      var t = el("div", "tile");
      t.style.setProperty("--fam", famColor(o.family));
      if (o.arch) t.style.setProperty("--arch", ARCH_COLOR);
      if (state.hits[o.off]) t.classList.add("hit");
      if (state.sel && state.sel.off === o.off) t.classList.add("sel");
      t.addEventListener("click", function () { select(o, t); });
      t.addEventListener("mouseenter", function (ev) { showTip(o, ev); });
      t.addEventListener("mousemove", function (ev) { moveTip(ev); });
      t.addEventListener("mouseleave", hideTip);
      tiles.appendChild(t);
    });
    sec.appendChild(tiles);
    root.appendChild(sec);
  }

  function renderRowsSection(root, objects, s, key) {
    var sec = el("div", "section");
    var head = el("div", "section-head");
    // the same law as the tiles: the swatch IS the border object
    var border = objects.find(function (o) {
      return o.kind === "border" ||
        (o.kind === "root" && (o.words || []).some(function (w) { return w.field === "weight"; }));
    });
    var sw = el("span", "swatch border-swatch");
    sw.style.background = "var(--sec-" + s + ", #94a3b8)";
    if (border) {
      var w = (border.words.find(function (x) { return x.field === "weight"; }) || {value: "?"}).value;
      sw.title = border.path + " · weight " + w;
      (function (b) { sw.addEventListener("click", function () { select(b, null); }); })(border);
      objects = objects.filter(function (o) { return o !== border; });
    }
    head.appendChild(sw);
    head.appendChild(el("span", "name", s));
    head.appendChild(el("span", "meta", fmt(objects.length) + " objects"));
    if (key !== null) {
      var out = el("button", "zoom", "zoom out");
      out.title = "back to the tile grid";
      out.addEventListener("click", function () {
        state.zoomedSection = null;
        renderSections();
      });
      head.appendChild(out);
    }
    sec.appendChild(head);
    var rows = el("div", "rows");
    objects.forEach(function (o) { rows.appendChild(makeRow(o)); });
    sec.appendChild(rows);
    root.appendChild(sec);
  }

  function makeRow(o) {
    var r = el("div", "row");
    r.style.setProperty("--fam", famColor(o.family));
    r.style.setProperty("--idc", idColor(o.id));
    if (o.arch) r.style.setProperty("--arch", ARCH_COLOR);
    if (state.hits[o.off]) r.classList.add("hit");
    if (state.sel && state.sel.off === o.off) r.classList.add("sel");
    var idb = el("span", "idb", o.id === null || o.id === undefined ? "–" : String(o.id));
    r.appendChild(idb);
    r.appendChild(el("span", "nm", o.display || o.name || o.kind));
    // V3 — the placeholder kind tag rides the owner word's flag
    // beside the band's own kind string (the detection, never a
    // second kind); both ride the kind's own cell
    var fam = el("span", "fam");
    fam.appendChild(document.createTextNode(o.kind));
    if (o.placeholder) {
      var pt = el("span", "placeholder-tag", "placeholder");
      pt.title = "alloc.placeholder.owner flags this series member — the pool mint's placeholder (id-index.md)";
      fam.appendChild(pt);
    }
    r.appendChild(fam);
    r.appendChild(el("span", "pth", o.path || ""));
    r.appendChild(el("span", "num", fmt(o.len) + " B"));
    r.appendChild(el("span", "num", "@" + fmt(o.off)));
    r.addEventListener("click", function () { select(o, r); });
    return r;
  }

  // ---- the tooltip -------------------------------------------------------------

  // the caps bit map — WORD_BITS from tools/viewer/graph.py, the docs' own names
  // (family.field, the GROUP implicit — the docs' bit-map.md carries the full
  // group.family.field law; caps 8 joined round P2A: range, tier, placeholder)
  var WORDBITS = {"2":{"0":"identity.me","1":"identity.prev","2":"identity.next","4":"index.size","5":"index.count","6":"index.prev","7":"index.next","3":"identity.name_len"},"3":{"0":"bag.head","1":"bag.count","2":"item.prev","3":"item.next","4":"link.parent","5":"access.acl","6":"inherit.bases.count","7":"inherit.reverse.count"},"4":{"0":"version.face.head","1":"version.face.count","2":"version.face.current","3":"version.impl.prev","4":"version.impl.next","5":"version.impl.bind","6":"hold.inst.head","7":"hold.inst.count"},"5":{"0":"ring.inst.prev","1":"ring.inst.next","2":"layout.width","3":"layout.field.count","4":"layout.offset","5":"layout.ref.face","6":"layout.ref.impl","7":"layout.marker"},"6":{"0":"border.weight","1":"border.reserve","2":"world.offset","3":"world.size","4":"world.mint","5":"world.density","6":"world.end","7":"magic.value"},"7":{"0":"code.source.text","1":"code.include.count","2":"code.binary.count","3":"code.binary.arch","4":"code.binary.entry","5":"code.alias.count","6":"code.use.count","7":"code.edition.bind"},"8":{"0":"index.range.low","1":"index.range.high","2":"tier.code.word","3":"placeholder.owner"},"1":{"0":"type.face","1":"type.impl","2":"size.short","3":"size.long","4":"payload.short","5":"payload.long","6":"trash.short","7":"trash.long"}};

  function showTip(o, ev) {
    var tip = $("tip");
    tip.innerHTML = "";
    tip.appendChild(el("div", "t1",
      (o.id !== null && o.id !== undefined ? "#" + o.id + " " : "") + (o.display || o.kind)));
    // the type line: the resolved Face's name when the words carry one
    // (type.face), else the kind the words spell (groups.md — Shapes)
    var faceName = null;
    if (o.type_face !== null && o.type_face !== undefined && state.by_id) {
      var face = state.by_id[o.type_face];
      faceName = face && (face.name || face.display) ? (face.name || face.display) : null;
    }
    var typeLine = faceName
      ? "type: " + faceName
      : (o.kind && o.kind !== "bare" ? "kind: " + o.kind : null);
    if (o.arch) typeLine = "architecture" + (faceName ? " · " + typeLine : "");
    tip.appendChild(el("div", "t2", (o.path || "") + " · " + fmt(o.len) + " B @ " + fmt(o.off)));
    if (typeLine) tip.appendChild(el("div", "t3", typeLine));
    // THE GATE/CAPS LANE: the byte structure at a glance — the gate
    // bits spelled out (anchor/lock/which caps bytes exist/ext) and
    // every present caps byte as a hex pair with its family bits
    var gate = o.gate;
    var gateBits = [];
    if (gate & 0x01) gateBits.push("anchor");
    if (gate & 0x02) gateBits.push("lock");
    if (gate & 0x04) gateBits.push("c1");
    if (gate & 0x08) gateBits.push("c2");
    if (gate & 0x10) gateBits.push("c3");
    if (gate & 0x20) gateBits.push("c4");
    if (gate & 0x40) gateBits.push("c5");
    if (gate & 0x80) gateBits.push("ext");
    var lane = "gate " + hex8v(gate) + " [" + gateBits.join(" ") + "]";
    // THE CAPS RESOLVED: not hex — the NAMED WORDS, like the docs'
    // lane diagrams: every set bit spelled as family.field
    var capsKeys = Object.keys(o.caps || {}).sort(function (a, b) { return Number(a) - Number(b); });
    if (capsKeys.length) {
      var words = [];
      capsKeys.forEach(function (k) {
        var byte = o.caps[k];
        var bits = [];
        for (var bit = 0; bit < 8; bit++) {
          if (byte & (1 << bit)) bits.push(bit);
        }
        bits.forEach(function (bit) {
          var w = (WORDBITS[k] || {})[bit];
          if (w) words.push(w);
        });
      });
      tip.appendChild(el("div", "t4", lane));
      if (words.length) tip.appendChild(el("div", "t5", words.join(" · ")));
    } else {
      tip.appendChild(el("div", "t4", lane));
    }
    tip.style.display = "block";
    moveTip(ev);
  }
  function moveTip(ev) {
    var tip = $("tip");
    var x = ev.clientX + 14, y = ev.clientY + 14;
    if (x + tip.offsetWidth > window.innerWidth - 8) x = ev.clientX - tip.offsetWidth - 10;
    if (y + tip.offsetHeight > window.innerHeight - 8) y = ev.clientY - tip.offsetHeight - 10;
    tip.style.left = x + "px";
    tip.style.top = y + "px";
  }
  function hideTip() { $("tip").style.display = "none"; }

  // ---- the band strip (the minimap) ----------------------------------------------

  function renderStrip() {
    var canvas = $("strip");
    var g = state.graph;
    var ctx = canvas.getContext("2d");
    var w = canvas.clientWidth || 800;
    canvas.width = w;
    ctx.clearRect(0, 0, w, canvas.height);
    if (!g || !g.objects.length) return;
    var total = Math.max(g.band_len, 1);
    var H = canvas.height;

    // the section bands behind the objects
    var sections = [];
    var cur = null;
    g.objects.forEach(function (o) {
      var s = sectionOf(o);
      if (!cur || cur.name !== s) {
        cur = { name: s, from: o.off, to: o.off + o.len };
        sections.push(cur);
      }
      cur.to = o.off + o.len;
    });
    sections.forEach(function (s) {
      var x0 = (s.from / total) * w, x1 = (s.to / total) * w;
      ctx.fillStyle = secColor(s.name);
      ctx.globalAlpha = 0.25;
      ctx.fillRect(x0, 26, Math.max(x1 - x0, 1), H - 26);
      ctx.globalAlpha = 1;
    });

    // one tick per object
    g.objects.forEach(function (o) {
      var x = (o.off / total) * w;
      ctx.fillStyle = famCss(famColor(o.family));
      ctx.fillRect(x, 28, Math.max((o.len / total) * w, 1), H - 28);
      if (state.hits[o.off]) {
        ctx.fillStyle = "#eab308";
        ctx.fillRect(x, 26, Math.max((o.len / total) * w, 1), 2);
      }
    });

    // the viewport indicator (the visible slice of the sections pane)
    var vp = state.viewport || { from: 0, to: total };
    ctx.strokeStyle = "#0f172a";
    ctx.lineWidth = 1.5;
    ctx.strokeRect((vp.from / total) * w, 0.75, ((vp.to - vp.from) / total) * w, H - 1.5);

    $("tick0").textContent = "0";
    $("tick1").textContent = fmt(total) + " B";
  }

  function famCss(v) {
    // resolve var(--caps-fam-x) to a concrete colour for canvas
    if (famCss.map && famCss.map[v]) return famCss.map[v];
    if (!famCss.map) famCss.map = {};
    var probe = famCss.probe || (famCss.probe = document.createElement("span"));
    probe.style.color = v;
    document.body.appendChild(probe);
    var c = getComputedStyle(probe).color;
    document.body.removeChild(probe);
    famCss.map[v] = c;
    return c;
  }

  function secColor(s) {
    var map = {
      root: "#eab308", bootstrap: "#22d3ee", core: "#3b82f6", stdlib: "#14b8a6", driver: "#f59e0b",
      os: "#7c3aed", original: "#ec4899", state: "#818cf8", temp: "#94a3b8", closing: "#334155"
    };
    return map[s] || "#94a3b8";
  }

  $("strip").addEventListener("click", function (ev) {
    var g = state.graph;
    if (!g) return;
    var rect = $("strip").getBoundingClientRect();
    var frac = (ev.clientX - rect.left) / rect.width;
    var off = Math.floor(frac * Math.max(g.band_len, 1));
    // the nearest object at or before off
    var best = null;
    g.objects.forEach(function (o) { if (o.off <= off) best = o; });
    if (best) select(best, null);
    $("sections").scrollTop = 0;
  });

  // ---- the viewport indicator ------------------------------------------------

  function updateViewport() {
    var g = state.graph;
    if (!g) return;
    var pane = $("sections");
    // map the scroll to a band-offset window: the sections pane
    // shows the objects in order — approximate by index fraction
    var n = g.objects.length || 1;
    var perPx = (pane.scrollHeight - pane.clientHeight) > 0 ?
      n / (pane.scrollHeight - pane.clientHeight) : 0;
    var first = Math.floor(pane.scrollTop * perPx);
    var count = Math.ceil(pane.clientHeight / 16); // ~one tile row
    var from = g.objects[Math.max(0, Math.min(first, n - 1))];
    var to = g.objects[Math.max(0, Math.min(first + count, n - 1))];
    state.viewport = {
      from: from ? from.off : 0,
      to: to ? (to.off + to.len) : g.band_len
    };
    renderStrip();
  }

  // ---- the detail pane ------------------------------------------------------------

  function select(o, node) {
    state.sel = o;
    hideTip();
    // the tree law: selecting opens the node's branch — ALWAYS (the
    // parent chain unfolds so the selection is visible in the tree,
    // whatever surface the click came from: tile, row, search, badge);
    // with autocollapse every other branch closes, the chain survives
    if (o.id !== null && o.id !== undefined) {
      if (state.autocollapse) {
        state.openNodes = {};
      }
      var cur = o;
      var guard = 0;
      while (cur && guard++ < 64) {
        state.openNodes[cur.id] = true;
        cur = cur.parent !== null && cur.parent !== undefined ? state.by_id[cur.parent] : null;
      }
      renderTree();
    }
    var detail = $("detail");
    detail.innerHTML = "";
    detail.appendChild(el("h2", null, o.display || o.kind));
    var sub = el("div", "sub");
    var kl = el("span", "klabel", o.kind);
    kl.style.setProperty("--fam", famColor(o.family));
    sub.appendChild(kl);
    // S5 — THE ARCH TINT: the kind string stays the band's own; the
    // arch color rides the type detection (type.face → the arch
    // Face, or the arch tree the compiler resolves through), never
    // a kind. The tag names the architecture beside the kind.
    if (o.arch) {
      var at = el("span", "klabel arch-label", "architecture");
      at.style.setProperty("--fam", ARCH_COLOR);
      at.title = "type.face → the arch Face (pymergetic.rxf.types.arch) — the S5 law: the arch objects are Faces; their type names the architecture";
      sub.appendChild(at);
    }
    // V3 — THE PLACEHOLDER TAG: the kind string stays the band's own
    // ('module' or whatever the tree says); the tag rides the owner
    // word's flag (alloc.placeholder.owner, caps 8 bit 3 — the pool
    // mint's series member), the same chip shape as the arch tag.
    if (o.placeholder) {
      var pt = el("span", "klabel placeholder-label", "placeholder");
      pt.style.setProperty("--fam", "var(--caps-fam-placeholder)");
      pt.title = "alloc.placeholder.owner — the pool mint's series member (id-index.md): the owner word flags this placeholder";
      sub.appendChild(pt);
    }
    sub.appendChild(document.createTextNode((o.path || "") + " "));
    // the binary status chip: real machine bytes vs the placeholder
    // signature (seed.md: 'the real bytes come from the floor's own
    // compiler' — the self-host round fills the placeholders)
    if (o.kind === "binary") {
      var real = o.payload_len > 40;
      var chip = el("span", "bstatus" + (real ? " real" : " placeholder"),
        real ? "real bytes · " + fmt(o.payload_len) + " B"
             : "placeholder — the self-host round fills this");
      sub.appendChild(el("span", "chip-line"));  // the break before the chip
      sub.appendChild(chip);
    }
    detail.appendChild(sub);

    var meta = el("div", "dmeta");
    [
      ["id", o.id === null || o.id === undefined ? "—" : String(o.id)],
      ["band offset", fmt(o.off)],
      ["size", fmt(o.len) + " B"],
      ["section", o.section || "—"],
      ["payload", fmt(o.payload_len) + " B"],
      ["gate", "0x" + o.gate.toString(16)],
      ["type.face", o.type_face === null || o.type_face === undefined ? "—" : String(o.type_face)],
      ["type.impl", o.type_impl === null || o.type_impl === undefined ? "—" : String(o.type_impl)],
      ["parent", o.parent === null || o.parent === undefined ? "—" : "#" + o.parent],
      ["children", fmt((o.children || []).length)]
    ].forEach(function (kv) {
      meta.appendChild(el("div", null, kv[0] + ": ")).appendChild(el("b", null, kv[1]));
    });
    detail.appendChild(meta);

    // THE GATE/CAPS LANE (the detail view's own): the docs' caps-lane
    // diagram, rendered — the gate bits as named switches, then one
    // row per caps byte with every set bit as its family.word
    var lane = el("div", "dgate");
    var gateRow = el("div", "dgate-row");
    gateRow.appendChild(el("span", "dgate-label", "gate " + hex8v(o.gate)));
    var switches = el("span", "dgate-switches");
    ["anchor", "lock", "c1", "c2", "c3", "c4", "c5", "ext"].forEach(function (name, i) {
      var on = !!(o.gate & (1 << i));
      var sw = el("span", "dgate-sw" + (on ? " on" : " off"), name);
      sw.title = name + (on ? ": set" : ": clear");
      switches.appendChild(sw);
    });
    gateRow.appendChild(switches);
    lane.appendChild(gateRow);
    Object.keys(o.caps || {}).sort(function (a, b) { return Number(a) - Number(b); }).forEach(function (k) {
      var row = el("div", "dgate-row");
      row.appendChild(el("span", "dgate-label", "caps " + k + " = " + hex8v(o.caps[k])));
      var words = el("span", "dgate-words");
      for (var bit = 0; bit < 8; bit++) {
        if (o.caps[k] & (1 << bit)) {
          var w = (WORDBITS[k] || {})[bit];
          words.appendChild(el("span", "dgate-w fam-" + (w ? w.split(".")[0] : "unknown"), w || ("bit " + bit)));
        }
      }
      row.appendChild(words);
      lane.appendChild(row);
    });
    detail.appendChild(lane);

    // THE OWNERSHIP BLOCK: the face/edition chain an object hangs in —
    // a binary names its Impl (code.edition.bind), an Impl names its
    // Face (version.impl.bind); the block walks the chain and shows
    // the editions the face holds (the version ring), the binaries
    // the impl holds (the arch pairs) — the context the words spell
    var own = el("div", "downed");
    if (o.kind === "binary") {
      own.appendChild(el("h3", null, "ownership"));
      var bindW = (o.words || []).find(function (w) { return w.field === "edition.bind"; });
      var impl = bindW && state.by_id ? state.by_id[bindW.value] : null;
      if (impl) {
        own.appendChild(ownRow("Impl", impl.display + "  (#" + impl.id + ")", impl));
        var faceBind = (impl.words || []).find(function (w) {
          return w.family === "version.impl" && w.field === "bind";
        });
        var face = faceBind && state.by_id ? state.by_id[faceBind.value] : null;
        if (face) own.appendChild(ownRow("Face", face.display + "  (#" + face.id + ")", face));
        if (face) {
          var curW = (face.words || []).find(function (w) { return w.field === "current"; });
          var live = curW && state.by_id ? state.by_id[curW.value] : null;
          own.appendChild(ownRow("live edition",
            live ? (live.display + "  (#" + live.id + ")" + (impl && live.id === impl.id ? "  ← this" : "")) : "—",
            live));
        }
        var binPairs = (impl.words || []).filter(function (w) { return w.field === "binary.count"; });
        var count = binPairs.length ? binPairs[0].value : 0;
        var sibs = (impl.children || []).map(function (cid) { return state.by_id ? state.by_id[cid] : null; })
          .filter(function (s) { return s && s.kind === "binary"; });
        if (sibs.length) {
          var ul = el("div", "dosibs");
          sibs.forEach(function (s) {
            var row = el("div", "dosib");
            row.style.setProperty("--fam", famColor(s.family));
            var mark = s.id === o.id ? " ←" : "";
            row.appendChild(document.createTextNode((s.display || s.kind) + mark));
            row.addEventListener("click", function () { select(s, null); });
            ul.appendChild(row);
          });
          own.appendChild(el("div", "sub", "the binaries of this Impl (" + fmt(count) + ")"));
          own.appendChild(ul);
        }
      } else {
        own.appendChild(el("div", "sub", "no edition.bind word — a loose binary"));
      }
    }
    if (o.kind === "impl") {
      own.appendChild(el("h3", null, "ownership"));
      var fb = (o.words || []).find(function (w) {
        return w.family === "version.impl" && w.field === "bind";
      });
      var f = fb && state.by_id ? state.by_id[fb.value] : null;
      if (f) {
        own.appendChild(ownRow("Face", f.display + "  (#" + f.id + ")", f));
        var fc = (f.words || []).find(function (w) { return w.field === "count"; });
        own.appendChild(el("div", "sub",
          "editions: " + (fc ? fc.value : "—") +
          (f.path ? "  ·  " + f.path : "")));
      }
      var kids = (o.children || []).map(function (cid) { return state.by_id ? state.by_id[cid] : null; })
        .filter(function (s) { return s && (s.kind === "binary" || s.kind === "source" || s.kind === "header"); });
      if (kids.length) {
        var ul2 = el("div", "dosibs");
        kids.forEach(function (s) {
          var row = el("div", "dosib");
          row.style.setProperty("--fam", famColor(s.family));
          row.appendChild(document.createTextNode((s.display || s.kind) + (s.id === o.id ? " ←" : "")));
          row.addEventListener("click", function () { select(s, null); });
          ul2.appendChild(row);
        });
        own.appendChild(el("div", "sub", "the code objects of this edition"));
        own.appendChild(ul2);
      }
    }
    if (own.childNodes.length) detail.appendChild(own);

    // the words as family-colored rows (fetch the deep view)
    var wanted = o.off;
    getJSON("/api/band/" + state.bi + "/object/" + o.off).then(function (d) {
      if (!state.sel || state.sel.off !== wanted) return; // a newer selection won
      renderDeep(d);
    }, function (err) {
      if (!state.sel || state.sel.off !== wanted) return;
      detail.appendChild(el("div", "quirks show", "the deep view failed: " + err.message));
    });

    // re-render to move the selection marks
    renderSections();
    renderStrip();
    renderCrumbs();
  }

  function wordRow(w, clickable) {
    var r = el("div", "dword");
    r.style.setProperty("--fam", famColor(w.family));
    r.appendChild(el("span", "wf", w.family + "." + w.field));
    // THE MAGIC FACE: the stamp IS bytes (magic.md: 'rxf0bj!'
    // little endian) — the integer is meaningless to a reader; the
    // word shows HEX (the honest word face) + the ASCII spelling
    var v;
    if (w.family === "magic" && w.field === "value") {
      // JS >> is a SIGNED 32-bit shift — a u64 magic breaks it;
      // BigInt does the honest byte view
      var big = BigInt(w.value);
      var bytes = [];
      for (var i = 0n; i < 8n; i++) bytes.push(Number((big >> (8n * i)) & 0xFFn));
      var ascii = "";
      var printable = true;
      bytes.forEach(function (b) {
        if (b >= 32 && b < 127) ascii += String.fromCharCode(b);
        else if (b === 0) { /* the null pad rides silent */ }
        else printable = false;
      });
      var hex = big.toString(16).padStart(16, "0");
      v = el("span", "wv magic-face");
      v.appendChild(el("code", null, "0x" + hex));
      if (printable && ascii) {
        v.appendChild(document.createTextNode("  \u201c" + ascii + "\u201d"));
      }
      v.title = hex + " \u2014 the stamp spells " + (printable && ascii ? ascii : "(not printable)") + " (little endian)";
    } else {
      v = el("span", "wv", fmt(w.value));
    }
    if (clickable && w.target) {
      v.classList.add("link");
      v.title = (w.path || w.family + "." + w.field) + " → " + (w.target.path || "#" + w.value);
      v.addEventListener("click", function () { jumpTo(w.target.off); });
    } else if (w.label) {
      v.title = w.label;
      v.appendChild(document.createTextNode(" (" + w.label + ")"));
    }
    r.appendChild(v);
    r.appendChild(el("span", "wp", w.place === null || w.place === undefined ? "" : "@" + fmt(w.place)));
    return r;
  }

  function renderDeep(d) {
    var detail = $("detail");
    // THE VERSION BLOCK: what the version words spell, as UI — the
    // Face row (head, count, current), the Impl ring (prev, next),
    // the edition question answered at a glance
    var fam = {};
    (d.refs || []).forEach(function (w) { fam[w.family + "." + w.field] = w.value; });
    var vrows = [];
    var hasFace = fam["version.face.head"] !== undefined || fam["version.face.current"] !== undefined;
    var hasImpl = fam["version.impl.bind"] !== undefined || fam["version.impl.prev"] !== undefined;
    if (hasFace) {
      vrows.push(["edition line", [
        "head #" + (fam["version.face.head"] !== undefined ? fam["version.face.head"] : "—"),
        fam["version.face.count"] !== undefined ? fam["version.face.count"] + (fam["version.face.count"] === 1 ? " edition" : " editions") : "",
        "live #" + (fam["version.face.current"] !== undefined ? fam["version.face.current"] : "—")
      ].filter(Boolean).join("  ·  ")]);
    }
    if (hasImpl && fam["version.impl.prev"] !== undefined) {
      vrows.push(["edition ring", "prev #" + fam["version.impl.prev"] +
        (fam["version.impl.next"] !== undefined ? "  ·  next #" + fam["version.impl.next"] : "") +
        (fam["version.impl.prev"] === (d.id !== null ? d.id : fam["identity.me"]) ? "  ·  the only edition" : "")]);
    }
    if (vrows.length) {
      var vblock = el("div", "dwords vblock");
      vrows.forEach(function (vr) {
        var r = el("div", "dword");
        r.style.setProperty("--fam", "var(--caps-fam-version)");
        r.appendChild(el("span", "wf", vr[0]));
        var vs = el("span", "wv", vr[1]);
        vs.style.color = "var(--caps-fam-version)";
        r.appendChild(vs);
        r.appendChild(el("span", "wp", ""));
        vblock.appendChild(r);
      });
      detail.appendChild(vblock);
    }
    // the words (family-colored rows, refs clickable) — COUNT words
    // that produce pair lists are SKIPPED here: the pairs section
    // below carries their payload (the count is the pairs' header,
    // showing both doubles the same fact)
    // the count words whose pair lists are shown below: skip them here
    var COUNT_STEMS = { bases: "inherit.bases.count", includes: "code.include.count",
                        binaries: "code.binary.count", aliases: "code.alias.count",
                        fields: "layout.field.count" };
    var countShown = {};
    (d.pairs || []).forEach(function (p) {
      var stem = COUNT_STEMS[p.field];
      if (stem) countShown[stem] = true;
    });
    var h = el("h3", null, "words");
    detail.appendChild(h);
    var words = el("div", "dwords");
    var kept = (d.refs || []).filter(function (w) {
      return !countShown[w.family + "." + w.field];
    });
    if (!(d.refs || []).length) {
      words.appendChild(el("div", "sub", "no words — a bare object"));
    } else if (!kept.length) {
      words.appendChild(el("div", "sub", "every word is a count — the pairs below carry them"));
    }
    kept.forEach(function (w) { words.appendChild(wordRow(w, true)); });
    detail.appendChild(words);

    // the pair lists
    if (d.pairs && d.pairs.length) {
      detail.appendChild(el("h3", null, "pairs"));
      var pw = el("div", "dwords");
      d.pairs.forEach(function (p) {
        p.values.slice(0, 24).forEach(function (v, i) {
          var r = el("div", "dword");
          r.style.setProperty("--fam", famColor(p.family));
          // pair entries are words: every value is 8 bytes; in a
          // two-word pair (bases, fields, binaries, aliases) the
          // FIRST word of each entry gets the entry label, the rest
          // stay plain ids
          var perPair = p.per_pair || 1;
          var idx = perPair > 1 ? Math.floor(i / perPair) : i;
          r.appendChild(el("span", "wf", p.family + "." + p.field + "[" + idx + "]" + (perPair > 1 && i % perPair === 0 ? "" : "·" + (i % perPair))));
          var vs = el("span", "wv", fmt(v));
          if (p.width === 8) {
            // the arch word of a binary pair gets the label, the rest a jump
            if (p.field === "binaries" && perPair === 2 && i % 2 === 0) {
              vs.appendChild(document.createTextNode(" (" + (ARCH_IDS[v] || "arch " + v) + ")"));
            } else {
              vs.classList.add("link");
              vs.addEventListener("click", (function (vv) { return function () { jumpToId(vv); }; })(v));
            }
          }
          r.appendChild(vs);
          r.appendChild(el("span", "wp", ""));
          pw.appendChild(r);
        });
        if (p.values.length > 24) {
          pw.appendChild(el("div", "sub", "… " + (p.values.length - 24) + " more"));
        }
      });
      detail.appendChild(pw);
    }

    // the name bytes
    if (d.name_bytes) {
      detail.appendChild(el("h3", null, "name bytes"));
      detail.appendChild(el("div", "ptext", d.name_bytes));
    }

    // the payload
    detail.appendChild(el("h3", null, "payload — " + fmt(d.payload_len) + " B"));
    // the seal chip: sizes on ONE line, the unpacked answer on the next —
    // no mid-word knick; the numbers stay together
    if (d.sealed) {
      var chip = el("span", "bstatus real seal-chip");
      chip.appendChild(document.createTextNode("sealed " + (d.sealed.law || "LZ4").toUpperCase()));
      chip.appendChild(el("span", "seal-n", fmt(d.sealed.sealed_len) + " B"));
      chip.appendChild(document.createTextNode("→"));
      chip.appendChild(el("span", "seal-n", fmt(d.sealed.original_len) + " B"));
      chip.appendChild(document.createTextNode("unpacked"));
      detail.lastChild.appendChild(chip);
    }
    if (d.payload_text) {
      // a source/header payload renders SYNTAX HIGHLIGHTED: the payload
      // is C text (the floor's own unit texts) — reuse the docs' rx lexer
      // law? no: this is C. A tiny C highlighter in the house colors:
      // comments, keywords, strings, numbers — the docs' palette
      detail.appendChild(renderC(d.payload_text, d.off));
    }
    var dump = el("div", "dump");
    (d.payload_dump || []).forEach(function (r) {
      var line = el("div", "drow");
      line.appendChild(el("span", "doff", hex8(r.off)));
      line.appendChild(el("span", "dhex", r.hex));
      line.appendChild(el("span", "dasc", r.ascii));
      dump.appendChild(line);
    });
    detail.appendChild(dump);

    // THE DOCS BLOCK (round V2 — the reverse direction): the docs
    // bound to THIS object — its docstring, the notes of its block
    // in bag order, the chapters anchored to it (through the
    // import children's type.face). Clicking a doc opens its text.
    if (d.docs && d.docs.length) {
      detail.appendChild(el("h3", null, "docs — " + fmt(d.docs.length)));
      var dwrap = el("div", "dosibs");
      d.docs.slice(0, 48).forEach(function (doc) {
        var chip = el("button", "doc-chip");
        chip.appendChild(el("span", "doc-kind " + doc.kind,
          doc.kind === "docstring" ? "doc" : doc.kind));
        chip.appendChild(document.createTextNode(docTitle(doc)));
        chip.title = (doc.chapter ? doc.chapter.path + " · " : "") +
          "the " + (doc.kind === "docstring" ? "docstring" : "note") +
          " bound to this object — click to read";
        (function (dd) {
          chip.addEventListener("click", function () { openDoc(dd); });
        })(doc);
        dwrap.appendChild(chip);
      });
      detail.appendChild(dwrap);
      if (d.docs.length > 48) {
        detail.appendChild(el("div", "sub", "… " + (d.docs.length - 48) + " more — the docs pane lists them all"));
      }
    }

    // THE MEMBERS BLOCK (round C2 — the membership law): a team's
    // bag holds member IDS — references, never adoptions. The tree
    // shows the member once, under its own parent; the team's detail
    // answers "who is in" with a chip row of clickable member Faces
    // (the same chip style as the docs block). A member that does
    // not resolve keeps the chip, unclickable — a quirk, the truth.
    if (d.members && d.members.length) {
      detail.appendChild(el("h3", null, "members — " + fmt(d.members.length)));
      var memb = el("div", "dcredits member-chips");
      d.members.forEach(function (m) {
        var chip = el("button", "member-chip");
        var label = (m.target && (m.target.name || m.target.path)) || "#" + m.id;
        chip.appendChild(document.createTextNode(label));
        if (m.target) {
          chip.title = (m.target.path || "#" + m.id) +
            " · the bag names this member — a reference, never an adoption (the member hangs under its own parent)";
          (function (t) {
            chip.addEventListener("click", function () { jumpTo(t.off); });
          })(m.target);
        } else {
          chip.title = "#" + m.id + " — the member does not resolve (a quirk: the bag names band truth)";
        }
        memb.appendChild(chip);
      });
      detail.appendChild(memb);
    }

    // THE PLACEHOLDER BLOCK (round V3 — the placeholder mint, P2A):
    // the owner word (alloc.placeholder.owner) flags the series
    // member — the chip 'placeholder — owned by register <id>'
    // names the owner, clickable; the register's own deep view
    // answers its series as a chip row (hold.inst.head/count read
    // whole, every member clickable — the bilateral law, the
    // placeholder names the register back).
    if (d.placeholder) {
      var pWrap = el("div", "dcredits placeholder-chips");
      var pChip = el("button", "placeholder-owner-chip");
      var ownerLabel = "placeholder — owned by register " +
        (d.placeholder_owner === null || d.placeholder_owner === undefined ? "—" : "#" + d.placeholder_owner);
      pChip.appendChild(document.createTextNode(ownerLabel));
      if (d.placeholder_owner_target) {
        pChip.title = (d.placeholder_owner_target.path || "#" + d.placeholder_owner) +
          " · alloc.placeholder.owner — the register that owns this series member (click for the register)";
        (function (t) {
          pChip.addEventListener("click", function () { jumpTo(t.off); });
        })(d.placeholder_owner_target);
      } else {
        pChip.title = "#" + d.placeholder_owner + " — the owner does not resolve (a quirk: the owner word is band truth)";
        pChip.disabled = true;
      }
      pWrap.appendChild(pChip);
      detail.appendChild(el("h3", null, "placeholder"));
      detail.appendChild(pWrap);
    }
    if (d.series && d.series.length) {
      detail.appendChild(el("h3", null, "series — " + fmt(d.series.length)));
      var sWrap = el("div", "dcredits series-chips");
      d.series.forEach(function (s) {
        var chip = el("button", "series-chip");
        var label = (s.target && (s.target.name || s.target.path)) || "#" + s.id;
        chip.appendChild(document.createTextNode(label));
        if (s.off !== null && s.off !== undefined) {
          chip.title = (s.path || "#" + s.id) +
            " · the register's placeholder series (hold.inst.head/count — click for the member)";
          (function (offv) {
            chip.addEventListener("click", function () { jumpTo(offv); });
          })(s.off);
        } else {
          chip.title = "#" + s.id + " — the member does not resolve (a quirk: the words are band truth)";
          chip.disabled = true;
        }
        sWrap.appendChild(chip);
      });
      detail.appendChild(sWrap);
    }

    // THE CREDITS BLOCK (credit.md — the list seat of
    // access.control.list): the pairs the credit object holds, as
    // clickable actor chips — 'rouven — author', the team chip
    // 'core'. Attribution, never authorization: the block shows
    // exactly what the pairs say, and nothing consults it to allow.
    if (d.credits && d.credits.length) {
      detail.appendChild(el("h3", null, "credits"));
      var cred = el("div", "dcredits");
      d.credits.forEach(function (c) {
        var chip = el("button", "credit-chip");
        var label = (c.actor_name || "#" + c.actor_id) +
          " — " + (c.role_word || "role " + c.role);
        chip.appendChild(document.createTextNode(label));
        if (c.target) {
          chip.title = (c.target.path || "#" + c.actor_id) +
            " · the credit names this actor";
          (function (t) {
            chip.addEventListener("click", function () { jumpTo(t.off); });
          })(c.target);
        } else {
          chip.title = "#" + c.actor_id + " — the actor does not resolve (a quirk: attribution is band truth)";
        }
        cred.appendChild(chip);
      });
      detail.appendChild(cred);
    }

    // the raw object bytes, the regions highlighted in the note
    detail.appendChild(el("h3", null, "raw object — " + fmt(d.len) + " B"));
    var note = [];
    Object.keys(d.regions).forEach(function (k) {
      note.push(k + " [" + d.regions[k][0] + "…" + d.regions[k][1] + "]");
    });
    detail.appendChild(el("div", "sub", note.join("  ·  ")));
    var rdump = el("div", "dump");
    (d.raw_dump || []).forEach(function (r) {
      var line = el("div", "drow");
      line.appendChild(el("span", "doff", hex8(r.off)));
      line.appendChild(el("span", "dhex", r.hex));
      line.appendChild(el("span", "dasc", r.ascii));
      rdump.appendChild(line);
    });
    detail.appendChild(rdump);
  }

  var ARCH_IDS = { 40: "x86_64", 41: "aarch64", 42: "wasm32" };
  // S5: the arch COLOR stays (the kind string is gone) — the tint rides
  // the face-type detection, the same copper the docs' seed swatch wore
  var ARCH_COLOR = "#ca8a04";
  function hex8(n) { return ("0000000" + n.toString(16)).slice(-8); }
  function hex8v(n) { return ("0" + (n & 0xFF).toString(16)).slice(-2); }

  function ownRow(label, value, target) {
    var r = el("div", "downrow");
    r.appendChild(el("span", "wf", label));
    var v = el("span", "wv", value);
    if (target) {
      v.classList.add("link");
      v.addEventListener("click", function () { select(target, null); });
    }
    r.appendChild(v);
    return r;
  }

  function jumpTo(off) {
    var g = state.graph;
    if (!g) return;
    var o = null;
    g.objects.forEach(function (x) { if (x.off === off) o = x; });
    if (o) select(o, null);
  }
  function jumpToId(id) {
    var g = state.graph;
    if (!g) return;
    var o = null;
    g.objects.forEach(function (x) { if (x.id === id) o = x; });
    if (o) select(o, null);
  }

  // ---- the C source highlighter (the payload text of sources/headers) ----

  var C_KEYWORDS = ("if else return while for do break continue static const "
    + "void int char unsigned signed long short float double size_t uint8_t uint16_t "
    + "uint32_t uint64_t int8_t int16_t int32_t int64_t bool struct enum typedef "
    + "union extern inline switch case default goto sizeof").split(" ");

  function renderC(text, off) {
    var pre = el("pre", "ptext csrc");
    // tokenize: comments, strings, preprocessor, keywords, numbers
    var re = /(\/\*[\s\S]*?\*\/)|(\/\/[^\n]*)|("(?:[^"\\\n]|\\.)*")|(#\w+[^\n]*)|(\b[A-Za-z_]\w*\b)|(\b0x[0-9A-Fa-f]+\b|\b\d+\b)|([{}()\[\];,.<>=+\-*/%!&|~^:?]+)/g;
    var m, last = 0;
    function put(cls, s) {
      var sp = el("span", cls, s);
      pre.appendChild(sp);
    }
    while ((m = re.exec(text)) !== null) {
      if (m.index > last) put("", text.slice(last, m.index));
      if (m[1] || m[2]) put("cc", m[1] || m[2]);
      else if (m[3]) put("cs", m[3]);
      else if (m[4]) put("cp", m[4]);
      else if (m[5]) put(C_KEYWORDS.indexOf(m[5]) >= 0 ? "ck" : "", m[5]);
      else if (m[6]) put("cn", m[6]);
      else if (m[7]) put("co", m[7]);
      last = m.index + m[0].length;
    }
    if (last < text.length) put("", text.slice(last));
    return pre;
  }

  // ---- the breadcrumbs ------------------------------------------------------------

  function renderCrumbs() {
    var c = $("crumbs");
    c.innerHTML = "";
    var g = state.graph;
    if (!g) return;
    var o = state.sel;
    if (!o) {
      c.appendChild(el("span", "crumb", fmt(g.objects.length) + " objects — select one"));
      return;
    }
    // the tree path: the chain of parents (the clickable jumps)
    var chain = [];
    var byId = {};
    g.objects.forEach(function (x) { if (x.id !== null && x.id !== undefined) byId[x.id] = x; });
    var cur = o;
    var guard = 0;
    while (cur && guard++ < 64) {
      chain.unshift(cur);
      cur = cur.parent !== null && cur.parent !== undefined ? byId[cur.parent] : null;
    }
    chain.forEach(function (node, i) {
      if (i > 0) c.appendChild(el("span", "sep", "›"));
      var crumb = el("span", "crumb" + (i === chain.length - 1 ? " here" : ""),
        node.display || node.kind);
      (function (n) {
        crumb.addEventListener("click", function () { select(n, null); });
      })(node);
      c.appendChild(crumb);
    });
    // the ring/version neighbors (prev/next/current when present)
    var ring = o.ring || {};
    [["impl_prev", "‹prev"], ["impl_next", "next›"]].forEach(function (kv) {
      if (ring[kv[0]] !== null && ring[kv[0]] !== undefined) {
        var nb = el("span", "crumb", kv[1]);
        nb.addEventListener("click", function () { jumpToId(ring[kv[0]]); });
        c.appendChild(el("span", "sep", "·"));
        c.appendChild(nb);
      }
    });
  }

  // ---- the legend -------------------------------------------------------------------

  function renderLegend() {
    var l = $("legend");
    l.innerHTML = "";
    var kinds = {};
    (state.graph ? state.graph.objects : []).forEach(function (o) {
      kinds[o.kind] = (kinds[o.kind] || 0) + 1;
    });
    Object.keys(kinds).forEach(function (k) {
      var li = el("span", "li");
      var fam = kindFam(k);
      var i = el("i");
      i.style.background = famCss(famColor(fam));
      li.appendChild(i);
      li.appendChild(document.createTextNode(k + " " + kinds[k]));
      l.appendChild(li);
    });
    // S5 — the architecture swatch: the arch kind string is gone; the
    // COLOR rides the face-type detection and the legend keeps naming
    // the architecture (a tint of the objects the tag marks)
    var archN = (state.graph ? state.graph.objects : []).filter(function (o) { return o.arch; }).length;
    if (archN) {
      var li = el("span", "li");
      var i = el("i");
      i.style.background = ARCH_COLOR;
      li.appendChild(i);
      li.appendChild(document.createTextNode("architecture " + archN));
      l.appendChild(li);
    }
    ["root", "core", "original", "state", "temp"].forEach(function (s) {
      var li = el("span", "li");
      var i = el("i");
      i.style.background = secColor(s);
      i.style.opacity = "0.5";
      li.appendChild(i);
      li.appendChild(document.createTextNode("section " + s));
      l.appendChild(li);
    });
  }

  function kindFam(kind) {
    return {
      root: "world", module: "bag", face: "version", impl: "version",
      source: "source", header: "include", item: "item", binary: "code",
      border: "border", index: "index", value: "ring", object: "identity", bare: "identity"
    }[kind] || "identity";
  }

  // ---- the quirks bar -----------------------------------------------------------------

  function renderQuirks() {
    var q = $("quirks");
    var list = state.graph ? (state.graph.quirks || []) : [];
    if (!list.length) { q.className = "quirks"; q.textContent = ""; return; }
    q.className = "quirks show";
    q.textContent = "quirks: " + list.join("  ·  ");
  }

  // ---- the docs browse (round V2) -------------------------------------------

  // THE DOCS PANE: the band's own documentation reads in place —
  // the chapters, docstrings and notes the lowering laid as band
  // objects, listed with their anchors. Clicking a doc opens its
  // text in the detail pane (a sealed payload unseals, the chip
  // names the law); clicking an anchor opens the object's detail.
  // The object's own detail carries the reverse block: the docs
  // bound to it. Both directions navigate through the SAME
  // graph objects — the doc entry holds ids, the pane resolves.

  function docTitle(d) {
    // the list line: the doc's own first sentence, or the kind
    var t = (d.text || "").trim();
    if (t) {
      var head = t.split("\n")[0];
      return head.length > 90 ? head.slice(0, 90) + "…" : head;
    }
    return d.kind + " · " + fmt(d.payload_len) + " B";
  }

  function renderDocs() {
    var pane = $("docsPane");
    var list = $("docsList");
    list.innerHTML = "";
    var docs = state.docs || [];
    $("docsCount").textContent = docs.length ?
      fmt(docs.length) + " entries" : "";
    if (!docs.length) {
      list.appendChild(el("div", "empty",
        "no documentation objects on this band — the lowering lays docstrings and notes as objects (language.md)"));
      return;
    }
    // group by chapter (the docs tree's own modules), the
    // chapter-less entries in walk order under "the band"
    var groups = {};
    var order = [];
    docs.forEach(function (d) {
      var key = d.chapter ? (d.chapter.path || d.chapter.name) : "";
      if (!groups[key]) { groups[key] = []; order.push(key); }
      groups[key].push(d);
    });
    order.forEach(function (key) {
      if (key) {
        var head = el("div", "docs-chapter");
        var ch = docs.find(function (d) { return d.chapter && (d.chapter.path || d.chapter.name) === key; });
        head.appendChild(el("span", "docs-chapter-name", key.split(".").pop()));
        head.appendChild(el("span", "docs-chapter-path", key));
        if (ch && ch.chapter) {
          (function (cid) {
            head.addEventListener("click", function () { jumpToId(cid); });
            head.title = "the chapter module — click for its object";
          })(ch.chapter.id);
        }
        list.appendChild(head);
      }
      groups[key].forEach(function (d) { list.appendChild(docRow(d)); });
    });
  }

  function docRow(d) {
    var row = el("div", "doc-row" + (state.openDoc && state.openDoc.id === d.id ? " sel" : ""));
    var tag = el("span", "doc-kind " + d.kind, d.kind === "docstring" ? "doc" : d.kind);
    row.appendChild(tag);
    var main = el("span", "doc-main");
    main.appendChild(el("span", "doc-title", docTitle(d)));
    // the anchor chip: the object the doc documents — click opens it
    if (d.anchor) {
      var chip = el("span", "doc-anchor");
      chip.appendChild(document.createTextNode("⌁ " + (d.anchor.path || "#" + d.anchor_id)));
      (function (a) {
        chip.addEventListener("click", function (ev) {
          ev.stopPropagation();
          jumpTo(a.off);
        });
        chip.title = "the anchor — the object this doc documents (click for its detail)";
      })(d.anchor);
      main.appendChild(chip);
    }
    row.appendChild(main);
    var meta = el("span", "doc-meta");
    if (d.sealed) {
      meta.appendChild(el("span", "seal-mini",
        (d.sealed.law || "lz4").toUpperCase() + " " + fmt(d.sealed.sealed_len) + "→" + fmt(d.sealed.original_len) + " B"));
    } else {
      meta.textContent = fmt(d.payload_len) + " B";
    }
    row.appendChild(meta);
    row.addEventListener("click", function () { openDoc(d); });
    return row;
  }

  function openDoc(d) {
    state.openDoc = d;
    // the detail pane becomes the doc's reading surface: the text
    // preformatted (viewer.css styles .ptext — no external
    // highlighter), the seal chip when the payload rode sealed
    var detail = $("detail");
    detail.innerHTML = "";
    detail.appendChild(el("h2", null,
      (d.kind === "docstring" ? "doc" : d.kind) + " — " + docTitle(d)));
    var sub = el("div", "sub");
    var kindTag = el("span", "klabel", d.kind);
    kindTag.style.setProperty("--fam", "var(--caps-fam-source)");
    sub.appendChild(kindTag);
    sub.appendChild(document.createTextNode((d.path || "") + "  "));
    detail.appendChild(sub);
    var meta = el("div", "dmeta");
    [
      ["id", d.id === null || d.id === undefined ? "—" : String(d.id)],
      ["anchor", d.anchor ? (d.anchor.path || "#" + d.anchor_id) : "—"],
      ["chapter", d.chapter ? (d.chapter.path || "—") : "—"],
      ["payload", fmt(d.payload_len) + " B"]
    ].forEach(function (kv) {
      meta.appendChild(el("div", null, kv[0] + ": ")).appendChild(el("b", null, kv[1]));
    });
    detail.appendChild(meta);
    // the anchor line: clickable both ways (doc -> anchor, and the
    // chapter's imports -> the door Faces they name)
    if (d.anchor) {
      var own = el("div", "downed");
      own.appendChild(el("h3", null, "anchor"));
      own.appendChild(ownRow("documents",
        (d.anchor.path || "#" + d.anchor_id) + "  (#" + d.anchor_id + ")",
        state.by_id ? state.by_id[d.anchor_id] : null));
      if (d.imports && d.imports.length) {
        own.appendChild(el("div", "sub", "the chapter's door links"));
        var ul = el("div", "dosibs");
        d.imports.forEach(function (imp) {
          var row = el("div", "dosib");
          row.appendChild(document.createTextNode(
            (imp.name || "?") + " → " + (imp.target ? (imp.target.path || "#" + imp.face_id) : "#" + imp.face_id)));
          if (imp.target) {
            (function (t) { row.addEventListener("click", function () { jumpTo(t.off); }); })(imp.target);
            row.title = "the import refers — never a copy (click for the door)";
          }
          ul.appendChild(row);
        });
        own.appendChild(ul);
      }
      detail.appendChild(own);
    }
    // the text: monospace pre, light styling (viewer.css); a sealed
    // payload shows the seal chip in the house style
    detail.appendChild(el("h3", null, "text — " + fmt(d.payload_len) + " B"));
    if (d.sealed) {
      var chip = el("span", "bstatus real seal-chip");
      chip.appendChild(document.createTextNode("sealed " + (d.sealed.law || "LZ4").toUpperCase()));
      chip.appendChild(el("span", "seal-n", fmt(d.sealed.sealed_len) + " B"));
      chip.appendChild(document.createTextNode("→"));
      chip.appendChild(el("span", "seal-n", fmt(d.sealed.original_len) + " B"));
      chip.appendChild(document.createTextNode("unpacked"));
      detail.lastChild.appendChild(chip);
    }
    if (d.text) {
      detail.appendChild(el("pre", "ptext doctext", d.text));
    } else {
      detail.appendChild(el("div", "sub",
        "the payload is not text — open the object's detail for the hex dump"));
    }
    renderDocs(); // move the selection mark
  }

  // ---- the watch ------------------------------------------------------------------------

  function pollWatch() {
    if (!state.watch || !state.bands.length) return;
    getJSON("/api/band/" + state.bi + "/mtime").then(function (m) {
      if (m.mtime !== state.mtime) {
        state.mtime = m.mtime;
        loadGraph(state.bi);
      }
    }).catch(function () { /* the band file went away: the next poll retries */ });
  }

  // ---- render all -------------------------------------------------------------------------

  function setStatus(t) { $("status").textContent = t; }

  function renderAll() {
    applySearch();
    renderQuirks();
    renderLegend();
    renderSections();
    renderStrip();
    renderCrumbs();
    renderTree();
  }

  // ---- the module tree ---------------------------------------------------------------

  function renderTree() {
    var root = $("tree");
    root.innerHTML = "";
    var g = state.graph;
    if (!g || !g.objects.length) {
      root.appendChild(el("div", "empty", "no band loaded"));
      return;
    }
    var treeRoot = g.objects.find(function (o) { return o.kind === "root"; });
    if (!treeRoot) {
      root.appendChild(el("div", "empty", "no root object"));
      return;
    }
    root.appendChild(treeNode(treeRoot, 0));
  }

  function treeNode(o, depth) {
    var node = el("div", "tree-node");
    node.style.setProperty("--depth", depth);
    var row = el("div", "tree-row");
    var kids = (o.children || []).map(function (cid) { return state.by_id[cid]; })
      .filter(Boolean);
    var open = !!(state.openNodes[o.id] || (state.autocollapse && false));
    // under autocollapse the selected branch stays open (select() sets it);
    // everything else renders collapsed unless explicitly opened
    var toggle = el("span", "tree-toggle", kids.length ? (open ? "▾" : "▸") : "·");
    row.appendChild(toggle);
    // V3 — THE ID ROUTE: an id-routed child shows the id where the
    // name would be (the hash route, never a name collision); the
    // label the route replaced rides the tooltip
    var labelText = o.display || o.kind;
    if (o.id_routed) {
      labelText = "#" + o.id;
      // the route label names what the child is (the kind or the
      // colliding name): keep it readable after the id
      if (o.route_label) labelText = "#" + o.id + " · " + o.route_label;
    }
    var label = el("span", "tree-label", labelText);
    if (o.id_routed) label.classList.add("id-routed");
    label.style.setProperty("--fam", famColor(o.family));
    if (o.arch) label.style.setProperty("--arch", ARCH_COLOR);
    if (state.sel && state.sel.id === o.id) row.classList.add("sel");
    if (state.hits[o.off]) label.classList.add("hit");
    row.appendChild(label);
    if (kids.length) {
      row.classList.add("has-kids");
      row.addEventListener("click", function (ev) {
        if (ev.target === toggle) {
          if (state.openNodes[o.id]) delete state.openNodes[o.id];
          else state.openNodes[o.id] = true;
          renderTree();
        } else {
          select(o, row);
        }
      });
    } else {
      row.addEventListener("click", function () { select(o, row); });
    }
    node.appendChild(row);
    if (open && kids.length) {
      var branch = el("div", "tree-branch");
      kids.forEach(function (kid) { branch.appendChild(treeNode(kid, depth + 1)); });
      node.appendChild(branch);
    }
    return node;
  }

  // ---- the wiring --------------------------------------------------------------------------

  $("bandsel").addEventListener("change", function () { loadGraph(Number(this.value)); });

  $("search").addEventListener("input", function () {
    state.search = this.value;
    renderAll();
  });
  $("search").addEventListener("keydown", function (ev) {
    if (ev.key === "Enter") {
      // jump to the first hit
      var g = state.graph;
      if (!g) return;
      var first = null;
      g.objects.forEach(function (o) { if (!first && state.hits[o.off]) first = o; });
      if (first) {
        state.search = this.value;
        select(first, null);
        var row = document.querySelector(".row.sel, .tile.sel");
        if (row && row.scrollIntoView) row.scrollIntoView({ block: "center" });
      }
    }
  });

  $("watch").addEventListener("change", function () { state.watch = this.checked; });

  // the docs browse toggle (round V2): the pane slides over the
  // sections pane; the graph already carries the entries
  $("docsbtn").addEventListener("click", function () {
    state.docsOpen = true;
    $("docsPane").classList.add("open");
    renderDocs();
  });
  $("docsClose").addEventListener("click", function () {
    state.docsOpen = false;
    state.openDoc = null;
    $("docsPane").classList.remove("open");
  });
  $("autocollapse").addEventListener("change", function () {
    state.autocollapse = this.checked;
    if (state.autocollapse) {
      // close behind: only the selected node's branch survives
      state.openNodes = {};
      if (state.sel && state.sel.id !== null && state.sel.id !== undefined) {
        state.openNodes[state.sel.id] = true;
      }
    }
    renderTree();
  });

  $("sections").addEventListener("scroll", updateViewport);
  window.addEventListener("resize", function () { renderStrip(); });

  // the boot
  loadBands();
  setInterval(pollWatch, 1200);
})();
