CC = zcc
CFLAGS = +system85 -vn
LDFLAGS = +system85 -vn -create-app -crt0 system85_crt0.asm

OBJ = cassette.o
OBJ_PASS = passthrough.o

%.o: %.asm
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@	

cassette: $(OBJ)
	$(CC) $(LDFLAGS) $(OBJ) -o $@

passthrough: $(OBJ_PASS)
	$(CC) $(LDFLAGS) $(OBJ_PASS) -o $@

all: cassette passthrough

clean:
	rm -f cassette cassette.ihx cassette.map *.lis *.bin *.o passthrough passthrough.ihx passthrough.map
