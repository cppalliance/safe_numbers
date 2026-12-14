#!/bin/sh
S=review/scratch/L02-F3
{
sh $S/docker_small.sh clion/ubuntu-x390x/cpp-env:1.0 s390x $S/mulo_u.cpp clang++ -O2
sh $S/docker_small.sh clion/ubuntu-x390x/cpp-env:1.0 s390x $S/mulo_64.cpp clang++ -O2
sh $S/docker_small.sh clion/ubuntu-x390x/cpp-env:1.0 s390x $S/mulo.cpp clang++ -O0
sh $S/docker_small.sh clion/ubuntu-x390x/cpp-env:1.0 s390x $S/mulo.cpp clang++ -O2 -DBOOST_INT128_NO_BUILTIN_INT128
echo DONE
} > $S/mulo_s390x.log 2>&1
