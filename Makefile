# UAE.TTP - WinUAE for SpriNT and MiNT. GPL version 2 or later, see COPYING.
#
#   make                the program for a 68030 with a 68882, with m68k-atari-mint-g++
#   make HOST=1         the same for this machine, to test
#   make NATIVE=1 fat   fat/UAE.TTP: both in one file; the launcher starts the right one by itself
#   make NATIVE=1       UAE64.TTP: a program for the processor of this computer, for SpriNTtoMac (its folder native/, see NATIVE there)
CROSS   ?= m68k-atari-mint-
W        = winuae
ifdef NATIVE
CXX      = c++
CROSS    =
NV      ?= $(firstword $(wildcard ../SpriNTtoMac/native ../../SpriNTtoMac/native))
OBJ      = obj-$(shell uname -sm | tr ' ' -)
OUT      = UAE64.TTP
CPUFLAGS = -DUAE_NATIVE=1 -I$(NV)/include
HOST     = 1
else ifdef HOST
CXX      = g++
OBJ      = obj-host
OUT      = uae-host
CPUFLAGS =
else
CXX      = $(CROSS)g++
OBJ      = obj
OUT      = UAE.TTP
CPUFLAGS = -m68030 -m68881
endif
DEFS     = -include od-mint/sysconfig.h -DWINUAE_UNIX_SOURCE_DIR='"."' -DWINUAE_UNIX_INSTALL_DATA_DIR='"."' -DWINUAE_UNIX_INSTALL_DATADIR_RELATIVE='"."' -DWINUAE_UNIX_INSTALL_PLUGINDIR_RELATIVE='"."' -DUAE_TARGET_UNIX=1 -DUAE_NOGUI=1 -DWITH_SPECIALMONITORS=1 $(EXTRA)
INCS     = -Iod-mint -I$(W)/od-unix -I$(W)/od-unix/include -I$(W) -I$(W)/include -I$(W)/archivers -I$(W)/archivers/mp2
FLAGS    = -std=gnu++17 -O2 $(CPUFLAGS) -fno-strict-aliasing -funsigned-char -w $(DEFS) $(INCS)
CORE     = $(shell cat sources.txt)
SRC      = $(addprefix $(W)/,$(CORE)) $(wildcard od-mint/*.cpp)
ZLIB     = $(addprefix zlib/,adler32.c compress.c crc32.c deflate.c gzclose.c gzlib.c gzread.c gzwrite.c inffast.c inflate.c inftrees.c trees.c uncompr.c zutil.c infback.c)
OBJS     = $(patsubst %.cpp,$(OBJ)/%.o,$(SRC))
ifdef NATIVE
OBJS    += $(patsubst %.c,$(OBJ)/%.o,$(ZLIB))
INCS    += -Izlib
else ifdef HOST
LIBS     = -lz -lm
else
OBJS    += $(patsubst %.c,$(OBJ)/%.o,$(ZLIB))
INCS    += -Izlib
LIBS     = -lgem -lm
endif

ifdef NATIVE
$(OUT): $(OBJS)
	CXX="$(CXX)" LINKXX=1 sh $(NV)/ncc.sh $@ $(OBJS)
# make NATIVE=1 fat: one file for both processors, out of OLD, the program for the 68030
OLD     ?= UAE.TTP
fat: $(OBJS)
	mkdir -p fat
	CXX="$(CXX)" LINKXX=1 sh $(NV)/ncc.sh -6 $(OLD) fat/UAE.TTP $(OBJS)
.PHONY: fat
else
$(OUT): $(OBJS)
	$(CXX) $(CPUFLAGS) -o $@ $^ $(LIBS)
endif
$(OBJ)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CROSS)gcc -O2 $(CPUFLAGS) -Izlib -DHAVE_UNISTD_H -c -o $@ $<
$(OBJ)/%.o: %.cpp $(wildcard od-mint/*.h)
	@mkdir -p $(dir $@)
	$(CXX) $(FLAGS) -c -o $@ $<
ifdef NATIVE
# These do not use WinUAE's own headers first, and the Mac's C++ library has functions with the names of their variables (std::sample)
PLAIN    = archivers/mp2/kjmp2 aros.rom hrtmon.rom kbmcu/8048/co8048 kbmcu/m6805/m68_ops kbmcu/m6805/m68emu mos6502 softfloat/softfloat softfloat/softfloat_fpsp tinyxml2
$(patsubst %,$(OBJ)/$(W)/%.o,$(PLAIN)): DEFS := $(subst -include od-mint/sysconfig.h,,$(DEFS))
ifneq ($(findstring clang,$(shell $(CXX) --version 2>/dev/null)),)
CPUFLAGS += -Wno-c++11-narrowing
endif
endif
# what MiNTLib and the compiler lack for WinUAE's files for Unix
$(OBJ)/$(W)/od-unix/%.o: FLAGS += -include od-mint/compat/posix.h
$(filter $(OBJ)/$(W)/od-unix/%,$(OBJS)): od-mint/compat/posix.h
# the sound of WinUAE's Unix version, with our own few calls in the place of SDL's
ifneq ($(NATIVE)$(HOST),1)
$(OBJ)/$(W)/od-unix/sound.o $(OBJ)/od-mint/sound_falcon.o: FLAGS += -DUAE_UNIX_WITH_SDL3=1 -Iod-mint/sdl
endif
clean:
	rm -rf obj obj-host obj-Linux-* obj-Darwin-* UAE.TTP uae-host UAE64.TTP
.PHONY: clean
