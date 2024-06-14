#!/bin/bash
time make -s
aplay ~/Downloads/arrow_x.wav > /dev/null 2>&1
xinput set-prop 10 320 0
