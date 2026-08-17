#!/bin/bash

# Repeat each configuration 5 times
for repeat in {1..5}
do
  P=8

  for M in 262144 1048576
  do
    D1=2
    D2=4
    T=10
    seed=1000

    mpirun -np $P ./src $M $D1 $D2 $T $seed
    echo " M: $M"
  done
done

