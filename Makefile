CXX ?= g++
CPPFLAGS ?=
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
LDFLAGS ?=
LDLIBS ?= -lncurses

TARGET := terminal-rasterizer
SOURCES := $(wildcard src/*.cpp)
OBJECTS := $(patsubst src/%.cpp,build/%.o,$(SOURCES))
DEPS := $(OBJECTS:.o=.d)

TEST_TARGET := build/rasterizer-tests
TEST_SOURCES := $(wildcard tests/*.cpp) \
	src/quaternion.cpp \
	src/triangle.cpp src/object.cpp src/scene_graph.cpp src/camera.cpp \
	src/rasterizer.cpp src/frame_text.cpp src/pipeline.cpp
GTEST_LIBS ?= -lgtest_main -lgtest

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(LDFLAGS) -pthread $^ $(LDLIBS) -o $@

build/%.o: src/%.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -pthread -MMD -MP -c $< -o $@

build:
	mkdir -p $@

run: $(TARGET)
	./$(TARGET)

# Requires GoogleTest development files. No terminal or ncurses needed.
test: $(TEST_TARGET)
	./$(TEST_TARGET) $(TEST_ARGS)

$(TEST_TARGET): $(TEST_SOURCES) $(wildcard src/*.hpp) Makefile | build
	$(CXX) $(CPPFLAGS) -Isrc $(CXXFLAGS) -pthread $(TEST_SOURCES) $(LDFLAGS) $(GTEST_LIBS) -o $@

clean:
	$(RM) $(OBJECTS) $(DEPS) $(TARGET) $(TEST_TARGET) $(TEST_TARGET).exe

-include $(DEPS)
