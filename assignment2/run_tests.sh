#!/bin/bash
# run_tests.sh: SLURM Job Script Simulator
# SBATCH commands can be added here if needed e.g.
# #SBATCH --nodes=...
# #SBATCH --ntasks=...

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

rm -f timing_data.txt
touch timing_data.txt

mkdir -p slurm_output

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
            
            # Using mpiexec to run. On the PARAM cluster this would likely be srun or mpirun
            mpiexec -n $P ./src $d $ppn $px $py $pz $nx $nx $nx $T $seed $F $isovalue > $outfile 2>&1
            
            # Extract final line (time)
            time_output=$(tail -n 1 $outfile)
            echo "$P $nx $r $time_output" >> timing_data.txt
        done
    done
done
