CZ_COMPAT := -DLINUX -DPOSIX -D_POSIX -DHL1 -DCLIENT_WEAPONS -DNDEBUG -Dstricmp=strcasecmp \
	-D_strnicmp=strncasecmp -Dstrnicmp=strncasecmp -D_snprintf=snprintf -D_alloca=alloca
CZ_CLIENT_INCLUDES := -I$(STEAMWORKS)/public -I$(SOURCE_DIR)/czero/cl_dll -I$(SOURCE_DIR)/czero/pm_shared \
	-I$(SOURCE_DIR)/czero/dlls -I$(SOURCE_DIR)/public -I$(SOURCE_DIR)/common -I$(SOURCE_DIR)/game_shared -I$(SOURCE_DIR)/cl_dll \
	-I$(SOURCE_DIR)/engine -I$(SOURCE_DIR)/pm_shared
CZ_SERVER_INCLUDES := -I$(STEAMWORKS)/public -I$(SOURCE_DIR)/czero/dlls -I$(SOURCE_DIR)/common -I$(SOURCE_DIR)/public \
	-I$(SOURCE_DIR)/game_shared -I$(SOURCE_DIR)/dlls -I$(SOURCE_DIR)/engine -I$(SOURCE_DIR)/pm_shared

DEFS := -D_LINUX
ifdef CZ_CLIENT_OUT
$(CZ_CLIENT_OUT)/czero/%.o $(CZ_CLIENT_OUT)/game_shared/voice_%.o: DEFS += -I$(SOURCE_DIR)/dlls \
	-I$(SOURCE_DIR)/external/SDL2 -I$(SOURCE_DIR)/utils/vgui/include -I$(SOURCE_DIR)/czero/cl_dll/vgui/hl_base \
	-I$(SOURCE_DIR)/czero/cl_dll/vgui $(CZ_COMPAT) -DCLIENT_DLL -DCZERO -D_vsnprintf=vsnprintf
$(CZ_CLIENT_OUT)/game_shared/shared_util.o: DEFS += -DLINUX -DCLIENT_DLL -Dvgui=vgui2
$(CZ_CLIENT_OUT)/game_shared/voice_status_hud.o: DEFS += -Dvgui=vgui2 -D_snwprintf=swprintf
$(CZ_CLIENT_OUT)/vgui2/controls/BitmapImagePanel.o: DEFS += -DCLIENT_DLL
$(CZ_CLIENT_OUT)/czero/pm_shared/pm_math.o: DEFS += -DDISABLE_VEC_ORIGIN
# The original inlines the wide-spread MP5 path while retaining the call to
# EV_HLDM_CheckTracer. The budget and the weight of the metal ricochet branch
# are inferred from Scout's inlining and block order. The RNG is unchanged.
$(CZ_CLIENT_OUT)/czero/cl_dll/ev_hldm.o: CFLAGS += --param large-unit-insns=12015 \
	--param builtin-expect-probability=60
# Inferred for the ring loop in GenerateSphereVertices. This keeps the same
# six packed index vectors in registers in TriSphere::Draw.
$(CZ_CLIENT_OUT)/czero/cl_dll/particle_shapes.o: CFLAGS += --param builtin-expect-probability=86
endif

ifdef CZ_SERVER_OUT
$(CZ_SERVER_OUT)/%.o: DEFS += $(CZ_COMPAT) -DVALVE_DLL -DCZERO_DLL
# Inferred from the original call sites. These units keep GetGunPosition
# virtual in the firing routines and split off different sets of helpers.
# The CT also inlines StopFollowing(false) in HandleFollowing.
$(CZ_SERVER_OUT)/czero/dlls/counterterrorist.o: CFLAGS += --param inline-unit-growth=0 --param large-unit-insns=11983
$(CZ_SERVER_OUT)/czero/dlls/terrorist.o: CFLAGS += --param inline-unit-growth=0 --param large-unit-insns=12552
# Inferred for HasValidSpecialCoverNode. The first parameter keeps the
# node pointer in the original registers after the middle trace. The second
# preserves the adjacent array-clear and square-root fallback paths.
$(CZ_SERVER_OUT)/czero/dlls/squadmonster.o: CFLAGS += --param builtin-expect-probability=94 \
	--param align-threshold=94
endif
