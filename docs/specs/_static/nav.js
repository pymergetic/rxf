/* Stable Furo sidebar: keep branches open and keep scroll position
 * across page loads (otherwise each navigation jumps the menu). */
(() => {
  const scrollKey = "rxf-sidebar-scroll";

  const pinOpen = () => {
    for (const box of document.querySelectorAll(".sidebar-tree .toctree-checkbox")) {
      box.checked = true;
    }
  };

  const restoreScroll = () => {
    const el = document.querySelector(".sidebar-scroll");
    if (!el) {
      return;
    }
    const saved = sessionStorage.getItem(scrollKey);
    if (saved !== null) {
      el.scrollTop = Number(saved);
    }
    el.addEventListener(
      "scroll",
      () => {
        sessionStorage.setItem(scrollKey, String(el.scrollTop));
      },
      { passive: true },
    );
  };

  const run = () => {
    pinOpen();
    restoreScroll();
  };

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", run);
  } else {
    run();
  }
})();

/* The current page's dead anchor: furo renders the current toctree
 * entry as href="#" — on every page a different menu item goes dead
 * and the menus read as inconsistent. Give every dead anchor its
 * real page back: the li's data or the location itself. */
(() => {
  const fixDeadAnchors = () => {
    for (const a of document.querySelectorAll(".sidebar-tree a")) {
      if (a.getAttribute("href") === "#" && !a.classList.contains("reference-external")) {
        /* the current page: the li's own page is the location */
        const here = window.location.pathname.split("/").pop() || "index.html";
        a.setAttribute("href", here);
      }
    }
  };
  const run = () => {
    fixDeadAnchors();
  };
  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", run);
  } else {
    run();
  }
})();
