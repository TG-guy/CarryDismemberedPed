CXX      := x86_64-w64-mingw32-g++
DLLTOOL  := x86_64-w64-mingw32-dlltool
CXXFLAGS ?= -O2 -std=c++20 -Wall -Wextra
LDFLAGS  ?= -static -shared

BUILD_DIR := build
LIB_VH    := $(BUILD_DIR)/libViceHook.a
TARGET    := release/CarryDismemberedPed.asi

.PHONY: all clean

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

release:
	mkdir -p release

$(LIB_VH): sdk/ViceHook.def | $(BUILD_DIR)
	$(DLLTOOL) -d sdk/ViceHook.def -l $(LIB_VH)

$(TARGET): src/CarryDismemberedPed.cpp $(LIB_VH) | release
	$(CXX) $(CXXFLAGS) $(LDFLAGS) src/CarryDismemberedPed.cpp $(LIB_VH) -o $(TARGET)

clean:
	rm -rf $(BUILD_DIR)
