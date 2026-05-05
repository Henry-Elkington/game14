CC := clang
TARGET := build/game
SRC_DIR := src
COMPONENT_DIR := $(SRC_DIR)/components
BUILD_DIR := build
RAYLIB_SRC_DIR := vendor/raylib-src
RAYLIB_BUILD_DIR := $(RAYLIB_SRC_DIR)/build

SRCS := $(wildcard $(SRC_DIR)/*.c) $(wildcard $(COMPONENT_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))

CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -O0 -I$(SRC_DIR) -I$(COMPONENT_DIR)
CPPFLAGS := -I$(RAYLIB_SRC_DIR)/src
LDFLAGS := \
	-framework OpenGL \
	-framework Cocoa \
	-framework IOKit \
	-framework CoreVideo \
	-framework CoreAudio
RAYLIB_LIB := $(RAYLIB_BUILD_DIR)/raylib/libraylib.a

all: $(TARGET)

run: all
	./$(TARGET)

raylib: $(RAYLIB_LIB)

$(RAYLIB_LIB):
	cmake -S $(RAYLIB_SRC_DIR) -B $(RAYLIB_BUILD_DIR) \
		-DCMAKE_BUILD_TYPE=Release \
		-DBUILD_EXAMPLES=OFF
	cmake --build $(RAYLIB_BUILD_DIR) -j

$(TARGET): $(OBJS) $(RAYLIB_LIB) | $(BUILD_DIR)
	$(CC) $(OBJS) $(RAYLIB_LIB) -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

clean:
	rm -rf $(BUILD_DIR)

raylib-clean:
	rm -rf $(RAYLIB_BUILD_DIR)

.PHONY: all run raylib clean raylib-clean
