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
