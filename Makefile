#CC=cl64
#CFLAGS=-O -t apple2 --ld-args "-D__EXEHDR__=0"

all:
	cl65 -O -t apple2 -C apple2-hgr.cfg --ld-args "-D__EXEHDR__=0" -o HELLOW#060803 hello.c
	../cp2 add --overwrite A2-3D2.DSK HELLOW#060803
	./cube.sh
	../cp2 add --overwrite A2-3D2.DSK CUBE#0680FB
	../cp2 import --overwrite A2-3D2.DSK bas CTEST.txt

test:
	mame apple2p -uimodekey INSERT -ui_active -rp `realpath ~/emu` -flop1 A2-3D2.DSK
