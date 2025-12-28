CC = gcc
NVCC = nvcc

CFLAGS = -std=c99 -Wall -Wextra -fopenmp

LIBS_CPU = -lm -fopenmp
LIBS_GPU = -lm  -lcudart 

BIN_DIR = bin
OBJ_DIR = obj

all: directories $(BIN_DIR)/mcts_omp $(BIN_DIR)/mcts_cuda

$(BIN_DIR)/mcts_omp: $(OBJ_DIR)/gridworld.o $(OBJ_DIR)/mcts_omp.o $(OBJ_DIR)/main.o
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS_CPU)

$(BIN_DIR)/mcts_cuda: $(OBJ_DIR)/gridworld.o $(OBJ_DIR)/mcts_cuda.o $(OBJ_DIR)/main_cuda.o $(OBJ_DIR)/cuda_rollout.o
	$(CC) $(CFLAGS) -o $@ $^ $(LIBS_GPU)

$(OBJ_DIR)/gridworld.o: src/gridworld.c
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/main.o: src/main.c
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/main_cuda.o: src/main.c
	$(CC) $(CFLAGS) -DENABLE_GPU -c $< -o $@

$(OBJ_DIR)/mcts_omp.o: src/mcts.c
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/mcts_cuda.o: src/mcts.c
	$(CC) $(CFLAGS) -DENABLE_GPU -c $< -o $@

$(OBJ_DIR)/cuda_rollout.o: src/cuda_rollout.cu
	$(NVCC) -c $< -o $@

directories:
	@mkdir -p $(OBJ_DIR) $(BIN_DIR) logs

clean:
	rm -rf $(OBJ_DIR) $(BIN_DIR) logs

.PHONY: all clean directories