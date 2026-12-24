ROOT := ../..
include $(ROOT)/make/common.mk

# the 9x18 bitmap font of the screen drivers without a font of their own; bdf-to-xfont.c makes xfont-9x18.h
# and src/xfont-9x18.c
LIBRARY := fonts
LIBRARY_CPPFLAGS := -I.
LIBRARY_DEPENDS := xfont-9x18.h

include $(ROOT)/make/user-lib.mk
