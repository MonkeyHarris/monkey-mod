FLAGS=-std=gnu99 -Os -flto=auto -ffast-math -fPIC -shared -Wl,--gc-sections -Wl,--no-undefined
LIBS=-lm

.PHONY: all clean

gamei386.so: *.c *.h makefile
	$(CC) -m32 $(FLAGS) *.c $(LIBS) -o $@
	
gamex86_64.so: *.c *.h makefile
	$(CC) -m64 $(FLAGS) *.c $(LIBS) -o $@

all: gamei386.so gamex86_64.so
	
clean:
	rm -f gamei386.so gamex86_64.so
