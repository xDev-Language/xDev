ROOT := ../..
include $(ROOT)/make/common.mk

TARGET := $(ROOT)/lib/libxdev.a

C_SOURCES := $(wildcard *.c)
CXX_SOURCES := $(wildcard *.cpp)
OBJECT_NAMES := $(C_SOURCES:.c=.o) $(CXX_SOURCES:.cpp=.o)
OBJECTS := $(addprefix $(OBJ_DIR)/,$(OBJECT_NAMES))
SHARED_OBJECTS := $(addprefix $(SHARED_OBJ_DIR)/,$(OBJECT_NAMES))

PRG_SOURCES := $(wildcard *.prg)
PRG_OBJECTS := $(addprefix $(OBJ_DIR)/,$(PRG_SOURCES:.prg=.prg.o))
PRG_STAMP := $(OBJ_DIR)/prg.stamp

CPPFLAGS := $(XDEV_CPPFLAGS)
CFLAGS := $(XDEV_CFLAGS)
CXXFLAGS := $(XDEV_CXXFLAGS)
ifeq ($(HOST_PLATFORM),win)
CXXFLAGS += -D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS
endif

# The shared runtime of make dynamic: one copy for the program and all its DLL modules.
# Windows exports every symbol, so the list of exports needs no care. The DLL goes into bin next to xdev,
# so PATH to bin is enough to run programs; the import library libxdev.dll.a goes into lib.
SHARED_CPPFLAGS := $(CPPFLAGS) -DXDEV_BUILDING_DLL
ifeq ($(HOST_PLATFORM),win)
SHARED_TARGET := $(ROOT)/bin/libxdev.dll
SHARED_IMPORT := $(ROOT)/lib/libxdev.dll.a
SHARED_PIC :=
SHARED_LDFLAGS := -shared -Wl,--export-all-symbols -Wl,--out-implib,$(SHARED_IMPORT)
SHARED_LIBS := $(XDEV_WINDOWS_LIBS)
else
SHARED_TARGET := $(ROOT)/lib/libxdev.so
SHARED_IMPORT :=
SHARED_PIC := -fPIC
SHARED_LDFLAGS := -shared -Wl,-soname,libxdev.so
SHARED_LIBS := -lm -lpthread -ldl
endif

.PHONY: all build build-prg build-shared clean

all: build

build: $(TARGET)

build-prg: $(PRG_STAMP)

$(PRG_STAMP): $(TARGET) $(PRG_OBJECTS)
	$(if $(PRG_OBJECTS),$(AR) rs $(TARGET) $(PRG_OBJECTS))
	touch $@

$(OBJ_DIR)/%.prg.o: %.prg $(wildcard $(ROOT)/include/xdev/*.ch) | $(XDEV)
	@mkdir -p $(OBJ_DIR)
	$(XDEV) -c $< -I $(ROOT)/include/xdev -o $@

build-shared: $(SHARED_TARGET)

$(TARGET): $(OBJECTS)
	mkdir -p $(dir $@)
	rm -f $@
	$(AR) rcs $@ $(OBJECTS)

$(SHARED_TARGET): $(SHARED_OBJECTS)
	mkdir -p $(dir $@)
	rm -f $@ $(SHARED_IMPORT)
	$(CXX) $(SHARED_LDFLAGS) -o $@ $(SHARED_OBJECTS) $(SHARED_LIBS)

$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(OBJ_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(SHARED_OBJ_DIR)/%.o: %.c
	@mkdir -p $(SHARED_OBJ_DIR)
	$(CC) $(SHARED_CPPFLAGS) $(CFLAGS) $(SHARED_PIC) -c $< -o $@

$(SHARED_OBJ_DIR)/%.o: %.cpp
	@mkdir -p $(SHARED_OBJ_DIR)
	$(CXX) $(SHARED_CPPFLAGS) $(CXXFLAGS) $(SHARED_PIC) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(SHARED_OBJ_DIR) $(TARGET) $(SHARED_TARGET) $(SHARED_IMPORT)

-include $(OBJECTS:.o=.d) $(SHARED_OBJECTS:.o=.d)
