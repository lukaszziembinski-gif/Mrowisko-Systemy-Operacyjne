PROGRAMS := krolowa mrowka
DEBUG_DIR := build/debug
DEBUG_PROGRAMS := $(addprefix $(DEBUG_DIR)/,$(PROGRAMS))

CXXFLAGS ?= -Wall -Wextra -Wpedantic
COMMON_FLAGS := -std=c++20 -pthread
RELEASE_FLAGS ?= -O2
DEBUG_FLAGS ?= -O0 -g3

.PHONY: all debug clean

all: $(PROGRAMS)

debug: $(DEBUG_PROGRAMS)

$(PROGRAMS): %: %.cc Semaphore.h Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON_FLAGS) $(RELEASE_FLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(DEBUG_PROGRAMS): $(DEBUG_DIR)/%: %.cc Semaphore.h Makefile | $(DEBUG_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(COMMON_FLAGS) $(DEBUG_FLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(DEBUG_DIR):
	mkdir -p $@

clean:
	$(RM) $(PROGRAMS) $(DEBUG_PROGRAMS)
