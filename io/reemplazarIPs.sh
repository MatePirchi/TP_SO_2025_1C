#!/bin/bash
ipKernel=$1

head -n -1 IO.config > temp.config ; mv temp.config IO.config
echo -e "IP_KERNEL=$ipKernel" >> IO.config
