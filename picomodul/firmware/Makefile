# Pico-Firmware. "make" baut build/kcpico.uf2, "make test" prueft die Logik auf
# dem PC. SDK und Werkzeuge: Installation der VS-Code-Erweiterung "Raspberry Pi
# Pico" unter ~/.pico-sdk.
PICO = $(subst \,/,$(USERPROFILE))/.pico-sdk
export PICO_SDK_PATH ?= $(PICO)/sdk/2.2.0
export PICO_TOOLCHAIN_PATH ?= $(PICO)/toolchain/14_2_Rel1
NINJA ?= $(PICO)/ninja/v1.12.1/ninja.exe
PICOTOOL ?= $(PICO)/picotool/2.2.0/picotool
HOSTCC ?= gcc

all: build/kcpico.uf2

lader:
	$(MAKE) -C ../lader

build/build.ninja: CMakeLists.txt fatfs.cmake
	cmake -S . -B build -G Ninja -DCMAKE_MAKE_PROGRAM=$(NINJA) -Dpicotool_DIR=$(PICOTOOL)

build/kcpico.uf2: lader build/build.ninja
	cmake --build build

# Braucht die FatFs-Kopie aus dem CMake-Lauf.
test: build/build.ninja
	$(HOSTCC) -Wall -Wextra -O1 -Isrc -Ibuild/fatfs -o build/test_logic.exe test/test_logic.c src/cmd.c build/fatfs/ff.c build/fatfs/ffunicode.c
	build\test_logic.exe

.PHONY: all lader test build/kcpico.uf2
