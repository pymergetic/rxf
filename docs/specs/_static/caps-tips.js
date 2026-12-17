/* Hover tips for caps families and fields: what the bit gives, what it
 * is for, and which objects carry it. Content keys match the class and
 * cell names in the lanes and shapes. */
(() => {
  /**
   * @typedef {{ gives: string, use: string, who: string }} Tip
   * @typedef {Tip & { fields?: Record<string, Tip> }} FamTip
   */

  /** @type {Record<string, FamTip>} */
  const FAMILIES = {
    header: {
      gives: "Object header group on caps 1: type + reserve (header.*).",
      use: "What the object is, and optional prefix slack. Same shape is reusable.",
      who: "Almost every object; reserve is optional.",
    },
    type: {
      gives: "type — Face and/or Impl ids in the prefix (header).",
      use: "Face = stable catalog; Impl = pinned schema generation.",
      who: "Almost every object. A hole may leave it off.",
      fields: {
        face: {
          gives: "type.face — 8-byte Face id in the prefix.",
          use: "Stable type identity; schema via Face.current unless Impl is set.",
          who: "Everyday creates that name a Face.",
        },
        impl: {
          gives: "type.impl — 8-byte Impl id in the prefix.",
          use: "Pin a schema generation; Face via back link if face bit is off.",
          who: "Objects that must not drift with Face.current.",
        },
      },
    },
    body: {
      gives: "Object body group on caps 1: payload + trash (body.*).",
      use: "Live bytes and waste behind the object. Same shape is reusable.",
      who: "Any object that carries a payload and/or trash.",
    },
    payload: {
      gives: "body.payload — length, then that many bytes at the end of the object.",
      use: "The object’s own data: values, code, alloc tables, blobs.",
      who: "Values, alloc objects, native code, anything that carries bytes.",
      fields: {
        short: {
          gives: "body.payload.short — 1-byte length, then that many payload bytes.",
          use: "Payloads up to 255 bytes.",
          who: "Small values and short blobs.",
        },
        long: {
          gives: "body.payload.long — 8-byte length, then that many payload bytes.",
          use: "Payloads larger than 255 bytes.",
          who: "Alloc tables, large values, code blobs.",
        },
      },
    },
    trash: {
      gives: "body.trash — length, then that many trash bytes after the object.",
      use: "Marks space that is no longer live (a hole, or in-place trash).",
      who: "Holes; objects that keep deleted payload in place.",
      fields: {
        short: {
          gives: "body.trash.short — 1-byte trash length.",
          use: "Small holes or short trash runs.",
          who: "Holes and small in-place deletes.",
        },
        long: {
          gives: "body.trash.long — 8-byte trash length.",
          use: "Large holes or long trash runs.",
          who: "Big holes and large in-place deletes.",
        },
      },
    },
    reserve: {
      gives: "A length, then that many spare bytes in the prefix.",
      use: "Header slack: grow small fields without moving words, while the reserve lasts.",
      who: "Optional on any object; not border.reserve (that is caps 6).",
      fields: {
        short: {
          gives: "A 1-byte reserve length, then that many spare prefix bytes.",
          use: "Up to 255 bytes of header slack.",
          who: "Objects that keep a little room in the prefix.",
        },
        long: {
          gives: "An 8-byte reserve length, then that many spare prefix bytes.",
          use: "Large header slack.",
          who: "Objects that reserve more than 255 prefix bytes.",
        },
      },
    },
    alloc: {
      gives: "Arena addressing group on caps 2: identity + index (alloc.*).",
      use: "Who the object is, and where ids stand in the band.",
      who: "Id-circle members; root and further alloc objects for the tables.",
    },
    identity: {
      gives: "alloc.identity — id, neighbours in the id circle, optional name.",
      use: "Stable references: find the object by id; walk oldest→newest; name it.",
      who: "Anything that must be pointed at by id or by name.",
      fields: {
        me: {
          gives: "alloc.identity.me — the object’s own id.",
          use: "Confirm which object these bytes are.",
          who: "Every object in the id circle.",
        },
        prev: {
          gives: "alloc.identity.prev — id before it in the circle.",
          use: "Walk the circle backwards (newer → older).",
          who: "Every object in the id circle.",
        },
        next: {
          gives: "alloc.identity.next — id after it in the circle.",
          use: "Walk the circle forwards (older → newer).",
          who: "Every object in the id circle.",
        },
        name_len: {
          gives: "alloc.identity.name_len — 1-byte length, then that many name bytes.",
          use: "A local name for paths and display.",
          who: "Named objects (modules, borders, types, …).",
        },
      },
    },
    version: {
      gives: "Face-edition group on caps 4: hub + rev + current + bind.",
      use: "Like tree: hub≈bag, rev≈item, bind≈link; current.impl is the live tip.",
      who: "Faces (hub, current); Impls (rev, bind).",
    },
    hub: {
      gives: "version.hub — Face end: head + count (like tree.bag).",
      use: "Enter edition history; size of the rev ring without walking it.",
      who: "Faces (type catalog entries).",
      fields: {
        head: {
          gives: "version.hub.head — id of the oldest / first Impl.",
          use: "Start a walk of the edition ring.",
          who: "Faces that keep history.",
        },
        count: {
          gives: "version.hub.count — how many Impls the rev ring holds.",
          use: "Know the size of history without walking it.",
          who: "Faces.",
        },
      },
    },
    rev: {
      gives: "version.rev — Impl end: prev / next in the edition ring.",
      use: "Walk editions sideways (older ↔ newer).",
      who: "Impl objects.",
      fields: {
        prev: {
          gives: "version.rev.prev — previous Impl in the ring.",
          use: "Walk editions backwards.",
          who: "Impls.",
        },
        next: {
          gives: "version.rev.next — next Impl in the ring.",
          use: "Walk editions forwards.",
          who: "Impls.",
        },
      },
    },
    current: {
      gives: "version.current — live Impl tip (own end before bind).",
      use: "Default type.impl for new creates; may lag the ring tip.",
      who: "Faces.",
      fields: {
        impl: {
          gives: "version.current.impl — id of the live Impl.",
          use: "Copied into type.impl at create; later moves do not retarget pins.",
          who: "Faces.",
        },
      },
    },
    bind: {
      gives: "version.bind — way back to the Face from an Impl.",
      use: "Recover the Face when an instance holds only type.impl.",
      who: "Impls.",
      fields: {
        face: {
          gives: "version.bind.face — id of the Face.",
          use: "Go from Impl to Face (isinstance / catalog).",
          who: "Impls.",
        },
      },
    },
    access: {
      gives: "Access group on caps 3: acl (allow + deny).",
      use: "Who may touch the object. Sits in front of tree on the same byte.",
      who: "Objects that need access control.",
    },
    acl: {
      gives: "access.acl — allow and deny masks.",
      use: "Gate reads and writes by capability bits.",
      who: "Objects that need access control.",
      fields: {
        allow: {
          gives: "access.acl.allow — a word of rights that are granted.",
          use: "Permit selected operations.",
          who: "Objects with an ACL.",
        },
        deny: {
          gives: "access.acl.deny — a word of rights that are refused.",
          use: "Block selected operations even if allowed elsewhere.",
          who: "Objects with an ACL.",
        },
      },
    },
    tree: {
      gives: "Module-tree group on caps 3: bag + item + link (tree.*).",
      use: "Containment and dotted paths. version mirrors this for editions.",
      who: "Anything that hangs in the module tree or holds children there.",
    },
    bag: {
      gives: "tree.bag — parent end: first child and count.",
      use: "Enter the module tree downward from a bag.",
      who: "Modules, types with fields, root, and other bags.",
      fields: {
        head: {
          gives: "tree.bag.head — id of the first child.",
          use: "Start the walk over the children.",
          who: "Bags.",
        },
        count: {
          gives: "tree.bag.count — how many children.",
          use: "Know the size of the item ring without walking it.",
          who: "Bags.",
        },
      },
    },
    item: {
      gives: "tree.item — sibling ring (prev / next).",
      use: "Walk containment sideways around an item ring.",
      who: "Named tree members: modules, types, fields, borders, …",
      fields: {
        prev: {
          gives: "tree.item.prev — previous sibling under the same bag.",
          use: "Walk the siblings backwards.",
          who: "Objects that hang in the tree.",
        },
        next: {
          gives: "tree.item.next — next sibling under the same bag.",
          use: "Walk the siblings forwards.",
          who: "Objects that hang in the tree.",
        },
      },
    },
    link: {
      gives: "tree.link — way up (parent), last tree word on caps 3.",
      use: "Go one level up; without at least one parent the edge has no return.",
      who: "Tree members; at least the head of each item ring.",
      fields: {
        parent: {
          gives: "tree.link.parent — id of the bag.",
          use: "Go one level up the tree.",
          who: "Objects that hang in the tree (or at least the head).",
        },
      },
    },
    band: {
      gives: "Band shell group on caps 6: border + world (band.*).",
      use: "Section the band and name this world. Magic stays its own family.",
      who: "Root (both ends); other borders (border only).",
    },
    magic: {
      gives: "A stamp word (caps 6 today; reusable elsewhere).",
      use: "Recognise a known image or layout at a glance.",
      who: "Usually the root; may stamp other objects later.",
      fields: {
        value: {
          gives: "magic.value — the stamp word.",
          use: "Compare against the expected magic when opening a band.",
          who: "Usually the root.",
        },
      },
    },
    index: {
      gives: "alloc.index — table from ids to absolute band offsets, linked in a ring.",
      use: "Find where an id stands; grow the table as ids are minted.",
      who: "Root (first table) and further alloc objects.",
      fields: {
        size: {
          gives: "alloc.index.size — how many id/offset pairs the table has room for.",
          use: "Capacity of this alloc object.",
          who: "Alloc objects (including the root).",
        },
        count: {
          gives: "alloc.index.count — how many pairs are in use.",
          use: "Know how full the table is.",
          who: "Alloc objects (including the root).",
        },
        prev: {
          gives: "alloc.index.prev — band offset of the previous alloc object in the ring.",
          use: "Walk the alloc-object ring backwards.",
          who: "Alloc objects (including the root).",
        },
        next: {
          gives: "alloc.index.next — band offset of the next alloc object in the ring.",
          use: "Walk the alloc-object ring forwards.",
          who: "Alloc objects (including the root).",
        },
      },
    },
    border: {
      gives: "band.border — weight and reserve for a section boundary (caps 6).",
      use: "Order the band by sections; keep free room; decide compaction.",
      who: "Borders and the root (heaviest). Needs the first extension.",
      fields: {
        weight: {
          gives: "band.border.weight — the weight of this border.",
          use: "Sort borders heaviest first; place the section it ends.",
          who: "Borders (root has the highest).",
        },
        reserve: {
          gives: "band.border.reserve — wanted free room in front of the border.",
          use: "Section-local pull; world.density is the general policy.",
          who: "Borders (root usually 0: nothing stands in front).",
        },
      },
    },
    world: {
      gives: "band.world — physical band, mint, density, last border (caps 6).",
      use: "Locate the band in memory; mint ids; tightness; closing border.",
      who: "The root alone.",
      fields: {
        offset: {
          gives: "band.world.offset — physical address of the first band byte.",
          use: "Physical address = world.offset + absolute band offset.",
          who: "The root.",
        },
        size: {
          gives: "band.world.size — size of the band in bytes.",
          use: "Know how much room the band may use.",
          who: "The root.",
        },
        mint: {
          gives: "band.world.mint — the next fresh id.",
          use: "Count upward for new ids; still checked against the alloc tables.",
          who: "The root.",
        },
        density: {
          gives: "band.world.density — how tight the band stays in general.",
          use: "Global policy; each border’s reserve still pulls its own section.",
          who: "The root.",
        },
        end: {
          gives: "band.world.end — id of the last border.",
          use: "Guarantee a closing border and find it without a weight scan.",
          who: "The root (root itself is the heaviest / opening border).",
        },
      },
    },
  };

  /** @type {Record<string, Tip>} */
  const GATE = {
    anchor: {
      gives: "Always set: this byte is a gate, not an extension.",
      use: "Tell gate and extension bytes apart.",
      who: "Every object header.",
    },
    lock: {
      gives: "The object’s lock bit.",
      use: "Writers take it for the time of a mutating door.",
      who: "Every object; doors usually take the root’s.",
    },
    "caps 1": {
      gives: "Turns on caps byte 1.",
      use: "header (type + reserve) and body (payload + trash) become available.",
      who: "Any object that needs those families.",
    },
    "caps 2": {
      gives: "Turns on caps byte 2.",
      use: "alloc (identity + index) becomes available.",
      who: "Objects in the id circle; root and alloc objects for the tables.",
    },
    "caps 3": {
      gives: "Turns on caps byte 3.",
      use: "access.acl and tree (bag, item, link) become available.",
      who: "Tree members, bags, objects with ACLs.",
    },
    "caps 4": {
      gives: "Turns on caps byte 4.",
      use: "version (hub, rev, current, bind) becomes available; bits 6–7 are free.",
      who: "Faces and Impls that keep edition history.",
    },
    "caps 5": {
      gives: "Turns on caps byte 5.",
      use: "Reserved for later everyday/chaos families; bits are free today.",
      who: "Nothing yet.",
    },
    ext: {
      gives: "An extension byte follows the caps.",
      use: "Switch caps 6–10: band (border, world), magic, and free bits.",
      who: "Root and borders; everyday objects skip it.",
    },
  };

  /** @type {HTMLElement | null} */
  let tipEl = null;

  const ensureTip = () => {
    if (tipEl) {
      return tipEl;
    }
    tipEl = document.createElement("div");
    tipEl.className = "caps-tip";
    tipEl.hidden = true;
    tipEl.setAttribute("role", "tooltip");
    document.body.appendChild(tipEl);
    return tipEl;
  };

  /**
   * @param {Tip} tip
   * @param {string} title
   */
  const render = (tip, title) => {
    const el = ensureTip();
    el.classList.remove("caps-tip--wire");
    el.innerHTML =
      `<div class="caps-tip__title"></div>` +
      `<div class="caps-tip__row"><span class="caps-tip__k">gives</span><span class="caps-tip__v"></span></div>` +
      `<div class="caps-tip__row"><span class="caps-tip__k">use</span><span class="caps-tip__v"></span></div>` +
      `<div class="caps-tip__row"><span class="caps-tip__k">who</span><span class="caps-tip__v"></span></div>`;
    const titleEl = el.querySelector(".caps-tip__title");
    const vals = el.querySelectorAll(".caps-tip__v");
    if (titleEl) {
      titleEl.textContent = title;
    }
    if (vals[0]) {
      vals[0].textContent = tip.gives;
    }
    if (vals[1]) {
      vals[1].textContent = tip.use;
    }
    if (vals[2]) {
      vals[2].textContent = tip.who;
    }
    el.hidden = false;
  };

  /**
   * @param {DocumentFragment} frag
   * @param {string} title
   */
  const renderWire = (frag, title) => {
    const el = ensureTip();
    el.classList.add("caps-tip--wire");
    el.replaceChildren();
    const titleEl = document.createElement("div");
    titleEl.className = "caps-tip__title";
    titleEl.textContent = `${title} · wire sample`;
    el.appendChild(titleEl);
    el.appendChild(frag);
    el.hidden = false;
  };

  const hide = () => {
    if (tipEl) {
      tipEl.hidden = true;
    }
  };

  /**
   * @param {HTMLElement} anchor
   */
  const place = (anchor) => {
    const el = ensureTip();
    const r = anchor.getBoundingClientRect();
    const tw = el.offsetWidth;
    const th = el.offsetHeight;
    let left = r.left + r.width / 2 - tw / 2;
    let top = r.bottom + 8;
    if (left < 8) {
      left = 8;
    }
    if (left + tw > window.innerWidth - 8) {
      left = window.innerWidth - 8 - tw;
    }
    if (top + th > window.innerHeight - 8) {
      top = r.top - th - 8;
    }
    el.style.left = `${Math.round(left)}px`;
    el.style.top = `${Math.round(top)}px`;
  };

  /**
   * @param {Element | null} node
   * @returns {string | null}
   */
  const famFromClass = (node) => {
    if (!node || !(node instanceof Element)) {
      return null;
    }
    for (const c of node.classList) {
      const m = /(?:^|--)((?:type|reserve|payload|trash|identity|version|hub|rev|current|bind|acl|bag|item|link|magic|index|alloc|border|world|band|tree|body|header))$/.exec(
        c,
      );
      if (m) {
        return m[1];
      }
    }
    return null;
  };

  /** @param {string} fam */
  const famTitle = (fam, field) => {
    const treeEnds = fam === "bag" || fam === "item" || fam === "link";
    const bodyEnds = fam === "payload" || fam === "trash";
    const allocEnds = fam === "identity" || fam === "index";
    const bandEnds = fam === "border" || fam === "world";
    const versionEnds =
      fam === "hub" || fam === "rev" || fam === "bind" || fam === "current";
    const accessEnds = fam === "acl";
    if (treeEnds && field) {
      return `tree.${fam}.${field}`;
    }
    if (treeEnds) {
      return `tree.${fam}`;
    }
    if (bodyEnds && field) {
      return `body.${fam}.${field}`;
    }
    if (bodyEnds) {
      return `body.${fam}`;
    }
    if (allocEnds && field) {
      return `alloc.${fam}.${field}`;
    }
    if (allocEnds) {
      return `alloc.${fam}`;
    }
    if (bandEnds && field) {
      return `band.${fam}.${field}`;
    }
    if (bandEnds) {
      return `band.${fam}`;
    }
    if (accessEnds && field) {
      return `access.${fam}.${field}`;
    }
    if (accessEnds) {
      return `access.${fam}`;
    }
    if (versionEnds && field) {
      return `version.${fam}.${field}`;
    }
    if (versionEnds) {
      return `version.${fam}`;
    }
    return field ? `${fam}.${field}` : fam;
  };

  /**
   * @param {Element} target
   * @returns {{ tip?: Tip, wire?: Node, title: string, anchor: HTMLElement } | null}
   */
  const resolve = (target) => {
    const shapeName = target.closest(".caps-shape__name");
    if (shapeName instanceof HTMLElement) {
      const shape = shapeName.closest(".caps-shape");
      const tpl = shape?.querySelector("template.caps-shape__wire");
      if (tpl instanceof HTMLTemplateElement && tpl.content.childNodes.length) {
        return {
          wire: tpl.content.cloneNode(true),
          title: (shapeName.textContent || "").trim() || "shape",
          anchor: shapeName,
        };
      }
    }

    const field = target.closest(".caps-lane__field");
    if (field instanceof HTMLElement) {
      const famNode = field.closest("[class*=caps-lane__fam--]");
      const fam = famFromClass(famNode);
      const name = (field.textContent || "").trim();
      if (fam && FAMILIES[fam]?.fields?.[name]) {
        return {
          tip: FAMILIES[fam].fields[name],
          title: famTitle(fam, name),
          anchor: field,
        };
      }
      if (fam && FAMILIES[fam]) {
        return { tip: FAMILIES[fam], title: famTitle(fam), anchor: field };
      }
    }

    const famBlock = target.closest("[class*=caps-lane__fam--]");
    if (famBlock instanceof HTMLElement) {
      const fam = famFromClass(famBlock);
      if (fam && FAMILIES[fam]) {
        return { tip: FAMILIES[fam], title: famTitle(fam), anchor: famBlock };
      }
    }

    const accessGroup = target.closest(".caps-lane__group--access");
    if (accessGroup instanceof HTMLElement && FAMILIES.access) {
      return { tip: FAMILIES.access, title: "access", anchor: accessGroup };
    }
    const treeGroup = target.closest(".caps-lane__group--tree");
    if (treeGroup instanceof HTMLElement && FAMILIES.tree) {
      return { tip: FAMILIES.tree, title: "tree", anchor: treeGroup };
    }
    const headerGroup = target.closest(".caps-lane__group--header");
    if (headerGroup instanceof HTMLElement && FAMILIES.header) {
      return {
        tip: FAMILIES.header,
        title: "header",
        anchor: headerGroup,
      };
    }
    const bodyGroup = target.closest(".caps-lane__group--body");
    if (bodyGroup instanceof HTMLElement && FAMILIES.body) {
      return {
        tip: FAMILIES.body,
        title: "body",
        anchor: bodyGroup,
      };
    }
    const allocGroup = target.closest(".caps-lane__group--alloc");
    if (allocGroup instanceof HTMLElement && FAMILIES.alloc) {
      return {
        tip: FAMILIES.alloc,
        title: "alloc",
        anchor: allocGroup,
      };
    }
    const bandGroup = target.closest(".caps-lane__group--band");
    if (bandGroup instanceof HTMLElement && FAMILIES.band) {
      return {
        tip: FAMILIES.band,
        title: "band",
        anchor: bandGroup,
      };
    }
    const versionGroup = target.closest(".caps-lane__group--version");
    if (versionGroup instanceof HTMLElement && FAMILIES.version) {
      return {
        tip: FAMILIES.version,
        title: "version",
        anchor: versionGroup,
      };
    }

    const shape = target.closest("[class*=caps-shape__tag--]");
    if (shape instanceof HTMLElement) {
      const fam = famFromClass(shape);
      if (fam && FAMILIES[fam]) {
        return { tip: FAMILIES[fam], title: famTitle(fam), anchor: shape };
      }
    }

    const tag = target.closest(".caps-tag");
    if (tag instanceof HTMLElement) {
      const fam = famFromClass(tag);
      if (fam && FAMILIES[fam]) {
        return { tip: FAMILIES[fam], title: famTitle(fam), anchor: tag };
      }
    }

    const objField = target.closest(".caps-obj__field");
    if (objField instanceof HTMLElement) {
      const text = (objField.textContent || "").trim();
      if (text === "current.impl" && FAMILIES.current?.fields?.impl) {
        return {
          tip: FAMILIES.current.fields.impl,
          title: "version.current.impl",
          anchor: objField,
        };
      }
      const m = /^([a-z]+)\.([a-z_]+)$/.exec(text);
      if (m && FAMILIES[m[1]]?.fields?.[m[2]]) {
        return {
          tip: FAMILIES[m[1]].fields[m[2]],
          title: famTitle(m[1], m[2]),
          anchor: objField,
        };
      }
      if (m && FAMILIES[m[1]]) {
        return { tip: FAMILIES[m[1]], title: famTitle(m[1]), anchor: objField };
      }
    }

    const sw = target.closest(".caps-switch");
    if (sw instanceof HTMLElement) {
      const nameEl = sw.querySelector(".caps-switch__name");
      let key = (nameEl?.textContent || "").trim().toLowerCase();
      // Gate row mislabels caps 5 as "caps 4" in one place; prefer class.
      if (sw.classList.contains("caps-switch--c5")) {
        key = "caps 5";
      } else if (sw.classList.contains("caps-switch--c4")) {
        key = "caps 4";
      } else if (sw.classList.contains("caps-switch--c3")) {
        key = "caps 3";
      } else if (sw.classList.contains("caps-switch--c2")) {
        key = "caps 2";
      } else if (sw.classList.contains("caps-switch--c1")) {
        key = "caps 1";
      }
      if (GATE[key]) {
        return { tip: GATE[key], title: key, anchor: sw };
      }
    }

    return null;
  };

  const onMove = (ev) => {
    const t = ev.target;
    if (!(t instanceof Element)) {
      hide();
      return;
    }
    const hit = resolve(t);
    if (!hit) {
      hide();
      return;
    }
    if (hit.wire) {
      renderWire(/** @type {DocumentFragment} */ (hit.wire), hit.title);
    } else if (hit.tip) {
      render(hit.tip, hit.title);
    } else {
      hide();
      return;
    }
    place(hit.anchor);
  };

  const mark = () => {
    const sels = [
      ".caps-lane__fam",
      ".caps-lane__field",
      ".caps-shape__name",
      ".caps-shape__tag",
      ".caps-tag",
      ".caps-obj__field",
      ".caps-switch",
    ];
    for (const el of document.querySelectorAll(sels.join(","))) {
      if (el instanceof HTMLElement) {
        el.classList.add("caps-tippable");
      }
    }
  };

  const run = () => {
    mark();
    document.addEventListener("pointermove", onMove, { passive: true });
    document.addEventListener("scroll", hide, { passive: true, capture: true });
  };

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", run);
  } else {
    run();
  }
})();
