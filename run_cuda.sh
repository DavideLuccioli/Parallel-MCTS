#!/bin/bash
#SBATCH --job-name=mcts_bench
#SBATCH --output=cuda_bench_%j.csv
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --partition=l40
#SBATCH --gres=gpu:1
#SBATCH --time=00:30:00

mkdir -p results
make clean > /dev/null
make > /dev/null 


echo "seed,rollouts,time,steps,success"
# Parameters
SEEDS=(36 272 870) # Run on 3 different maps

for seed in "${SEEDS[@]}"; do
    for rollouts in 64 128 256 512; do
        for run in 1 2 3 4 5; do
            ./bin/mcts_cuda $seed $rollouts
        done
    done
done

echo job finished
