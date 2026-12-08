# ===============================================
# Makefile for VirtualT.  Notice that the order
# of the fltk_images and fltk libraries in the
# LIBFILES definition is order dependent.
#
# This Makefile builds silently except to echo
# the current compile file.  To see the actual
# build commands, comment out the .SILENT:
# line below.
# ===============================================
.SILENT:

-include $(shell uname).mk

# ====================================
# Define base gcc compiler environment
# ====================================
SRCDIR		=	 src
OBJDIR		=    obj
DEPDIR		=    .dep

# Optimize only if not debug mode
ifeq ($(DEBUG),)
OPTIMIZE	=	-O2
endif

CFLAGS		+=	 -I $(SRCDIR)/FLU $(OPTIMIZE) $(DEBUG) -fsigned-char
CPPFLAGS	+=	 -I $(SRCDIR) $(OPTIMIZE) $(DEBUG)
VIRTUALT	=	 virtualt
CLIENT		=	 vt_client
ifndef CC
  CC		=    $(CROSS_COMPILE)gcc
else
  ifdef CROSS_COMPILE
    CC		=    $(CROSS_COMPILE)gcc
  endif
endif

# =============================
# Find the FLTK libs
# =============================
FLTKCONFIG  =   $(shell which fltk-config)
ifneq ($(FLTKCONFIG),)
FLTKLIB     =   $(shell $(FLTKCONFIG) --use-images --libs)
CFLAGS      +=  $(shell $(FLTKCONFIG) --use-images --cflags)
CPPFLAGS    +=  $(shell $(FLTKCONFIG) --use-images --cxxflags)
endif

ifeq ($(FLTKLIB),)
ifneq ($(FLTKDIR),)
FLTKLIB     =   $(FLTKDIR)/lib/libfltk.a
CFLAGS      +=  -I$(FLTKDIR)
CPPFLAGS    +=  -I$(FLTKDIR)
endif
endif

