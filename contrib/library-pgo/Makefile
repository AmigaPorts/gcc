# SPDX-License-Identifier: GPL-3.0-or-later
# Optional entry point. Invoke from contrib/library-pgo.
PYTHON ?= python3
PROJECTS ?= ../../..
CPU ?= 68000
OPT ?= O2
JOBS ?= 1
OUT ?= $(PROJECTS)/library-pgo-$(CPU)-$(OPT)
ROOTS ?= --gcc ../.. --libnix "$(PROJECTS)/libnix" --nix13 "$(PROJECTS)/libnix" \
         --newlib "$(PROJECTS)/newlib-cygwin" --clib2 "$(PROJECTS)/clib2" \
         --pthreads "$(PROJECTS)/aros-stuff"
EXTRA ?=

.PHONY: profile check report
profile:
	$(PYTHON) -B run.py $(ROOTS) $(EXTRA) --cpu $(CPU) --opt $(OPT) -j $(JOBS) --out "$(OUT)"
	$(PYTHON) -B report.py "$(OUT)/summary.json" > "$(OUT)/report.md"

check:
	$(PYTHON) -B -m unittest

report:
	$(PYTHON) -B report.py "$(OUT)/summary.json"

# Stage one candidate for the exact runtime and CPU, never install it.
RUNTIME ?= libnix
SOURCE ?= $(PROJECTS)/$(if $(filter nix13,$(RUNTIME)),libnix,$(if $(filter newlib,$(RUNTIME)),newlib-cygwin,$(RUNTIME)))
SELECT_OUT ?= $(PROJECTS)/selective-$(CPU)-$(RUNTIME)
.PHONY: selective
selective:
	$(PYTHON) -B selective.py $(RUNTIME) "$(SOURCE)" --cpu $(CPU) --out "$(SELECT_OUT)"
