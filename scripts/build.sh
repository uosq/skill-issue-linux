#!/usr/bin/env bash

# build the cheat
cd ..
premake5 gmake
make config=release

# copy the attach script
cp scripts/attach.sh build/release/attach.sh