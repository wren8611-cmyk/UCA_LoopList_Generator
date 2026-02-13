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