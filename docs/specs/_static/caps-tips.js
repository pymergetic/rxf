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
      gives: "Object header group on caps 1: type + size (header.*).",
      use: "What the object is, and the length from gate to payload. Same shape is reusable.",
      who: "Almost every object; size is optional.",
    },
    type: {
      gives: "type — Face and/or Impl ids in the prefix (header).",
      use: "Face = stable catalog; Impl = pinned schema generation.",
      who: "Almost every object. A hole may leave it off.",
      fields: {
        face: {
          gives: "type.face — 8-byte Face id in the prefix.",
          use: "Stable type identity; layout via version.face.current unless Impl is set.",
          who: "Everyday creates that name a Face.",
        },
        impl: {
          gives: "type.impl — 8-byte Impl id in the prefix.",
          use: "Pin an edition; Face via version.impl.bind if face bit is off.",
          who: "Objects that must not drift with version.face.current.",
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
    size: {
      gives: "header.size — length from the gate to the payload.",
      use: "Jump to the payload. Reserve is size minus occupied.",
      who: "Optional on any object; not alloc.index.size or band.world.size.",
      fields: {
        short: {
          gives: "size.short — 1-byte length from gate to payload.",
          use: "Gate-to-payload lengths up to 255.",
          who: "Objects whose payload starts within 255 bytes.",
        },
        long: {
          gives: "size.long — 8-byte length from gate to payload.",
          use: "Gate-to-payload lengths above 255.",
          who: "Objects with a long prefix, many words, or a large inherit pair list.",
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
          gives: "alloc.identity.prev — id before it in the circle (the root's word names the newest member: the circle's cursor).",
          use: "Walk the circle backwards (newer → older); the mint-and-lay doors thread it on every object they lay.",
          who: "Every object in the id circle (a hand-laid band may omit the words: the honest pre-circle shape).",
        },
        next: {
          gives: "alloc.identity.next — id after it in the circle (the newest member's next names the root).",
          use: "Walk the circle forwards (older → newer); the truth chain resolves ids with no tables at all.",
          who: "Every object in the id circle (a hand-laid band may omit the words: the honest pre-circle shape).",
        },
        name_len: {
          gives: "alloc.identity.name_len — 1-byte length, then that many name bytes.",
          use: "A local name for paths and display.",
          who: "Named objects (modules, borders, types, …).",
        },
      },
    },
    version: {
      gives: "version — caps 4: version.face + version.impl.",
      use: "Edition line on Faces; ring and bind on Impls.",
      who: "Faces carry version.face.*; Impls carry version.impl.*.",
    },
    inherit: {
      gives: "inherit — caps 3 bits 6–7: bases.count and reverse.count.",
      use: "Two counters between Impls. bases.count says how many Impls this Impl points at and produces Face+Impl pairs; reverse.count says how many Impls point at this Impl.",
      who: "Impls carry both. Faces carry neither.",
    },
    hold: {
      gives: "hold.inst — caps 4 bits 6–7: head and count of instances of this Impl.",
      use: "Enter the instance ring of one edition — values and runs alike.",
      who: "Impls.",
      fields: {
        head: {
          gives: "hold.inst.head — id of the first instance of this Impl.",
          use: "Start a walk of the instance ring.",
          who: "Impls.",
        },
        count: {
          gives: "hold.inst.count — how many instances the ring holds.",
          use: "Know the size of the instance ring without walking it.",
          who: "Impls.",
        },
      },
    },
    ring: {
      gives: "ring.inst — caps 5 bits 0–1: prev, next.",
      use: "Sit in the instance ring of one Impl — a value or a run. The way back is type.impl.",
      who: "Instances.",
      fields: {
        prev: {
          gives: "ring.inst.prev — previous instance in the ring.",
          use: "Walk instances of this Impl backwards.",
          who: "Instances.",
        },
        next: {
          gives: "ring.inst.next — next instance in the ring.",
          use: "Walk instances of this Impl forwards.",
          who: "Instances.",
        },
      },
    },
    code: {
      gives: "code — caps 7 bits 0–7 (first extension): six families, one per role.",
      use: "source is the unit, include is the headers, binary is the machine code. Every bit is code.role.word: code.source.text, code.include.count, code.binary.count, code.binary.arch, code.binary.entry. The binary family spans both carriers like tree: count on the function Impl, arch and entry on the Binary.",
      who: "Intrinsic Impls carry source.text, include.count, binary.count and alias.count; a Binary carries binary.arch, binary.entry, use.count and edition.bind; a Header may carry include.count and edition.bind.",
    },
    source: {
      gives: "code.source — the unit of this function.",
      use: "text names the Source object: read its payload for the unit text of this edition.",
      who: "Function Impls.",
      fields: {
        text: {
          gives: "code.source.text — id of the Source of this edition.",
          use: "Read the unit text of this function Impl.",
          who: "Function Impls.",
        },
      },
    },
    include: {
      gives: "code.include — the headers this edition pulled in.",
      use: "The count names N, then N header ids follow the last word, count-then-ids like inherit.bases.count.",
      who: "Function Impls and Headers.",
      fields: {
        count: {
          gives: "code.include.count — the word; that many header ids follow the last word.",
          use: "Resolve every header this edition needs, including headers pulled in by other headers.",
          who: "Function Impls and Headers.",
        },
      },
    },
    binary: {
      gives: "code.binary — the machine code of this edition, one per architecture.",
      use: "count on the function Impl names N arch+binary pairs; arch and entry sit on each Binary.",
      who: "Function Impls carry count; Binaries carry arch and entry.",
      fields: {
        count: {
          gives: "code.binary.count — the word; that many arch+binary pairs follow the last word.",
          use: "Pick the binary for the arch you run on; resolve the name at run time.",
          who: "Function Impls.",
        },
        arch: {
          gives: "code.binary.arch — id of the arch this binary is built for.",
          use: "Match the running arch id to the binary.",
          who: "Binaries.",
        },
        entry: {
          gives: "code.binary.entry — offset of the entry in the payload.",
          use: "Land at the entry wherever the object sits in the band.",
          who: "Binaries.",
        },
      },
    },
    alias: {
      gives: "code.alias — the slots of an intrinsic: which Impl each call slot pins.",
      use: "The binary holds slot numbers; the table on the Impl maps slot to Impl id. Traceable on the band, re-pointable without touching the binary.",
      who: "Intrinsic Impls.",
      fields: {
        count: {
          gives: "code.alias.count — the word; that many slot+Impl pairs follow the last word.",
          use: "Resolve a slot to its Impl — a pinned edition, like type.impl on an instance. The Face is version.impl.bind on that Impl.",
          who: "Intrinsic Impls.",
        },
      },
    },
    edition: {
      gives: "code.edition — the way back: which Impl this code object belongs to.",
      use: "bind on a Source, a Header or a Binary names the function Impl. Every holder/member pair of the band has this wire.",
      who: "Sources, Headers and Binaries.",
      fields: {
        bind: {
          gives: "code.edition.bind — id of the Impl this code object belongs to.",
          use: "Find the function without walking the pair lists.",
          who: "Sources, Headers and Binaries.",
        },
      },
    },
    use: {
      gives: "code.use.count — how many runners hold this object.",
      use: "The call pins with +1 before the jump and unpins with -1 on the way back. Freeing the bytes waits for count 0. The gate lock is for one structure edit, not for a run.",
      who: "Binaries and Impls a runner resolved over; every object that must not die while used.",
      fields: {
        count: {
          gives: "code.use.count — the word; pin is +1, unpin is -1, atomic.",
          use: "Keep the object alive for the whole run. Compact leaves it where it is.",
          who: "The running Binary and its Impl.",
        },
      },
    },
    bases: {
      gives: "inherit.bases — count of bases; the count produces the pairs.",
      use: "Walk inheritance: each pair names Face and Impl of one base.",
      who: "Impls. Always with reverse.count; a count of 0 is still a word. Never on a Face.",
      fields: {
        count: {
          gives: "inherit.bases.count — how many bases; then that many Face+Impl pairs.",
          use: "N bases, then a pair list: N entries of Face id and Impl id.",
          who: "Impls. Always present. Never on a Face.",
        },
      },
    },
    reverse: {
      gives: "inherit.reverse — how many Impls point at this Impl.",
      use: "A count of inheriting Impls. On an Impl it sits with bases.count.",
      who: "Impls only. Never on a Face; a count of 0 is still a word.",
      fields: {
        count: {
          gives: "inherit.reverse.count — how many Impls point at this Impl.",
          use: "Know the number of inheriting Impls. The word sits on every Impl.",
          who: "Impls only. Always present.",
        },
      },
    },
    face: {
      gives: "version.face — Face end on caps 4: head, count, current.",
      use: "Edition line and create default. Never on an Impl.",
      who: "Faces (type catalog entries).",
      fields: {
        head: {
          gives: "version.face.head — id of the oldest / first Impl.",
          use: "Start a walk of the edition ring.",
          who: "Faces that keep history.",
        },
        count: {
          gives: "version.face.count — how many Impls the ring holds.",
          use: "Know the size of history without walking it.",
          who: "Faces.",
        },
        current: {
          gives: "version.face.current — id of the live Impl.",
          use: "Copied into type.impl at create; later moves do not retarget pins.",
          who: "Faces.",
        },
      },
    },
    impl: {
      gives: "version.impl — Impl end on caps 4: prev, next, bind.",
      use: "Sit in the edition ring and point back to the Face. Never on a Face.",
      who: "Impl objects.",
      fields: {
        prev: {
          gives: "version.impl.prev — previous Impl in the ring.",
          use: "Walk editions backwards.",
          who: "Impls.",
        },
        next: {
          gives: "version.impl.next — next Impl in the ring.",
          use: "Walk editions forwards.",
          who: "Impls.",
        },
        bind: {
          gives: "version.impl.bind — id of the Face.",
          use: "Go from Impl to Face (isinstance / catalog).",
          who: "Impls.",
        },
      },
    },
    access: {
      gives: "Access group on caps 3: control.list.",
      use: "Who may touch the object. Sits behind tree on the same byte.",
      who: "Objects that need access control.",
    },
    control: {
      gives: "access.control — the access-control list.",
      use: "Gate reads and writes.",
      who: "Objects that need access control.",
      fields: {
        list: {
          gives: "access.control.list — one word for the access-control list.",
          use: "Name the list, a mask, or the object that holds the entries.",
          who: "Objects with an ACL.",
        },
      },
    },
    tree: {
      gives: "Module-tree group on caps 3: bag + item + link (tree.*).",
      use: "Containment and dotted paths. version.face/impl mirror this for editions.",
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
      gives: "Band shell group on caps 6: border + world + magic (band.*).",
      use: "Section the band, name this world, stamp the image.",
      who: "Root (all three families); other borders (border only).",
    },
    magic: {
      gives: "A stamp word (caps 6 today; reusable elsewhere).",
      use: "Recognise a known image or layout at a glance.",
      who: "Usually the root; may stamp other objects later.",
      fields: {
        value: {
          gives: "band.magic.value — the stamp word.",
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
          use: "Sort borders heaviest first; place the section it opens.",
          who: "Borders (root has the highest; the closing border 0).",
        },
        reserve: {
          gives: "band.border.reserve — the free room the border's OWN section wants behind its content.",
          use: "Section-local pull; world.density is the general policy.",
          who: "Borders (the closing border 0: behind the band's end is nothing).",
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
    tier: {
      gives: "tier — caps 8 bit 2: the promotion driver's mark.",
      use: "A composed Impl declares its tier: 0 stream, 1 native, 2 auto.",
      who: "Composed Impls (the tier round names their reader).",
      fields: {
        word: {
          gives: "tier.code.word — the tier mark.",
          use: "0 stream, 1 native, 2 auto — the promotion driver's mark.",
          who: "Composed Impls.",
        },
      },
    },
    placeholder: {
      gives: "alloc.placeholder — caps 8 bit 3: a reserved id's owner (P2A).",
      use: "The word names the CPU register that owns this placeholder — the pool mint's series.",
      who: "The placeholder mint's series members (id-index.md — The placeholder mint).",
      fields: {
        owner: {
          gives: "alloc.placeholder.owner — the id of the CPU register that owns this placeholder.",
          use: "Resolve the register a placeholder belongs to; take consumes the id and drops the word.",
          who: "Placeholders (the pool mint's series).",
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
      use: "header (type + size) and body (payload + trash) become available.",
      who: "Any object that needs those families.",
    },
    "caps 2": {
      gives: "Turns on caps byte 2.",
      use: "alloc (identity + index) becomes available.",
      who: "Objects in the id circle; root and alloc objects for the tables.",
    },
    "caps 3": {
      gives: "Turns on caps byte 3.",
      use: "tree (bag, item, link), access.control.list, inherit.bases.count and inherit.reverse.count become available.",
      who: "Tree members, bags, objects with ACLs, Impls.",
    },
    "caps 4": {
      gives: "Turns on caps byte 4.",
      use: "version.face (head, count, current), version.impl (prev, next, bind), hold.inst.head and hold.inst.count.",
      who: "Faces and Impls that keep edition history; Impls that hold instances.",
    },
    "caps 5": {
      gives: "Turns on caps byte 5.",
      use: "ring.inst.prev and ring.inst.next become available.",
      who: "Instances that sit in the ring of their Impl.",
    },
    ext: {
      gives: "An extension byte follows the caps.",
      use: "Switch caps 6–10: the band group on caps 6 (border, world, magic), and the code group on caps 7 — source, include, binary, alias, use.",
      who: "Root, borders and intrinsic Impls; everyday objects skip it.",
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
      const m = /(?:^|--)((?:type|size|payload|trash|identity|face|impl|acl|control|bag|item|link|magic|index|alloc|border|world|band|tree|body|header|bases|reverse|inherit|hold|ring|inst|code|source|include|binary|arch|entry|alias|use|edition|tier|placeholder))$/.exec(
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
    const allocEnds = fam === "identity" || fam === "index" || fam === "placeholder";
    const bandEnds = fam === "border" || fam === "world" || fam === "magic";
    const versionEnds = fam === "face" || fam === "impl";
    const accessEnds = fam === "control";
    const inheritEnds = fam === "bases" || fam === "reverse";
    const codeEnds = fam === "source" || fam === "include" || fam === "binary" || fam === "alias" || fam === "use" || fam === "edition";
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
    if (fam === "tier" && field) {
      return `tier.code.${field}`;  // the tier group's code family: tier.code.word
    }
    if (fam === "tier") {
      return "tier.code";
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
    if (inheritEnds && field) {
      return `inherit.${fam}.${field}`;
    }
    if (inheritEnds) {
      return `inherit.${fam}`;
    }
    if (codeEnds && field) {
      return `code.${fam}.${field}`;
    }
    if (codeEnds) {
      return `code.${fam}`;
    }
    if (fam === "code" && field) {
      return `code.${field}`;
    }
    if (fam === "use" && field) {
      return `code.${fam}.${field}`;
    }
    if (fam === "use") {
      return "code.use";
    }
    if (fam === "hold" && field) {
      return `hold.inst.${field}`;
    }
    if (fam === "hold") {
      return "hold.inst";
    }
    if (fam === "ring" && field) {
      return `ring.inst.${field}`;
    }
    if (fam === "ring") {
      return "ring.inst";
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
      const name = (field.textContent || "").trim();
      const faceGroup = field.closest(".caps-lane__group--face");
      if (faceGroup instanceof HTMLElement && FAMILIES.face?.fields?.[name]) {
        return {
          tip: FAMILIES.face.fields[name],
          title: famTitle("face", name),
          anchor: field,
        };
      }
      const implGroup = field.closest(".caps-lane__group--impl");
      if (implGroup instanceof HTMLElement && FAMILIES.impl?.fields?.[name]) {
        return {
          tip: FAMILIES.impl.fields[name],
          title: famTitle("impl", name),
          anchor: field,
        };
      }
      const holdGroup = field.closest(".caps-lane__group--hold");
      if (holdGroup instanceof HTMLElement && FAMILIES.hold?.fields?.[name]) {
        return {
          tip: FAMILIES.hold.fields[name],
          title: famTitle("hold", name),
          anchor: field,
        };
      }
      const ringGroup = field.closest(".caps-lane__group--ring");
      if (ringGroup instanceof HTMLElement && FAMILIES.ring?.fields?.[name]) {
        return {
          tip: FAMILIES.ring.fields[name],
          title: famTitle("ring", name),
          anchor: field,
        };
      }
      const famNode = field.closest("[class*=caps-lane__fam--]");
      const fam = famFromClass(famNode);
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
      let fam = famFromClass(famBlock);
      if (fam === "inst") {
        if (famBlock.closest(".caps-lane__group--hold")) {
          fam = "hold";
        } else if (famBlock.closest(".caps-lane__group--ring")) {
          fam = "ring";
        }
      }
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
    const faceGroup = target.closest(".caps-lane__group--face");
    if (faceGroup instanceof HTMLElement && FAMILIES.face) {
      return {
        tip: FAMILIES.face,
        title: "version.face",
        anchor: faceGroup,
      };
    }
    const implGroup = target.closest(".caps-lane__group--impl");
    if (implGroup instanceof HTMLElement && FAMILIES.impl) {
      return {
        tip: FAMILIES.impl,
        title: "version.impl",
        anchor: implGroup,
      };
    }
    const inheritGroup = target.closest(".caps-lane__group--inherit");
    if (inheritGroup instanceof HTMLElement && FAMILIES.inherit) {
      return { tip: FAMILIES.inherit, title: "inherit", anchor: inheritGroup };
    }
    const holdGroup = target.closest(".caps-lane__group--hold");
    if (holdGroup instanceof HTMLElement && FAMILIES.hold) {
      return { tip: FAMILIES.hold, title: "hold.inst", anchor: holdGroup };
    }
    const ringGroup = target.closest(".caps-lane__group--ring");
    if (ringGroup instanceof HTMLElement && FAMILIES.ring) {
      return { tip: FAMILIES.ring, title: "ring.inst", anchor: ringGroup };
    }
    const codeGroup = target.closest(".caps-lane__group--code");
    if (codeGroup instanceof HTMLElement && FAMILIES.code) {
      return { tip: FAMILIES.code, title: "code", anchor: codeGroup };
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

    const pair = target.closest(".caps-obj__pair");
    if (pair instanceof HTMLElement && FAMILIES.bases) {
      return {
        tip: {
          gives: "pair list entry — Face id then Impl id of one base.",
          use: "The count names how many of these pairs follow the last word.",
          who: "Impls. The count is always on the edition.",
        },
        title: "bases pair",
        anchor: pair,
      };
    }

    const objField = target.closest(".caps-obj__field");
    if (objField instanceof HTMLElement) {
      const text = (objField.textContent || "").trim();
      const vpath = /^version\.(face|impl)\.([a-z_]+)$/.exec(text);
      if (vpath) {
        const fam = vpath[1];
        const name = vpath[2];
        if (FAMILIES[fam]?.fields?.[name]) {
          return {
            tip: FAMILIES[fam].fields[name],
            title: famTitle(fam, name),
            anchor: objField,
          };
        }
        if (FAMILIES[fam]) {
          return {
            tip: FAMILIES[fam],
            title: famTitle(fam),
            anchor: objField,
          };
        }
      }
      const hpath = /^(hold|ring)\.inst\.([a-z_]+)$/.exec(text);
      if (hpath) {
        const fam = hpath[1];
        const name = hpath[2];
        if (FAMILIES[fam]?.fields?.[name]) {
          return {
            tip: FAMILIES[fam].fields[name],
            title: famTitle(fam, name),
            anchor: objField,
          };
        }
        if (FAMILIES[fam]) {
          return {
            tip: FAMILIES[fam],
            title: famTitle(fam),
            anchor: objField,
          };
        }
      }
      const ipath = /^inherit\.(bases|reverse)\.([a-z_]+)$/.exec(text);
      if (ipath) {
        const fam = ipath[1];
        const name = ipath[2];
        if (FAMILIES[fam]?.fields?.[name]) {
          return {
            tip: FAMILIES[fam].fields[name],
            title: famTitle(fam, name),
            anchor: objField,
          };
        }
        if (FAMILIES[fam]) {
          return {
            tip: FAMILIES[fam],
            title: famTitle(fam),
            anchor: objField,
          };
        }
      }
      const cpath = /^code\.(source|include|binary|alias|use|edition)(?:\.([a-z_]+))?$/.exec(text);
      if (cpath) {
        const fam = cpath[1];
        const name = cpath[2];
        if (name && FAMILIES[fam]?.fields?.[name]) {
          return {
            tip: FAMILIES[fam].fields[name],
            title: famTitle(fam, name),
            anchor: objField,
          };
        }
        if (FAMILIES[fam]) {
          return {
            tip: FAMILIES[fam],
            title: famTitle(fam),
            anchor: objField,
          };
        }
      }
      const upath = /^use\.([a-z_]+)$/.exec(text);
      if (upath) {
        const name = upath[1];
        if (FAMILIES.use?.fields?.[name]) {
          return {
            tip: FAMILIES.use.fields[name],
            title: famTitle("use", name),
            anchor: objField,
          };
        }
        if (FAMILIES.use) {
          return {
            tip: FAMILIES.use,
            title: famTitle("use"),
            anchor: objField,
          };
        }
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
      ".caps-obj__pair",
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
