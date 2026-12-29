.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

DEVKITPRO ?= /opt/devkitpro
export DEVKITPRO
ifneq ($(wildcard $(DEVKITPRO)/libnx/switch_rules),)
include $(DEVKITPRO)/libnx/switch_rules
endif

OUTPUT ?= build/O2NX-Cheats
LIBTESLA ?= external/libtesla
COMMON := $(addprefix .build/,lang.o storage.o cheats_ini.o catalog.o)
OVL_OBJECTS := .build/overlay.o .build/live.o $(COMMON)
ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
COMMON_FLAGS := -O2 -Wall -Wextra $(ARCH) -ffunction-sections -fdata-sections
CFLAGS := -std=gnu11 $(COMMON_FLAGS)
# The checked-out libtesla uses std::bit_cast.
CXXFLAGS := -std=c++20 $(COMMON_FLAGS) -fno-exceptions
CPPFLAGS += -D__SWITCH__ -isystem $(LIBNX)/include
LDFLAGS := $(ARCH) -specs=$(LIBNX)/switch.specs -Wl,--gc-sections
LDLIBS := -L$(LIBNX)/lib -lnx -lm

.PHONY: all ovl clean test stage-overlay
all: $(OUTPUT).ovl
ovl: $(OUTPUT).ovl

OVERLAYS := dist/SD-Root/switch/.overlays
stage-overlay: ovl
	mkdir -p $(OVERLAYS)/lang/O2NX-Cheats
	cp $(OUTPUT).ovl $(OVERLAYS)/O2NX-Cheats.ovl
	cp lang/O2NX-Cheats/zh-Hans.ini $(OVERLAYS)/lang/O2NX-Cheats/

$(OUTPUT).ovl: .build/O2NX-Cheats-overlay.elf .build/O2NX-Cheats.nacp
	mkdir -p $(dir $@)
	elf2nro $< $@ --nacp=.build/O2NX-Cheats.nacp

.build/O2NX-Cheats.nacp: Makefile | .build
	nacptool --create "O2NX-Cheats" "Ounce2NX" "1.3.0" $@

.build/O2NX-Cheats-overlay.elf: $(OVL_OBJECTS)
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Match the upstream loop template's forward declaration. Keep libtesla's
# checkout intact and use its own renderer and font handling.
.build/tesla.hpp: $(LIBTESLA)/include/tesla.hpp Makefile | .build
	sed -e 's/static inline int loop(int argc, char\*\* argv)/inline int loop(int argc, char** argv)/' \
	    -e 's/"\\uE0E1  Back     \\uE0E0  OK"/o2nFooter()/g' $< > $@
	grep -q 'o2nFooter()' $@

.build/overlay.o: overlay.cpp .build/tesla.hpp $(LIBTESLA)/include/stb_truetype.h Makefile | .build
	$(CXX) $(CPPFLAGS) -isystem .build -isystem $(LIBTESLA)/include $(CXXFLAGS) -MMD -MP -c $< -o $@

.build/%.o: %.c Makefile | .build
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

.build:
	mkdir -p $@

test: | .build
	gcc -std=c11 -Wall -Wextra -Werror test_cheats_ini.c cheats_ini.c catalog.c storage.c lang.c -o .build/test_cheats_ini
	./.build/test_cheats_ini
	python3 -I -B tools/check_examples.py

clean:
	rm -rf .build build

-include $(sort $(OVL_OBJECTS:.o=.d))
