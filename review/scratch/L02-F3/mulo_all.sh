#!/bin/sh
S=review/scratch/L02-F3
{
sh $S/docker_small.sh clion/ubuntu-x390x/cpp-env:1.0 s390x $S/mulo.cpp clang++ -O2
sh $S/docker_small.sh clion/ubuntu-ppc64le/cpp-env:1.0 ppc64le $S/mulo.cpp clang++ -O2
sh $S/docker_small.sh clion/ubuntu-x64/cpp-env:1.2 x64 $S/mulo.cpp clang++ -O2
sh $S/docker_small.sh clion/ubuntu-x64/cpp-env:1.2 x64 $S/mulo.cpp clang++ -O0
sh $S/docker_small.sh clion/alpine-i386/cpp-env:1.0 i386 $S/mulo_64.cpp clang++ -O2
sh $S/docker_small.sh clion/alpine-arm32/cpp-env:1.0 arm32 $S/mulo_64.cpp clang++ -O2
sh $S/docker_small.sh clion/ubuntu-x390x/cpp-env:1.0 s390x $S/mulo.cpp g++ -O2
sh $S/docker_small.sh clion/ubuntu-ppc64le/cpp-env:1.0 ppc64le $S/mulo.cpp g++ -O2
echo DONE
} > $S/mulo_all.log 2>&1
