# Makefile of adl root dir

all:
	@make -s -C ./adl/
	@cp ./adl/adl2flowchart ./

clean:
	@make -C ./adl/ -f Makefile clean