# ================================
# Define our linker flags and libs
# ================================
ifdef DARWIN
# macOS: FLTK draws with Cocoa; its --ldflags bring the frameworks and libs.
# Build for every supported architecture (arm64, x86_64) that FLTK's library
# has: a universal FLTK gives a universal VirtualT. ARCHS="..." overrides,
# MACOSX_MIN=11.0 sets the oldest macOS it runs on. (Dependency files are
# made without the -arch flags: clang can't make them for several at once.)
MAC_ARCHS	:=	arm64 x86_64
FLTK_ARCHS	:=	$(shell lipo -archs $(lastword $(shell $(FLTKCONFIG) --libs)) 2>/dev/null)
ARCHS		?=	$(filter $(MAC_ARCHS),$(FLTK_ARCHS))
ifeq ($(strip $(ARCHS))$(filter clean info,$(MAKECMDGOALS)),)
$(error No supported architecture ($(MAC_ARCHS)) in FLTK's library; is fltk-config FLTK 1.4?)
endif
ARCHFLAGS	:=	$(foreach a,$(ARCHS),-arch $(a)) $(if $(MACOSX_MIN),-mmacosx-version-min=$(MACOSX_MIN))
CFLAGS		+=	$(ARCHFLAGS)
CPPFLAGS	+=	$(ARCHFLAGS)
LDFLAGS		+=	$(ARCHFLAGS) $(shell $(FLTKCONFIG) --use-images --ldflags)
LIBFILES	=	-lc++ -lm -lpthread
$(info Building for $(ARCHS))
else
LDFLAGS		+=	$(shell $(FLTKCONFIG) --use-images --ldflags) -L/usr/X11R6/lib
LIBFILES	=	-lstdc++ $(FLTKLIB) -lm -lc -lX11 -lpthread -ldl -ljpeg -lpng -lXft -lXinerama -lfontconfig -lXext
endif

# ====================================
# Define all source files for VirtualT
# ====================================
VT_SOURCES	=   $(wildcard $(SRCDIR)/*.c) $(wildcard $(SRCDIR)/*.cpp)
VT_EXCLUDES =   inet_pton.c clientsocket.cpp vt_client_main.cpp
SOURCES		=   $(filter-out $(VT_EXCLUDES),$(patsubst $(SRCDIR)/%,%,$(VT_SOURCES)))

# =================================
# Define source files for vt_client
# =================================
CLIENT_SRC	=	clientsocket.cpp vt_client_main.cpp socket.cpp

# =============================
# Define the object files
# =============================
OBJTMP		=	$(SOURCES:.c=.o)
OBJTMP2		=	$(OBJTMP:.cpp=.o)
OBJECTS		=	$(patsubst %,$(OBJDIR)/%,$(OBJTMP2))

# Objects for the vt_client
CLIENT_OTMP	=	$(CLIENT_SRC:.cpp=.o)
CLIENT_OBJS	=	$(patsubst %,$(OBJDIR)/%,$(CLIENT_OTMP))

# ==========================================
# Declare auto-generated dependencies rules
# ==========================================
OTMP        =   $(OBJECTS) $(CLIENT_OBJS)
DEPS        =   $(patsubst $(OBJDIR)/%.o,$(DEPDIR)/%.d,$(OTMP))

# ===========================================================
# Rule for building all exectuables.  Must be the 1st target.
# ===========================================================
all:	init $(VIRTUALT) $(CLIENT)

.PHONY: init
init:
	@mkdir -p $(DEPDIR)
	@mkdir -p $(OBJDIR)

#Include our built dependencies
-include $(DEPS)

# ========================
# Rule to build VirtualT
# ========================
$(VIRTUALT):	$(OBJECTS)
ifndef FLTKLIB
	@echo "FLTKDIR environment variable must be set first!"
	@echo "Or install the FLTK libraries"
	exit 1
else
	# Test if FLTK libraries built
	for ONE_FLTKLIB in $(FLTKLIB); do \
		if ! test -f $(ONE_FLTKLIB); then \
			echo "Please ensure the FLTK, JPEG, PNG and ZLIB libraries and run make again"; \
			exit 1; \
		fi; \
	done
	@echo "Linking" $(VIRTUALT)
	$(CC) $(LDFLAGS) $(OBJECTS) $(LIBFILES) -o $@
endif

# ========================
# Rule to build vt_client
# ========================
$(CLIENT):		$(CLIENT_OBJS)
ifndef FLTKLIB
	@echo "FLTKDIR environment variable must be set first!"
	@echo "Or install the FLTK libraries"
	exit 1
else
	@echo "Linking" $(CLIENT)
	$(CC) $(LDFLAGS) $(CLIENT_OBJS) $(LIBFILES) -o $@
endif

# ============================================================
# Rule for compiling source files.  Define rule for CPP first.
# ============================================================
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
ifndef FLTKLIB
	@echo "FLTKDIR environment variable must be set first!"
	@echo "Or install the FLTK libraries"
	exit 1
else
	@echo "Compiling" $*.cpp
	$(CC) $(CPPFLAGS) -c $< -o $@
	@$(CC) -MM -MT $(OBJDIR)/$*.o $(filter-out -arch $(ARCHS),$(CPPFLAGS)) $(SRCDIR)/$*.cpp > $(DEPDIR)/$*.d
endif

# Now the rule for C files
$(OBJDIR)/%.o: $(SRCDIR)/%.c
ifndef FLTKLIB
	@echo "FLTKDIR environment variable must be set first!"
	@echo "Or install the FLTK libraries"
	exit 1
else
	@echo "Compiling" $*.c
	$(CC) $(CFLAGS) -c $< -o $@
	@$(CC) -MM -MT $(OBJDIR)/$*.o $(filter-out -arch $(ARCHS),$(CFLAGS)) $(SRCDIR)/$*.c > $(DEPDIR)/$*.d
endif

# =============================
# Rule to clean all build files
# =============================
.PHONY: clean
clean:
	@echo "=== cleaning ===";
	@echo "Objects..."
	@-rm -rf $(OBJDIR) $(DEPDIR)
	@echo "Executables..."
	-rm -f virtualt 
	-rm -rf vt_client

# ================================================
# Provide info for building FLTK
# Windows, Linux, etc.
# ================================================
.PHONY: info
info:
	@echo
	@echo "Virtual T make Info"
	@echo "==================="
	@echo "  To build VirtualT you need FLTK 1.4 (with fltk-config) and"
	@echo "  the jpeg, png and zlib libraries."
	@echo
	@echo "  macOS:  brew install fltk"
	@echo "  Linux:  install your distribution's FLTK 1.4 development package"
	@echo

