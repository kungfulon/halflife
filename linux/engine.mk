# The empty engine units precede update.c in each project list.
INCLUDES := engine common public pm_shared game_shared HLTV/common utils/bzip2
INCLUDEDIRS = $(if $(filter %.cpp,$<),-I$(STEAMWORKS)/public) $(addprefix -I$(SOURCE_DIR)/,$(INCLUDES))
DEFS := $(BASE_CFLAGS) $(ENGINE_DEFS) -DNDEBUG $(COMPAT)

BZCC := $(SYSROOT)/engine-gnu451/bin/i686-linux-gnu-gcc
BZFLAGS := -m32 -march=pentium4 -O2 -fomit-frame-pointer -fvisibility=hidden \
	-fno-stack-protector -U_FORTIFY_SOURCE -D_FILE_OFFSET_BITS=64 \
	-isystem /usr/include/i386-linux-gnu -isystem /usr/include
$(OUT)/utils/bzip2/%.o: $(SOURCE_DIR)/utils/bzip2/%.c $(BZCC)
	@mkdir -p $(@D)
	$(BZCC) $(BZFLAGS) -MMD -MP -c $< -o $@
