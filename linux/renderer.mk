# Both renderers embed the same controls and libwebm code. The archive
# members precede mkvparser.cpp even though their file symbols come last.
include $(LINUX_DIR)engine.mk
INCLUDES += utils/vgui/include external/libwebm
INCLUDEDIRS += -Ihlsdk -Ihlsdk/external -isystem /usr/include/freetype2
UNITS := $(foreach u,$(filter-out utils/bzip2/%,$(ENGINE_SOURCES)),\
	$(if $(filter external/libwebm/mkvparser.cpp,$(u)),$(filter utils/bzip2/%,$(ENGINE_SOURCES))) $(u))

UI := vgui2/controls/% public/KeyValues.cpp public/utlsymbol.cpp public/MemPool.cpp
UI_OBJECTS := $(call objects,$(filter $(UI),$(UNITS)))
$(UI_OBJECTS): INCLUDEDIRS := $(shell sed -n 's/^CPPFLAGS := //p' Makefile)
$(UI_OBJECTS): DEFS := -D_LINUX -DHW_ENGINE
$(UI_OBJECTS): Makefile

# Keep the original assertion filenames by compiling inside libwebm.
WEBM_OBJECTS := $(call objects,$(filter external/libwebm/%,$(UNITS)))
WEBFLAGS := -march=pentium4 -m32 -mtune=core2 -mfpmath=sse -g -O2 -fno-strict-aliasing \
	-ffast-math -fno-omit-frame-pointer -fstack-protector
WEBM := hlsdk/external/libwebm
$(OUT)/external/libwebm/%.o: $(WEBM)/%.cpp $(WEBM)/mkvparser.hpp $(WEBM)/mkvreader.hpp $(TOOLS)/hw/libwebm.lock.json
	@mkdir -p $(@D)
	cd $(WEBM) && $(CPLUS) $(WEBFLAGS) -c $(<F) -o $(abspath $@)

VERSION_SCRIPT := $(TOOLS)/hw/libstdc++.map
HASH_SIZE := --hash-size=32749
include $(LINUX_DIR)runtime.mk
SDL := hlsdk/linux/libSDL2-2.0.so.0
ENGINE_OBJECTS := $(filter-out $(UI_OBJECTS) $(WEBM_OBJECTS),$(OBJECTS))
LINK_DEPS := $(BUILD_DIR)/vgui.so $(STEAM_API) $(SDL) binaries/libvpx.so.6 binaries/libMiles.so $(CXX_INTERFACE)

# vgui.so has no SONAME. Use its basename from the new build directory so
# the dynamic loader never sees a build directory in DT_NEEDED.
LINK = cd $(BUILD_DIR) && $(CLINK) $(SHLIBLDFLAGS) $(START) --no-as-needed \
	$(abspath $(ENGINE_OBJECTS) $(STEAM_API) $(WEBM_OBJECTS)) -lvorbis \
	-L$(abspath binaries) -l:libvpx.so.6 vgui.so $(abspath $(UI_OBJECTS) $(SDL)) \
	-lMiles -lfontconfig -lfreetype $(GL_LIB) -ldl -lm $(abspath $(CXX_INTERFACE)) \
	-lpthread $(LIBGCC) -lgcc_s -lc $(END)
