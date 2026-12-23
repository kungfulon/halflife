# Reconstructed CEF 1 wrapper archive in extraction order.
CEF_ROOT := external/cef/libcef_dll
CEF_FILES := \
	wrapper/libcef_dll_wrapper.cc \
	cpptoc/app_cpptoc.cc \
	ctocpp/browser_ctocpp.cc \
	cpptoc/client_cpptoc.cc \
	cpptoc/cookie_visitor_cpptoc.cc \
	cpptoc/display_handler_cpptoc.cc \
	cpptoc/drag_handler_cpptoc.cc \
	cpptoc/find_handler_cpptoc.cc \
	cpptoc/focus_handler_cpptoc.cc \
	ctocpp/frame_ctocpp.cc \
	cpptoc/jsdialog_handler_cpptoc.cc \
	cpptoc/keyboard_handler_cpptoc.cc \
	cpptoc/life_span_handler_cpptoc.cc \
	cpptoc/load_handler_cpptoc.cc \
	cpptoc/menu_handler_cpptoc.cc \
	cpptoc/permission_handler_cpptoc.cc \
	ctocpp/post_data_ctocpp.cc \
	ctocpp/post_data_element_ctocpp.cc \
	cpptoc/print_handler_cpptoc.cc \
	cpptoc/proxy_handler_cpptoc.cc \
	cpptoc/render_handler_cpptoc.cc \
	ctocpp/request_ctocpp.cc \
	cpptoc/request_handler_cpptoc.cc \
	ctocpp/response_ctocpp.cc \
	cpptoc/scheme_handler_factory_cpptoc.cc \
	ctocpp/security_details_ctocpp.cc \
	cpptoc/storage_visitor_cpptoc.cc \
	ctocpp/stream_reader_ctocpp.cc \
	cpptoc/task_cpptoc.cc \
	ctocpp/v8context_ctocpp.cc \
	cpptoc/v8context_handler_cpptoc.cc \
	cpptoc/v8handler_cpptoc.cc \
	ctocpp/v8value_ctocpp.cc \
	transfer_util.cpp \
	cpptoc/content_filter_cpptoc.cc \
	ctocpp/domnode_ctocpp.cc \
	cpptoc/domvisitor_cpptoc.cc \
	cpptoc/download_handler_cpptoc.cc \
	ctocpp/drag_data_ctocpp.cc \
	cpptoc/read_handler_cpptoc.cc \
	cpptoc/scheme_handler_cpptoc.cc \
	ctocpp/scheme_handler_callback_ctocpp.cc \
	cpptoc/v8accessor_cpptoc.cc \
	ctocpp/v8exception_ctocpp.cc \
	ctocpp/domdocument_ctocpp.cc \
	cpptoc/domevent_listener_cpptoc.cc \
	ctocpp/domevent_ctocpp.cc
CEF_OBJECTS := $(addprefix $(OUT)/$(CEF_ROOT)/,$(addsuffix .o,$(basename $(CEF_FILES))))
CEF_CXX := g++-4.6
CEF_FLAGS := -m32 -fPIC -fno-rtti -fno-exceptions -fvisibility=hidden -I$(SOURCE_DIR)/external/cef -ffunction-sections -fdata-sections -fno-ident -funwind-tables -O2 -fomit-frame-pointer -maccumulate-outgoing-args -fno-align-functions -fno-align-jumps -fno-align-loops -fno-align-labels -fno-strict-aliasing -msse2 -mfpmath=sse -march=pentium4 -mtune=pentium4

.PHONY: cef
cef: $(CEF_OBJECTS)

$(OUT)/$(CEF_ROOT)/%.o: $(SOURCE_DIR)/$(CEF_ROOT)/%.cc
	@mkdir -p $(@D)
	$(CEF_CXX) $(CEF_FLAGS) -MMD -MP -c $< -o $@

$(OUT)/$(CEF_ROOT)/%.o: $(SOURCE_DIR)/$(CEF_ROOT)/%.cpp
	@mkdir -p $(@D)
	$(CEF_CXX) $(CEF_FLAGS) -MMD -MP -c $< -o $@


# Preserve both of the split popup callbacks and their local clone names.
# The unrecorded archive options are inferred from emitted GCC 4.6 code.
$(OUT)/$(CEF_ROOT)/cpptoc/life_span_handler_cpptoc.o: CEF_FLAGS += --param max-inline-insns-auto=50

$(OUT)/$(CEF_ROOT)/cpptoc/jsdialog_handler_cpptoc.o: CEF_FLAGS += --param early-inlining-insns=12

# The generated callback wrappers are particularly sensitive to the inliner.
# These per-unit limits reproduce the original order and register allocation.
$(OUT)/$(CEF_ROOT)/cpptoc/display_handler_cpptoc.o: CEF_FLAGS += --param max-inline-insns-auto=24
$(OUT)/$(CEF_ROOT)/cpptoc/find_handler_cpptoc.o: CEF_FLAGS += --param early-inlining-insns=8
