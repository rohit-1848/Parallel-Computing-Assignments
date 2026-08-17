#!/bin/bash
#SBATCH --job-name=mpi_P32_GP48
#SBATCH --nodes=2
#SBATCH --ntasks=32
#SBATCH --ntasks-per-node=16
#SBATCH --time=00:02:00
#SBATCH --output=output_P32_GP48%j.txt
#SBATCH --error=error_P32_%j.txt

module load compiler/oneapi-2024/mpi

P=32
D1=2
D2=4
T=10
seed=1000

echo "Starting job with P=$P"

for execution in {1..5}
do
    for M in 262144 1048576
    do
        echo "Run $execution | P=$P | M=$M"
        mpirun -np $P ./src $M $D1 $D2 $T $seed
    done
done


