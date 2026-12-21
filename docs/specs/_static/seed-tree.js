(function () {
  function tree() {
    return document.querySelector("[data-seed-tree]");
  }

  function setOpen(open) {
    var root = tree();
    if (!root) return;
    root.querySelectorAll("details").forEach(function (node) {
      node.open = open;
    });
    if (!open) {
      var first = root.querySelector("details");
      if (first) first.open = true;
    }
  }

  function namesOnly() {
    var root = tree();
    if (!root) return;
    root.querySelectorAll("details").forEach(function (node) {
      var kind = node.getAttribute("data-kind");
      node.open = kind === "root" || kind === "module";
    });
  }

  function bind() {
    var tools = document.querySelector("[data-seed-tools]");
    if (!tools) return;
    tools.addEventListener("click", function (event) {
      var button = event.target.closest("button");
      if (!button) return;
      var action = button.getAttribute("data-seed");
      if (action === "expand") setOpen(true);
      if (action === "names") namesOnly();
      if (action === "collapse") setOpen(false);
    });
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", bind);
  } else {
    bind();
  }
})();
