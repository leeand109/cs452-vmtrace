CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pedantic
.PHONY: all clean test
all: vmtrace
vmtrace: main.cpp policies.hpp
	$(CXX) $(CXXFLAGS) main.cpp -o $@
policy_test: policy_test.cpp policies.hpp
	$(CXX) $(CXXFLAGS) policy_test.cpp -o $@
test: vmtrace policy_test
	./policy_test
	./vmtrace -q -p fifo /bin/true
clean:
	rm -f vmtrace policy_test replay
replay: replay.cpp policies.hpp
	$(CXX) $(CXXFLAGS) replay.cpp -o $@
