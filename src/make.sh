#!bin/bash

echo "making rlss..."
gcc -o rlss rlss.c structures/linkedlist.c structures/map.c structures/stack.c system.c -llua -lm
echo "done"