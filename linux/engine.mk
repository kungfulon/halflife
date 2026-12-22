# Dedicated and client engines share the compiler profile for the bzip2
# archive. Keep empty translation units before update.c in the link.
EMPTY_UNITS := engine/physics.c engine/pr_exec.c engine/sys_meta.c
ENGINE_SOURCES := $(foreach u,$(filter-out $(EMPTY_UNITS),$(ENGINE_SOURCES)),\
	$(if $(filter engine/update.c,$(u)),$(EMPTY_UNITS)) $(u))
INCLUDES := engine common public pm_shared game_shared HLTV/common utils/bzip2
INCLUDEDIRS = $(if $(filter %.cpp,$<),-I$(STEAMWORKS)/public) $(addprefix -Ihlsdk/,$(INCLUDES))
DEFS := $(BASE_CFLAGS) $(ENGINE_DEFS) -DNDEBUG $(COMPAT)

BZCC := $(TOOLS)/sysroot/engine-gnu451/bin/i686-linux-gnu-gcc
BZFLAGS := -m32 -march=pentium4 -O2 -fomit-frame-pointer -fvisibility=hidden \
	-fno-stack-protector -U_FORTIFY_SOURCE -D_FILE_OFFSET_BITS=64 \
	-isystem /usr/include/i386-linux-gnu -isystem /usr/include
$(OUT)/utils/bzip2/%.o: hlsdk/utils/bzip2/%.c $(BZCC) $(TOOLS)/engine/gcc451.lock.json $(TOOLS)/engine/bzip2.lock.json
	@mkdir -p $(@D)
	$(BZCC) $(BZFLAGS) -MMD -MP -c $< -o $@
