#!/bin/bash

src=$1

if [ -z $src ] || [ ! -e $src ]; then
    echo "Usage: $0 <json file>"
    exit 1
fi

ls -lh $src

run_cmd() {
    printf "%-15s " $1
    eval $@
    sync
    sleep 1
}

seqs="`seq 1 3` 8 `seq 4 7`"
for i in $seqs; do
	run_cmd ./ljson $src $i diswr
done

sleep 2
for i in `seq 1 4`; do
	run_cmd ./yyjson $src $i diswr
done

sleep 2
for i in `seq 1 4`; do
	run_cmd ./yyjson $src $i:mut diswr
done

sleep 2
run_cmd ./rapidjson $src
run_cmd ./cjson $src
run_cmd ./strdup $src


