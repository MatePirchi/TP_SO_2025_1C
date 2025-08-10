#!/bin/bash
ipMemoria=$1
ipKernel=$2

head -n -2 cpuE1.config > temp.config ; mv temp.config cpuE1.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuE1.config
echo -e "IP_KERNEL=$ipKernel" >> cpuE1.config

head -n -2 cpuE2.config > temp.config ; mv temp.config cpuE2.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuE2.config
echo -e "IP_KERNEL=$ipKernel" >> cpuE2.config

head -n -2 cpuE3.config > temp.config ; mv temp.config cpuE3.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuE3.config
echo -e "IP_KERNEL=$ipKernel" >> cpuE3.config

head -n -2 cpuE4.config > temp.config ; mv temp.config cpuE4.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuE4.config
echo -e "IP_KERNEL=$ipKernel" >> cpuE4.config

head -n -2 cpuMCC.config > temp.config ; mv temp.config cpuMCC.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuMCC.config
echo -e "IP_KERNEL=$ipKernel" >> cpuMCC.config

head -n -2 cpuMS.config > temp.config ; mv temp.config cpuMS.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuMS.config
echo -e "IP_KERNEL=$ipKernel" >> cpuMS.config

head -n -2 cpuPC.config > temp.config ; mv temp.config cpuPC.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuPC.config
echo -e "IP_KERNEL=$ipKernel" >> cpuPC.config

head -n -2 cpuMTF.config > temp.config ; mv temp.config cpuMTF.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuMTF.config
echo -e "IP_KERNEL=$ipKernel" >> cpuMTF.config

head -n -2 cpuMTL.config > temp.config ; mv temp.config cpuMTL.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuMTL.config
echo -e "IP_KERNEL=$ipKernel" >> cpuMTL.config

head -n -2 cpuPL.config > temp.config ; mv temp.config cpuPL.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuPL.config
echo -e "IP_KERNEL=$ipKernel" >> cpuPL.config

head -n -2 cpuMCCM.config > temp.config ; mv temp.config cpuMCCM.config
echo -e "IP_MEMORIA=$ipMemoria" >> cpuMCCM.config
echo -e "IP_KERNEL=$ipKernel" >> cpuMCCM.config
