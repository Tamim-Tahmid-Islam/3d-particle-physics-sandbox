# Cross-platform Makefile for C++17 OpenGL & FreeGLUT 3D Particle System
# Supports Linux (g++ with -lGL -lGLU -lglut) and Windows MinGW (-lopengl32 -lglu32 -lfreeglut)

CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Isrc

SRC_DIR  := src
OBJ_DIR  := build
SRCS     := $(wildcard $(SRC_DIR)/*.cpp)
OBJS     := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(SRCS))

ifeq ($(OS),Windows_NT)
    TARGET  := particle_sandbox.exe
    LDFLAGS := -lopengl32 -lglu32 -lfreeglut
else
    TARGET  := particle_sandbox
    LDFLAGS := -lGL -lGLU -lglut -lm
endif

ifeq ($(findstring cmd,$(notdir $(SHELL))),cmd)
    MKDIR_P  = if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
    RM_RF    = if exist "$(subst /,\,$(1))" rmdir /s /q "$(subst /,\,$(1))"
    RM_F     = if exist "$(1)" del /q "$(1)"
else
    MKDIR_P  = mkdir -p $(1)
    RM_RF    = rm -rf $(1)
    RM_F     = rm -f $(1)
endif

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	@$(call MKDIR_P,$(OBJ_DIR))
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	$(call RM_RF,$(OBJ_DIR))
	$(call RM_F,$(TARGET))

run: all
	./$(TARGET)
