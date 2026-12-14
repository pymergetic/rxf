# Spec build: html (live), latexpdf (print), linkcheck. Strict.

# Prefer the package venv when present (``pip install -e '.[docs]'``).
VENV_SPHINX := $(abspath ../../.venv/bin/sphinx-build)
SPHINXBUILD ?= $(if $(wildcard $(VENV_SPHINX)),$(VENV_SPHINX),sphinx-build)
# -E -a: full env + rewrite every page. Incremental Sphinx leaves stale
# sidebars on untouched pages when the toctree changes (menu jumps).
SPHINXOPTS  ?= -W --keep-going -E -a
SOURCEDIR   = .
BUILDDIR    = _build

.PHONY: html latexpdf linkcheck clean serve

# The old html is removed first: a page that moved or went away would
# otherwise stay in the build and keep answering at its old address.
html:
	rm -rf "$(BUILDDIR)/html" "$(BUILDDIR)/doctrees"
	$(SPHINXBUILD) -M html "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS)

latexpdf:
	$(SPHINXBUILD) -M latexpdf "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS)

linkcheck:
	$(SPHINXBUILD) -M linkcheck "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS)

serve: html
	@echo "open http://127.0.0.1:8000"
	python3 -m http.server 8000 --directory "$(BUILDDIR)/html"

clean:
	rm -rf "$(BUILDDIR)"
