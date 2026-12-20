CXX      = g++
CXXFLAGS = -O3 -I ./include

TARGETS = gen_lst loadlst

all: $(TARGETS)

gen_lst: progs/gen_lst.cxx
	$(CXX) $(CXXFLAGS) $< -o $@

loadlst: progs/loadlst.cxx
	$(CXX) $(CXXFLAGS) $< -o $@

clean:
	rm -f $(TARGETS)

.PHONY: all clean

# ---- general loop-list generator (C++17, no boost, no OpenMP) ----
CXXFLAGS_GENERAL = -std=c++17 -O2 -Wall -Wextra -I ./include
GENERAL_HEADERS  = $(wildcard include/General/*.hxx) $(wildcard include/Core/*.hxx)
GENERAL_REVISION = $(if $(shell git rev-parse HEAD 2>/dev/null),$(shell git rev-parse HEAD)$(shell git diff --quiet HEAD 2>/dev/null || echo -dirty),unknown)

general: gen_lst_general test_general

gen_lst_general: progs/gen_lst_general.cxx $(GENERAL_HEADERS) FORCE
	$(CXX) $(CXXFLAGS_GENERAL) -DGENERAL_GIT_REVISION='"$(GENERAL_REVISION)"' $< -o $@

test_general: progs/test_general.cxx $(GENERAL_HEADERS) include/PermutationTables.hxx
	$(CXX) $(CXXFLAGS_GENERAL) $< -o $@

check: test_general
	./test_general

clean_general:
	rm -f gen_lst_general test_general

FORCE:
.PHONY: general check clean_general FORCE
