#!/bin/bash
#SBATCH --job-name=mcts_bench
#SBATCH --output=bench_%j.csv
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --partition=l40
#SBATCH --cpus-per-task=8
#SBATCH --time=00:30:00


mkdir -p results
make clean > /dev/null
make > /dev/null


echo "seed,threads,time,steps,success"
# Parameters
SEEDS=(40 272 420)
THREADS=(1 2 4 8)

for seed in "${SEEDS[@]}"; do
    for t in "${THREADS[@]}"; do
        # Run 3 times per configuration to average later
        for run in 1 2 3; do
            export OMP_NUM_THREADS=$t
            # Grep the specific "RESULT" line from stdout
            ./bin/mcts_omp $seed 
        done
    done
done
