ROOT := ../..
include $(ROOT)/make/common.mk

# PNG pictures are unpacked with zlib from libxzlib.a and the font 9x18 comes from libxfonts.a;
# the DLL keeps both inside
LIBRARY := gui
LIBRARY_PLATFORM := win
LIBRARY_CFLAGS := -fms-extensions
LIBRARY_DEPENDS := ../fonts/xfont-9x18.h
LIBRARY_SHARED := $(ROOT)/lib/xdev/libxzlib.a $(ROOT)/lib/xdev/libxfonts.a

include $(ROOT)/make/user-lib.mk
