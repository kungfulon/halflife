# Software client engine. HW_ENGINE selects the shared client interfaces.
ifndef MODULE
include Makefile.recovered
else
include $(TOOLS)/sw/units.mk
# glHud.c is an empty unit placed just before the console.
ENGINE_SOURCES := $(foreach u,$(filter-out engine/glHud.c,$(SW_UNITS)),\
	$(if $(filter engine/CONSOLE.C,$(u)),engine/glHud.c) $(u))
ENGINE_DEFS := -DHW_ENGINE -DSW_ENGINE
include $(LINUX_DIR)renderer.mk
endif
