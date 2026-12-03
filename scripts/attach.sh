#!/usr/bin/env bash

PID=$(pidof -s tf_linux64)

if [ "$PID" = "" ]; then
	echo "TF2 is not open!";
	exit 1;
fi

cd ..
SO="$PWD/build/release/libSkillIssue.so"

gdb -q -n --batch -p "$PID" \
	-ex "set pagination off" \
	-ex "call (void*)dlopen(\"$SO\", 2)" \
	-ex "call (char*)dlerror()" \
	-ex "call (void)InitSkillIssue()" \
	-ex "detach" \
	-ex "quit"
