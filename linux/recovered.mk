# Common compile and link rules for the recovered i386 Linux projects.
# The driver enters the same working directory used by each Scout project.
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:
LINUX_DIR := $(dir $(firstword $(MAKEFILE_LIST)))
ifeq ($(LINUX_DIR),./)
ROOT := ../../
SOURCE_DIR := ..
else
ROOT :=
SOURCE_DIR := hlsdk
endif
TOOLS := $(ROOT)tools
STEAMWORKS := $(ROOT)steamworks/1.57
STEAM_API := $(STEAMWORKS)/redistributable_bin/linux32/libsteam_api.so
BUILD_DIR := $(ROOT)build/linux/$(CFG)
BUILD_OBJ_DIR := $(BUILD_DIR)/obj
OUT := $(BUILD_OBJ_DIR)/$(MODULE)
TARGET := $(BUILD_DIR)/$(OUTPUT)

CC := gcc-5
CPLUS := g++-5
CLINK := ld
GCC_DIR := $(shell dirname $$($(CPLUS) -m32 -print-libgcc-file-name))
CRT_DIR := $(shell dirname $$($(CPLUS) -m32 -print-file-name=crti.o))
ARCH_CFLAGS := -m32 -march=pentium-m -mfpmath=387 -gdwarf-2 -g2
OPTIMIZE := $(if $(filter release,$(CFG)),-O3,-O0)
CFLAGS = $(ARCH_CFLAGS) $(OPTIMIZE) -std=gnu++11 -fno-delete-null-pointer-checks \
	-fno-gnu-unique -fvisibility=hidden -fpermissive -fno-strict-aliasing \
	-fexpensive-optimizations $(EXCEPTIONS) -fstack-protector
# Match the Linux SDK's default warning policy for the legacy sources.
# V=1 also prints the full compiler and linker commands.
ifneq ($(V),1)
.SILENT:
CFLAGS += -w
endif
BASE_CFLAGS := -D_LINUX -DLINUX -DPOSIX -D_POSIX -DHL1
COMPAT := -Dstricmp=strcasecmp -D_strnicmp=strncasecmp -Dstrnicmp=strncasecmp \
	-D_snprintf=snprintf -D_alloca=alloca
DEFS = $(BASE_CFLAGS) -DNDEBUG $(COMPAT)
INCLUDEDIRS = $(addprefix -I$(SOURCE_DIR)/,$(INCLUDES))
SHLIBLDFLAGS := -m elf_i386 -shared --hash-style=gnu --eh-frame-hdr --build-id=sha1 -z relro
START := $(CRT_DIR)/crti.o $(GCC_DIR)/crtbeginS.o -L$(GCC_DIR) -L/usr/lib/i386-linux-gnu
END := $(CRT_DIR)/libc_nonshared.a $(GCC_DIR)/crtendS.o $(CRT_DIR)/crtn.o
LIBGCC := $(GCC_DIR)/libgcc.a
CPP_LIB := -lstdc++ -ldl -lpthread

# Use the checked source inventories. Do not sort these lists. Link order
# affects static initialization, addresses and the ELF symbol tables.
objects = $(addprefix $(OUT)/,$(addsuffix .o,$(basename $(1))))
OBJECTS = $(call objects,$(UNITS))
LINK_OBJECTS = $(OBJECTS)
LINK = $(CLINK) $(SHLIBLDFLAGS) $(LDFLAGS) $(START) --no-as-needed $(LINK_OBJECTS) $(LIBS) $(END)
include $(LINUX_DIR)Makefile.$(MODULE)

CONFIG := $(filter-out %.d,$(MAKEFILE_LIST)) \
	$(TOOLS)/steamworks.lock.json $(TOOLS)/scout/environment.lock.json
.PHONY: all objects
all: $(TARGET)
objects: $(OBJECTS) $(EXTRA_OBJECTS)

# The driver builds providers in separate submakes. A dry run plans those
# links without creating the files. Real builds must see each provider.
$(filter-out $(TARGET),$(addprefix $(BUILD_DIR)/,libtier0.so libvstdlib.so vgui.so)):
	@test -f "$@" || { echo 'Build $@ with Makefile.recovered first' >&2; exit 1; }

$(OBJECTS) $(EXTRA_OBJECTS): $(CONFIG)
$(OUT)/%.o: $(SOURCE_DIR)/%.cpp
	@mkdir -p $(@D)
	$(CPLUS) $(CFLAGS) $(INCLUDEDIRS) $(DEFS) -MMD -MP -c $< -o $@

$(OUT)/%.o: $(SOURCE_DIR)/%.cc
	@mkdir -p $(@D)
	$(CPLUS) $(CFLAGS) $(INCLUDEDIRS) $(DEFS) -MMD -MP -c $< -o $@

$(OUT)/%.o: $(SOURCE_DIR)/%.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDEDIRS) $(DEFS) -MMD -MP -c $< -o $@

$(OUT)/%.o: $(SOURCE_DIR)/%.C
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDEDIRS) $(DEFS) -MMD -MP -x c -c $< -o $@

$(TARGET): $(LINK_OBJECTS) $(EXTRA_OBJECTS) $(LINK_DEPS) $(CONFIG)
	@echo "  Linking $(OUTPUT)"
	@mkdir -p $(@D)
ifdef STRICT_LIBS
	@set -e; trap 'rm -f "$@.check"' EXIT; $(LINK) -z defs $(STRICT_LIBS) -o "$@.check"
endif
	$(LINK) -o $(abspath $@)

-include $(OBJECTS:.o=.d)
