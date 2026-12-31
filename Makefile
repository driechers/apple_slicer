#CC=cl64
#CFLAGS=-O -t apple2 --ld-args "-D__EXEHDR__=0"

# TODO build a2lib from submodule
# TODO remove extra junk in here?
# TODO revert DSK to original A2-3D2 and update this target to make a new dsk
all:
	cl65 -O -t apple2 -C apple2-hgr.cfg --ld-args "-D__EXEHDR__=0" -o APPLE-SLICER#060803 apple-slicer.c a2lib/lib/a2lib-dos33.lib
	../cp2 add --overwrite A2-3D2.DSK APPLE-SLICER#060803
	../cp2 import --overwrite A2-3D2.DSK bas HELLO.TXT

test:
	mame apple2p -uimodekey INSERT -ui_active -rp `realpath ~/emu` -flop1 A2-3D2.DSK
