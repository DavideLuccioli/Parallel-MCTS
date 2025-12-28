import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

# Load Data
omp_df = pd.read_csv('omp_results.csv')
cuda_df = pd.read_csv('cuda_results.csv')

# 1. Strong Scaling Plot (Time vs Threads)
plt.figure(figsize=(10, 6))
# Group by threads and take average time
omp_scaling = omp_df.groupby('threads')['time'].mean().reset_index()
omp_scaling['speedup'] = omp_scaling['time'][0] / omp_scaling['time']
plt.plot(omp_scaling['threads'], omp_scaling['speedup'], marker='o', linewidth=2, label='Measured Speedup')
# Ideal scaling line
ideal = omp_scaling['threads']
plt.plot(omp_scaling['threads'], ideal, linestyle='--', color='gray', label='Linear Scaling')


plt.xlabel('Number of Threads')
plt.ylabel('Average Speedup')
plt.ylim(0)
plt.legend()
plt.grid(True)
plt.savefig('report/imgs/omp_scaling.png')
plt.close()

# 2. Speedup Plot (Speedup vs Threads)
plt.figure(figsize=(10, 6))
plt.plot(omp_scaling['threads'], omp_scaling['speedup'], marker='o', linewidth=2, label='Measured Speedup')

plt.xlabel('Number of Threads')
plt.ylabel('Speedup')
plt.title('OpenMP Speedup Analysis')
plt.legend()
plt.grid(True)
plt.savefig('report/imgs/omp_speedup.png')
plt.close()

print("OMP results\n", omp_scaling)

cuda_scaling = cuda_df.groupby('rollouts')['time'].mean().reset_index()
cuda_scaling['speedup'] = omp_scaling['time'][0] / cuda_scaling['time']

plt.figure(figsize=(10, 6))
plt.plot(cuda_scaling['rollouts'], cuda_scaling['time'], marker='o', linewidth=2)
plt.xlabel('Rollouts per Leaf')
plt.ylabel('Average Time (s)')
plt.ylim(0)
plt.grid()
plt.xticks(cuda_scaling['rollouts'])
plt.savefig('report/imgs/cuda_rollouts.png')
plt.close()


print("CUDA results\n", cuda_scaling)