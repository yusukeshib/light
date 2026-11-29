.DEFAULT_GOAL := help
PYTHON ?= python3
PORT ?=
PREVIEW ?=
export PORT PREVIEW

.PHONY: help setup build upload monitor ports doctor clean test preview-video
help:
	@printf '%s\n' 'make setup    Install pinned project-local tools and libraries' 'make build    Compile the firmware (does not upload)' 'make ports    List connected boards' 'make upload   Build and flash; optionally PORT=/dev/cu.usbmodem…' '              PREVIEW=1 cycles through all weather animations' 'make monitor  Read serial logs; Ctrl-C exits' 'make doctor   Check versions and board settings' 'make clean    Remove build output only' 'make preview-video  Render all animations to preview/weather.mp4 (needs c++, ffmpeg)'

setup build upload monitor ports doctor clean:
	$(PYTHON) scripts/dev.py $@

preview-video:
	mkdir -p preview
	c++ -std=c++17 -O2 -Wall -Itools/preview -Ifirmware/light tools/preview/main.cpp firmware/light/effects.cpp -o preview/preview
	./preview/preview 25 6 | ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 17x7 -r 25 -i - -vf "scale=85:35:flags=neighbor,pad=86:36:0:0:black" -c:v libx264 -crf 12 -pix_fmt yuv420p preview/weather.mp4
	@echo preview/weather.mp4

test:
	$(PYTHON) -m unittest discover -s tests -v
