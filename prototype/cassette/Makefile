CC = zcc
CFLAGS = +system85 -vn -DPOSIX -DMD=2 -DBUFSIZ=512
LDFLAGS = +system85 -vn -create-app -crt0 system85_crt0.asm

OBJ = cassette.o

%.o: %.asm
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@	

cassette: $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $@

all: cassette

clean:
	rm -f cassette cassette.ihx cassette.map *.lis *.bin *.o
