# FastFoodSys: GCC / MinGW-w64 build. Windows is the supported platform;
# the non-Windows branches are kept but untested.
#
#   make         build the program   (bin/FFS.EXE, or bin/ffs on POSIX)
#   make test    build and run the unit tests
#   make analyze check all code with the GCC static analyser
#   make asan    run the unit tests under ASan + UBSan (Linux only)
#   make clean   remove bin/ and obj/
#
# On Windows use "mingw32-make" instead of "make".

# make predefines CC as "cc", which MinGW does not ship.
ifeq ($(origin CC),default)
CC := gcc
endif
CFLAGS   ?= -O2 -g
FFS_CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -Werror -MMD -MP -Isrc

OBJ  := obj
BIN  := bin

# Platform files are chosen by suffix: *_win32.c, or *_ansi.c and *_posix.c.
ifeq ($(OS),Windows_NT)
SHELL    := cmd.exe
APP      := $(BIN)/FFS.EXE
TEST_APP := $(BIN)/ffs_tests.exe
SKIP     := %_ansi.c %_posix.c
MKDIR     = @if not exist "$(subst /,\,$(@D))" mkdir "$(subst /,\,$(@D))"
RUN       = $(subst /,\,$(1))
else
APP      := $(BIN)/ffs
TEST_APP := $(BIN)/ffs_tests
SKIP     := %_win32.c
MKDIR     = @mkdir -p "$(@D)"
RUN       = ./$(1)
endif

# The ODBC backend is optional (E8) and never part of the default build.
SKIP += %/store_odbc.c

SRCS      := $(filter-out $(SKIP),$(wildcard src/*.c src/*/*.c))
TEST_SRCS := $(wildcard tests/*.c)
OBJS      := $(SRCS:%.c=$(OBJ)/%.o)
TEST_OBJS := $(filter-out $(OBJ)/src/main.o,$(OBJS)) $(TEST_SRCS:%.c=$(OBJ)/%.o)

.PHONY: all objects test analyze asan clean

all: $(APP)

$(APP): $(OBJS)
	$(MKDIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(TEST_APP): $(TEST_OBJS)
	$(MKDIR)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

$(OBJ)/%.o: %.c Makefile
	$(MKDIR)
	$(CC) $(FFS_CFLAGS) $(CFLAGS) -c -o $@ $<

test: $(TEST_APP)
	$(call RUN,$(TEST_APP))

# -O1 keeps inlining low, which gives the analyser clearer code to follow.
objects: $(OBJS) $(TEST_OBJS)

analyze:
	$(MAKE) objects OBJ=obj/analyze CFLAGS="-O1 -g -fanalyzer"

ifeq ($(OS),Windows_NT)
asan:
	$(error "make asan" needs Linux: MinGW GCC has no AddressSanitizer)

clean:
	@if exist $(BIN) rmdir /s /q $(BIN)
	@if exist $(OBJ) rmdir /s /q $(OBJ)
else
# Separate folders, so sanitized and normal objects never mix.
asan:
	$(MAKE) test OBJ=obj/asan BIN=bin/asan \
	    CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"

clean:
	rm -rf $(BIN) $(OBJ)
endif

-include $(OBJS:.o=.d) $(TEST_OBJS:.o=.d)
