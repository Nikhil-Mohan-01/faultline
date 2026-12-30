# make         build the main program (./faultline, from src/main.cc)
# make NAME    build src/NAME.cc. If it has a main(), run it with ./NAME
#              If it has no main() (e.g. make lexer), just check that it and
#              its -impl.cc compile
# make fuzz    build your random tester   (./fuzz)
# make bench   build your benchmark       (./bench)
# make run     build, then start ./faultline
# make test    build, then run every test in tests/
#              One day only: make test DAY=day1
# make clean   delete everything that was built
#
# How the files in src/ fit together:
#   x.cc         interface:       export module x;   (or a partition: export module m:x;)
#   x-impl.cc    implementation:  module x;          (or module m; for a partition of m)
# Module x, or partition m:x, must live in src/x.cc. That is how imports are found.
# Put each import on its own line.

CXX      := g++
CXXFLAGS := -std=c++20 -fmodules -Wall -Wextra -g -O2
DEPFLAGS  = -MMD -MP -Mno-modules -MT $@ -MF $(basename $@).d

ifeq ($(OS),Windows_NT)
  # mkdir, rm, touch and awk come from Git Bash. The extra -e makes make always use it.
  SHELL   := C:/Program Files/Git/bin/sh.exe
  .SHELLFLAGS := -e -c
  EXE     := .exe
  LDFLAGS := -static
else ifeq ($(shell uname -s),Darwin)
  # On a Mac, g++ is really Apple clang, which cannot build this. Use the newest
  # Homebrew GCC instead (brew install gcc). Override with: make CXX=...
  CXX := $(shell ls /opt/homebrew/bin/g++-[0-9]* /usr/local/bin/g++-[0-9]* 2>/dev/null | sort -t- -k2 -n | tail -1)
  ifeq ($(CXX),)
    $(error GCC not found. Install it with: brew install gcc)
  endif
  # macOS and GCC headers define NULL differently, which makes some mixes of
  # "import <...>;" fail. Give them all the same definition.
  CXXFLAGS += -DNULL=__null
endif

# Sort the files in src/: implementations (*-impl.cc), programs (contain a
# main()), and interfaces. All but the programs are linked into every program.
# (cat, not $(file <...), because the make that comes with macOS is too old for it.)
SRCS  := $(wildcard src/*.cc)
IMPLS := $(filter %-impl.cc,$(SRCS))
HAS_MAIN := main(%
MAINS := $(foreach f,$(filter-out $(IMPLS),$(SRCS)),$(if $(filter $(HAS_MAIN),$(shell cat $f)),$f))
PARTS := $(filter-out $(IMPLS) $(MAINS),$(SRCS))
LIB   := $(PARTS:src/%.cc=build/%.o) $(IMPLS:src/%.cc=build/%.o)
PROGS := $(filter-out main,$(MAINS:src/%.cc=%))

all: faultline$(EXE)

faultline$(EXE): build/main.o $(LIB)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

$(PROGS:%=%$(EXE)): %$(EXE): build/%.o $(LIB)
	$(CXX) $(CXXFLAGS) $^ $(LDFLAGS) -o $@

# Short names: "make fuzz" for fuzz.exe, "make main", "make lexer"
ifneq ($(EXE),)
faultline $(PROGS): %: %$(EXE)
.PHONY: faultline $(PROGS)
endif
main: faultline$(EXE)
$(foreach p,$(PARTS:src/%.cc=%),$(eval $p: $(filter build/$p.o build/$p-impl.o,$(LIB))))
$(IMPLS:src/%.cc=%): %: build/%.o

# Compiling an interface also writes its compiled module to gcm.cache/, so
# files that import it must be compiled after it.
build/%.o: src/%.cc
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

# Standard headers: import <x>; The result goes in gcm.cache/, and
# build/std/x.unit just records when that was done.
build/std/%.unit:
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c -x c++-system-header $*
	@touch $@

# Work out the compile order. Read each file's import lines, and the "module x;"
# line of each implementation, and write rules like
#   build/parser.o: build/lexer.o build/std/vector.unit
define FIND_IMPORTS
BEGIN { n = split(srcs, s, " "); for (i = 1; i <= n; i++) known[s[i]] = 1 }
{ sub(/\r$$/, ""); sub(/\/\/.*/, "") }
!/^[ \t]*((export[ \t]+)?import[ \t<:]|module[ \t]+[A-Za-z_])/ { next }
{
  obj = FILENAME; sub(/^src\//, "build/", obj); sub(/\.cc$$/, ".o", obj)
  name = $$0
  sub(/^[ \t]*(export[ \t]+)?(import|module)[ \t]*/, "", name)
  sub(/[ \t]*;.*/, "", name)
  if (name ~ /^</) { gsub(/[<> \t]/, "", name); print obj ": build/std/" name ".unit"; next }
  sub(/^.*:/, "", name)
  if (("src/" name ".cc") in known) print obj ": build/" name ".o"
}
endef
export FIND_IMPORTS

build/imports.mk: $(SRCS) Makefile
	@mkdir -p $(@D)
	@awk -v srcs="$(SRCS)" "$$FIND_IMPORTS" $(SRCS) > $@

run: faultline$(EXE)
	./faultline$(EXE)

test: faultline$(EXE)
	./runSuite.sh $(DAY)

clean:
	rm -rf build gcm.cache faultline$(EXE) $(PROGS:%=%$(EXE))

.DELETE_ON_ERROR:
.SECONDARY:
.PHONY: all main run test clean $(PARTS:src/%.cc=%) $(IMPLS:src/%.cc=%)
ifneq ($(MAKECMDGOALS),clean)
include build/imports.mk
endif
-include $(filter-out build/imports.mk,$(wildcard build/*.d))
