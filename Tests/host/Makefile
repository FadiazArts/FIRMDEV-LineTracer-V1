ROOT     := ../..
CXX      ?= g++
CXXFLAGS := -std=gnu++14 -Wall -Wextra -Werror -O0 -g \
            -I$(ROOT)/Core/Inc -I$(ROOT)/Core/Inc/Services -I$(ROOT)/Core/Inc/Helper

SOURCES  := test_main.cpp \
            $(ROOT)/Core/Inc/Services/LineDecoder.cpp \
            $(ROOT)/Core/Inc/Services/PIDComputationService.cpp \
            $(ROOT)/Core/Inc/Services/PathPlanningService.cpp \
            $(ROOT)/Core/Inc/Helper/String/StringLite.cpp

run_tests: $(SOURCES) $(wildcard $(ROOT)/Core/Inc/Services/*.h $(ROOT)/Core/Inc/Helper/String/*.h)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $@
	./run_tests

clean:
	rm -f run_tests

.PHONY: clean
