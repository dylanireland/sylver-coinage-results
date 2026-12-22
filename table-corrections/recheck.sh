#!/bin/sh
# Runs the commands of a results file again and compares the output with the file.
# In a results file, a line that starts with "$ " is a command and the lines after it are its output.
# Lines that start with "#" are remarks.
# Build:  cc -O2 -o solve solve.c && cc -O2 -o scan scan.c
# Use:    sh recheck.sh results/corrections.txt        (README.md says how long each file takes)
while IFS= read -r line; do
    case $line in
        '$ ./solve '*|'$ ./scan '*) echo "$line"; ${line#'$ '} 2>/dev/null </dev/null ;;
        '#'*) echo "$line" ;;
    esac
done < "$1" > again.tmp
if cmp again.tmp "$1"; then echo "$1: the same again"; rm again.tmp; else echo "$1: see again.tmp"; exit 1; fi
