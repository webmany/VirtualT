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

# Windows: "make WIN=64" or "make WIN=32" cross-compiles virtualt.exe and
# vt_client.exe into win64 or win32 with MinGW-w64 (brew install mingw-w64)
# against an FLTK 1.4 built with the same compiler, found at FLTKWIN
# (default ../fltk-win64 or ../fltk-win32).  Objects go in obj-win64 /
# obj-win32.
ifneq ($(WIN),)
ifeq ($(WIN),64)
WINTRIPLE	=	x86_64-w64-mingw32
else ifeq ($(WIN),32)
WINTRIPLE	=	i686-w64-mingw32
else
$(error WIN must be 32 or 64)
endif
CROSS_COMPILE	=	$(WINTRIPLE)-
FLTKWIN		?=	$(abspath ../fltk-win$(WIN))
FLTKCONFIG	=	$(FLTKWIN)/bin/fltk-config
WINDRES		=	$(WINTRIPLE)-windres
EXE		=	.exe
else
-include $(shell uname).mk
endif

# ====================================
# Define base gcc compiler environment
# ====================================
SRCDIR		=	 src
ifneq ($(WIN),)
OBJDIR		=    obj-win$(WIN)
DEPDIR		=    .dep-win$(WIN)
# The .exe files go in win64 or win32, so the two builds don't overwrite
# each other
BINDIR		=    win$(WIN)
else
OBJDIR		=    obj
DEPDIR		=    .dep
endif

# Optimize only if not debug mode
ifeq ($(DEBUG),)
OPTIMIZE	=	-O2
endif

# On Windows, src/io.h would hide the system <io.h> if src were a -I path,
# so the project folders are only searched for #include "..." there
ifneq ($(WIN),)
INCDIR		=	-iquote
else
INCDIR		=	-I
endif
CFLAGS		+=	 $(INCDIR) $(SRCDIR)/FLU $(OPTIMIZE) $(DEBUG) -fsigned-char
CPPFLAGS	+=	 $(INCDIR) $(SRCDIR) $(OPTIMIZE) $(DEBUG)
VIRTUALT	=	 $(if $(BINDIR),$(BINDIR)/)virtualt$(EXE)
CLIENT		=	 $(if $(BINDIR),$(BINDIR)/)vt_client$(EXE)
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
FLTKCONFIG  ?=  $(shell which fltk-config)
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
ifneq ($(WIN),)
# Static FLTK and a static C/C++ runtime, so the .exe needs no MinGW DLLs.
# The -mwindows from fltk-config makes it a GUI program (no console window).
CFLAGS		+=	-DWIN32 -D_WINDOWS -D_CRT_SECURE_NO_DEPRECATE
CPPFLAGS	+=	-DWIN32 -D_WINDOWS -D_CRT_SECURE_NO_DEPRECATE -std=gnu++14
FLTKLIB		=	$(shell $(FLTKCONFIG) --use-images --ldstaticflags)
LDFLAGS		+=	-static -static-libgcc -static-libstdc++ -s
LIBFILES	=	$(FLTKLIB) -lws2_32 -lwsock32 -lwinmm -lcomctl32 -lgdi32 -lole32 -luuid -lcomdlg32 -lshell32 -lstdc++ -lpthread
RESOBJ		=	$(OBJDIR)/VirtualT_res.o
# vt_client is a console program and needs only Winsock
CLIENT_LIBS	=	-lws2_32 -lstdc++
else ifdef DARWIN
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
ifneq ($(WIN),)
VT_EXCLUDES =   clientsocket.cpp vt_client_main.cpp
else
VT_EXCLUDES =   inet_pton.c clientsocket.cpp vt_client_main.cpp
endif
SOURCES		=   $(filter-out $(VT_EXCLUDES),$(patsubst $(SRCDIR)/%,%,$(VT_SOURCES)))

# =================================
# Define source files for vt_client
# =================================
CLIENT_SRC	=	clientsocket.cpp vt_client_main.cpp socket.cpp
ifneq ($(WIN),)
CLIENT_SRC	+=	inet_pton.c
endif

# =============================
# Define the object files
# =============================
OBJTMP		=	$(SOURCES:.c=.o)
OBJTMP2		=	$(OBJTMP:.cpp=.o)
OBJECTS		=	$(patsubst %,$(OBJDIR)/%,$(OBJTMP2))

# Objects for the vt_client
CLIENT_OTMP	=	$(patsubst %.c,%.o,$(CLIENT_SRC:.cpp=.o))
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
	@mkdir -p $(OBJDIR) $(BINDIR)

#Include our built dependencies
-include $(DEPS)

# ========================
# Rule to build VirtualT
# ========================
$(VIRTUALT):	$(OBJECTS) $(RESOBJ)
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
	$(CC) $(LDFLAGS) $(OBJECTS) $(RESOBJ) $(LIBFILES) -o $@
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
	$(CC) $(LDFLAGS) $(CLIENT_OBJS) $(or $(CLIENT_LIBS),$(LIBFILES)) -o $@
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

# Windows resources (icon, version info)
$(OBJDIR)/VirtualT_res.o: VirtualT.rc icons/virtualt.ico
	@echo "Compiling" VirtualT.rc
	$(WINDRES) -I $(SRCDIR) -I . $< -o $@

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

# ==================================================================
# Windows installer: "make WIN=64 installer" or "make WIN=32 installer"
# builds win64/VirtualT-<version>-windows-x64-setup.exe (or win32/...-x86)
# with NSIS 3 (brew install makensis, apt install nsis, or MSYS2's nsis)
# ==================================================================
ifneq ($(WIN),)
MAKENSIS	?=	makensis
VT_VERSION	=	$(shell sed -n 's/^\#define[ \t]*VERSION[ \t]*"\(.*\)"/\1/p' $(SRCDIR)/VirtualT.h)
VT_ARCH		=	$(if $(filter 64,$(WIN)),x64,x86)
INSTALLER	=	$(BINDIR)/VirtualT-$(VT_VERSION)-windows-$(VT_ARCH)-setup.exe

.PHONY: installer
installer: all
	@echo "Building" $(INSTALLER)
	$(MAKENSIS) -V2 -DVERSION=$(VT_VERSION) -DARCH=$(VT_ARCH) -DBINDIR=$(BINDIR) \
		-DOUTFILE=$(INSTALLER) installer/virtualt.nsi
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
	-rm -f $(VIRTUALT) $(CLIENT) $(if $(BINDIR),$(BINDIR)/*-setup.exe)
	$(if $(BINDIR),rmdir $(BINDIR) 2>/dev/null || true)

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
	@echo "  Windows: make WIN=64 or make WIN=32 cross-compiles with MinGW-w64,"
	@echo "           using an FLTK 1.4 built with it at FLTKWIN (see README.md)"
	@echo

