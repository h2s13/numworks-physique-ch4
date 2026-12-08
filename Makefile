CC = arm-none-eabi-gcc
NWLINK = npx --yes nwlink@0.0.19

ARCH_FLAGS = -mcpu=cortex-m7 -mthumb -mfpu=fpv5-sp-d16 -mfloat-abi=hard
CFLAGS = $(ARCH_FLAGS) -Os -Wall -Wextra -std=c11 -Isrc
LDFLAGS = $(ARCH_FLAGS) -Wl,--relocatable -nostartfiles --specs=nano.specs
LDLIBS = -lm -lc

SRC_DIR = src
BUILD_DIR = build
OUTPUT_DIR = output

SRCS = $(SRC_DIR)/main.c $(SRC_DIR)/ui.c $(SRC_DIR)/physique.c $(SRC_DIR)/oscillo_guide.c $(SRC_DIR)/lessons.c
OBJS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS)) $(BUILD_DIR)/icon.o
TARGET = $(OUTPUT_DIR)/physique-ch4.nwa

.PHONY: all clean run

all: $(TARGET)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(OUTPUT_DIR):
	mkdir -p $(OUTPUT_DIR)

$(BUILD_DIR)/icon.o: $(SRC_DIR)/icon.png | $(BUILD_DIR)
	$(NWLINK) png-icon-o $< $@

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET): $(OBJS) | $(OUTPUT_DIR)
	$(CC) $(LDFLAGS) $(OBJS) -o $@ $(LDLIBS)

run: $(TARGET)
	$(NWLINK) install-nwa $(TARGET)

clean:
	rm -rf $(BUILD_DIR) $(OUTPUT_DIR)
