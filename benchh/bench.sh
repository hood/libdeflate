#!/bin/bash
# usage: bench.sh BASE_BIN BRANCH_BIN CORPUS ; prints min us/call, interleaved
B=$1; N=$2; F=$3
run(){ "$1" $2 $3 $4 "$F" 0.15 7 | sed -E 's/.*min_call=([0-9.]+) us.*/\1/'; }
printf "%-4s %-4s %8s | %9s %9s | %s\n" mode lvl size base branch speedup
for spec in "c 1" "c 2" "c 6" "c 9" "c 10" "c 12" "z 6"; do
  set -- $spec; m=$1; l=$2
  for s in 256 1024 2048 4096 4097 8192 65536 1048576; do
    if [ "$m" = z ] && [ $s -gt 4097 ]; then continue; fi
    b1=$(run $B $m $l $s); n1=$(run $N $m $l $s); b2=$(run $B $m $l $s); n2=$(run $N $m $l $s)
    b=$(echo "$b1 $b2" | awk '{print ($1<$2)?$1:$2}'); n=$(echo "$n1 $n2" | awk '{print ($1<$2)?$1:$2}')
    printf "%-4s %-4s %8s | %9s %9s | %.2fx\n" $m L$l $s $b $n $(echo "$b $n" | awk '{print $1/$2}')
  done
done
