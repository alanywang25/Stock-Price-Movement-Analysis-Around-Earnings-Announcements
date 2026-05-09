# =========================================================================
#  Makefile -- FRE-GY 6883 Final Project (Spring 2026)
#
#  Builds the `FinalProject` executable from every translation unit in the
#  project root and in include/. Links against libcurl (used by
#  EODMarketData) at link time. gnuplot is invoked at runtime via
#  popen("gnuplot -persist", ...), so there is no link-time dependency on
#  it -- just make sure `gnuplot` is on PATH when you choose menu option 4.
#
#  Quick start:
#      make            # build FinalProject
#      make run        # build and run
#      make clean      # remove objects + executable
#
#  Prerequisites:
#      - g++ with C++14 support
#      - libcurl development headers (libcurl4-openssl-dev / libcurl-devel
#        / `brew install curl` etc.)
#      - gnuplot installed (only needed at runtime for menu option 4)
# =========================================================================

# ---- Toolchain & flags ---------------------------------------------------
CXX      := g++

# -Iinclude is REQUIRED:
#   LinearAlgebra.cpp does `#include "LinearAlgebra.h"` (no `include/`
#   prefix) and that header lives under include/. Without -Iinclude the
#   build will fail on that one TU.
CXXFLAGS := -Wall -Wextra -std=c++14 -O2 -Iinclude

LDFLAGS  :=
LDLIBS   := -lcurl

TARGET   := FinalProject

SOURCES  := FinalProject.cpp \
            Gnuplot.cpp \
            LinearAlgebra.cpp \
            include/EODMarketData.cpp \
            Display.cpp \
            Export.cpp \
            Visualization.cpp \
            Bootstrapping.cpp \
            DataLoader.cpp \
            Utils.cpp

OBJECTS  := $(SOURCES:.cpp=.o)

HEADERS  := $(wildcard include/*.h)

.PHONY: all clean run rebuild

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) $(OBJECTS) $(LDLIBS) -o $@

%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

rebuild: clean all

run: $(TARGET)
	./$(TARGET)
