# The SDK supplies pm_math.c at the shared path. Keep the cstrike object
# name and the two CS movement sources in their original link positions.
OBJECT_UNITS := $(patsubst pm_shared/pm_math.c,cstrike/pm_shared/pm_math.c,$(UNITS))
$(OUT)/cstrike/pm_shared/pm_math.o: $(SOURCE_DIR)/pm_shared/pm_math.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(INCLUDEDIRS) $(DEFS) -MMD -MP -c $< -o $@

# The game process provides the unversioned math imports. Check them with
# a strict, disposable link without adding libm to either DLL's DT_NEEDED.
STRICT_LIBS := -lm
