# A link-only C++ runtime interface preserves the import versions used by
# VGUI and the renderers. The installed system libstdc++.so.6 runs the game.
ifeq ($(CFG),release)
CXX_INTERFACE := $(OUT)/link/interface.so
CXX_ARCHIVE := $(GCC_DIR)/libstdc++_pic.a
$(CXX_INTERFACE): $(VERSION_SCRIPT) $(CXX_ARCHIVE) $(LINUX_DIR)runtime.mk $(LINUX_DIR)Makefile.$(MODULE)
	@mkdir -p $(@D)
	@echo "1ad0d813d45a4bc295c868f8f352dd911ac4d7bfe3f91f7e8297450baddb5e4e  $(CXX_ARCHIVE)" | sha256sum -c --quiet -
	$(CLINK) -m elf_i386 -shared $(HASH_SIZE) -soname libstdc++.so.6 --version-script=$< -o $@ \
		$(GCC_DIR)/crtbeginS.o --whole-archive $(CXX_ARCHIVE) --no-whole-archive \
		$(LIBGCC) $(CRT_DIR)/libc_nonshared.a $(GCC_DIR)/crtendS.o
else
# At -O0 the renderers also import out-of-line string operations. Resolve
# those against Scout directly to get the versions exported at runtime.
CXX_INTERFACE := $(GCC_DIR)/libstdc++.so
endif
