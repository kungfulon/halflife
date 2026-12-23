# Protobuf runtime. Only the 4.5.1 cross compiler and its headers come from
# the GCC sysroot. The generated browser messages use the GoldSrc profile.
PB_ROOT := external/google/protobuf
vpath google/protobuf/% $(SOURCE_DIR)/external
PB_FILES := \
	stubs/common.cc \
	message_lite.cc \
	repeated_field.cc \
	wire_format_lite.cc \
	io/coded_stream.cc \
	io/zero_copy_stream_impl_lite.cc \
	descriptor.cc \
	descriptor.pb.cc \
	descriptor_database.cc \
	extension_set_heavy.cc \
	generated_message_reflection.cc \
	message.cc \
	reflection_ops.cc \
	text_format.cc \
	unknown_field_set.cc \
	wire_format.cc \
	io/tokenizer.cc \
	io/zero_copy_stream_impl.cc \
	extension_set.cc \
	io/zero_copy_stream.cc \
	stubs/strutil.cc \
	stubs/substitute.cc \
	stubs/structurally_valid.cc
PB_OBJECTS := $(addprefix $(OUT)/$(PB_ROOT)/,$(PB_FILES:.cc=.o))
PB_CXX := $(SYSROOT)/chromehtml-gnu451/bin/i686-linux-gnu-g++
PB_FLAGS := -m32 -march=pentium4 -mtune=pentium4 -O0 -fvisibility=hidden -I. -isystem /usr/include/i386-linux-gnu

.PHONY: protobuf
protobuf: $(PB_OBJECTS)

# Make reads the dependency target in linux/. GCC writes the object and
# dependency file after changing to external/, so give it an absolute path.
$(OUT)/$(PB_ROOT)/%.o: $(SOURCE_DIR)/$(PB_ROOT)/%.cc $(SYSROOT)/chromehtml-gnu451/build.json
	@mkdir -p $(@D)
	cd $(SOURCE_DIR)/external && $(PB_CXX) $(PB_FLAGS) -MMD -MP -MT $@ \
		-c google/protobuf/$*.cc -o $(abspath $@)
