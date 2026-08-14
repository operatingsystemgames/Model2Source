# Simple Makefile for Model2SourceCpp
# Requires: g++ or clang++, assimp, glm

CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2
INCLUDES = -I. -Isrc/include -Isrc/exporter -Isrc/importer -Isrc/qc -Isrc/core -Isrc/cli -Isrc/vtfcmd -Isrc/mdl
LIBS = -lassimp -lglm -lOpenGL

SRCS = src/cli/main.cpp \
       src/core/ModelConverter.cpp \
       src/importer/ModelImporter.cpp \
       src/exporter/SmdWriter.cpp \
       src/qc/QcGenerator.cpp \
       src/vtfcmd/VtfCmd.cpp \
       src/mdl/MdlCompiler.cpp

OBJS = $(SRCS:.cpp=.o)
TARGET = Model2SourceCpp

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean