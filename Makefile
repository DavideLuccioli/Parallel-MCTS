# Compiler and Flags
CC = gcc
CFLAGS = -std=c11 -Wall -Wpedantic
# LDFLAGS = -lm  # Uncomment if math.h is strictly needed later

# Directories
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

# Files
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRCS))
TARGET = $(BIN_DIR)/mcts_seq

# Default Rule
all: directories $(TARGET)

# Link
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Compile
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# Create Directories
directories:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(BIN_DIR)
	@mkdir -p logs

# Clean
clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR) logs

.PHONY: all clean directories