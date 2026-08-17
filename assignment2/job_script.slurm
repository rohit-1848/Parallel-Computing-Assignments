#!/bin/bash
#SBATCH --job-name=mpi_sweep
#SBATCH --nodes=2
#SBATCH --ntasks=96              
#SBATCH --ntasks-per-node=48
#SBATCH --time=00:10:00
#SBATCH --output=slurm_output/main_%j.out
#SBATCH --error=slurm_output/main_%j.err

module load compiler/oneapi-2024/mpi

# ---------------- CONFIG ----------------
P_arr=(32 48 64 96)

px_arr=(4 6 4 6)
py_arr=(4 4 4 4)
pz_arr=(2 2 4 4)
ppn_arr=(32 48 32 48)

nx_arr=(120 240)

d=7
T=5
seed=1000
F=2
isovalue=500
repeats=5

# ---------------- SETUP ----------------
rm -f timing_data.txt
touch timing_data.txt

mkdir -p slurm_output

echo "Starting SLURM job $SLURM_JOB_ID"

# ---------------- RUN ----------------
for r in $(seq 1 $repeats); do
    for nx in "${nx_arr[@]}"; do
        for i in "${!P_arr[@]}"; do
            P=${P_arr[$i]}
            px=${px_arr[$i]}
            py=${py_arr[$i]}
            pz=${pz_arr[$i]}
            ppn=${ppn_arr[$i]}

            echo "Running Configuration: P=$P nx=$nx repeat=$r"

            outfile="slurm_output/job_P${P}_nx${nx}_r${r}.out"

            mpirun -n $P ./src \
                $d $ppn $px $py $pz $nx $nx $nx $T $seed $F $isovalue \
                > $outfile 2>&1

            time_output=$(tail -n 1 $outfile)
            echo "$P $nx $r $time_output" >> timing_data.txt
        done
    done
done

echo "All runs completed."
