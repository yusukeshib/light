.DEFAULT_GOAL := help
PYTHON ?= python3
PORT ?=
export PORT

.PHONY: help setup build upload monitor ports doctor clean test
help:
	@printf '%s\n' 'make setup    Install pinned project-local tools and libraries' 'make build    Compile USB serial test (does not upload)' 'make ports    List connected boards' 'make upload   Build and flash; optionally PORT=/dev/cu.usbmodem…' 'make monitor  Read serial logs; Ctrl-C exits' 'make doctor   Check versions and board settings' 'make clean    Remove build output only'

setup build upload monitor ports doctor clean:
	$(PYTHON) scripts/dev.py $@

test:
	$(PYTHON) -m unittest discover -s tests -v
