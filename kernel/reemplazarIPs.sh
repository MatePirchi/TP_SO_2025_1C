#!/bin/bash
ipMemoria=$1

head -n -1 kernelE.config > temp.config ; mv temp.config kernelE.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelE.config

head -n -1 kernelMCT.config > temp.config ; mv temp.config kernelMCT.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelMCT.config

head -n -1 kernelMS.config > temp.config ; mv temp.config kernelMS.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelMS.config

head -n -1 kernelPCfifo.config > temp.config ; mv temp.config kernelPCfifo.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelPCfifo.config

head -n -1 kernelPCsjf.config > temp.config ; mv temp.config kernelPCsjf.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelPCsjf.config

head -n -1 kernelPCsrt.config > temp.config ; mv temp.config kernelPCsrt.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelPCsrt.config

head -n -1 kernelPLF.config > temp.config ; mv temp.config kernelPLF.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelPLF.config

head -n -1 kernelPLP.config > temp.config ; mv temp.config kernelPLP.config
echo -e "IP_MEMORIA=$ipMemoria" >> kernelPLP.config
