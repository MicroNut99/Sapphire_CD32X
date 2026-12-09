#!/bin/bash
# sxrun.sh <tag> <rom .32X> <frames> [ares args] - the packed ROM in ares as a 32X cart on the EverDrive PRO with
# Sapphire's core (mega-pro.rbf beside it) and a silent MD+ cue; the recording playL. Output: sx/<tag>/out.txt
T=$1; R=$2; N=$3; shift 3
D=/home/claude/work/sx/$T; rm -rf $D; mkdir -p $D/home
cp $R $D/Sapphire_EDCD.32X; cp /home/claude/work/runpk/* $D/
cd $D
env ARES_32X_TIMING=${ARES_32X_TIMING:-everdrive} SAPX_MASKS=${SAPX_MASKS:-/home/claude/work/inp_playL.u16} SAPX_POKES=${SAPX_POKES:-/home/claude/work/pokes_playL.u32} \
  ${ARESBIN:-/home/claude/ares_build2/ares-headless} --game $D/Sapphire_EDCD.32X --machine 32x --ramcart-type everdrive --home $D/home --frames $N "$@" > $D/out.txt 2>&1
