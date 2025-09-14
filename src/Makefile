CC = gcc
CFLAGS = -ansi -Wno-implicit-int -Wno-implicit-function-declaration -Wno-builtin-declaration-mismatch -Wno-incompatible-pointer-types

.c.o:
	$(CC) -c $*.c $(CFLAGS) 

ASOBJ=assembler.o asmpass2.o asmcomp.o list.o
LNOBJ=linker.o lnkcomp.o list.o

assembler: $(ASOBJ)
	$(CC) $(ASOBJ) -o assembler

assembler.o: assembler.c list.h
asmpass2.o: asmpass2.c list.h
asmcomp.o: asmcomp.c list.h
list.o: list.h

linker: $(LNOBJ)
	$(CC) $(LNOBJ) -o linker

linker.o: linker.c list.h
lnkcomp.o: lnkcomp.c list.h

all: assembler linker

clean:
	rm -f *.o assembler linker
.PHONY: clean
