CC       ?= cc
CFLAGS   := -Wall -Wextra -std=c11 -O2
CPPFLAGS := -Iinclude -MMD -MP
LDFLAGS  :=
LDLIBS   :=

TARGET    := app
SRC_DIR   := src
BUILD_DIR := build

SRCS := $(shell find $(SRC_DIR) -name '*.c')
OBJS := $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all
all: $(BUILD_DIR)/$(TARGET)

$(BUILD_DIR)/$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CC) $(LDFLAGS) $^ -o $@ $(LDLIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

-include $(DEPS)

.PHONY: run clean debug
run: all
	./$(BUILD_DIR)/$(TARGET)

debug: CFLAGS := -Wall -Wextra -std=c11 -g3 -Og -fsanitize=address,undefined
debug: LDFLAGS += -fsanitize=address,undefined

debug: clean all

clean:
	rm -rf $(BUILD_DIR)

