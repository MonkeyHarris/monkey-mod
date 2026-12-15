FLAGS=-std=gnu99 -m32 -Os -flto=auto -ffast-math -fPIC -shared -Wl,--gc-sections -Wl,--no-undefined -Wl,-z,noexecstack
LIBS=-lm

gamei386.so: *.c *.h navlib/*.o makefile
	$(CC) $(FLAGS) *.c navlib/*.o $(LIBS) -o $@
	
clean:
	rm -f gamei386.so
