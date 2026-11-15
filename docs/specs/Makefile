# The spec build: html (the pages), linkcheck (the references), all strict.

SPHINXBUILD  = sphinx-build
SOURCEDIR    = .
BUILDDIR     = _build

.PHONY: html linkcheck clean

html:
	$(SPHINXBUILD) -M html "$(SOURCEDIR)" "$(BUILDDIR)"

linkcheck:
	$(SPHINXBUILD) -M linkcheck "$(SOURCEDIR)" "$(BUILDDIR)"

clean:
	rm -rf "$(BUILDDIR)"
