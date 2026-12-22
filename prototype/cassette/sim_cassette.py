#!/usr/bin/python3

import serial
import time
import sys

PORT = 'COM4' 
#BAUDRATE = 250000
BAUDRATE = 115200

with open(sys.argv[1], 'rb') as f:
    with serial.Serial(PORT, BAUDRATE, timeout=1) as ser:
        # Buspirate commands
        ser.write(b'm\n') # Mode
        time.sleep(.5)
        ser.write(b'3\n') # UART
        time.sleep(.5)
        ser.write(b'2\n') # 1200 baud
        time.sleep(.5)
        ser.write(b'\n')  # 8 bit
        time.sleep(.5)
        ser.write(b'2\n') # 2 stop bits
        time.sleep(.5)
        ser.write(b'\n')  # Recv Polarity
        time.sleep(.5)
        ser.write(b'2\n') # 2 Normal Mode
        time.sleep(.5)
        ser.write(b'(1)\n') # UART Bridge
        time.sleep(.5)
        ser.write(b'y') # Confirm

        while ser.in_waiting > 0:
            line = ser.readline().decode('utf-8', errors='backslashreplace').strip()
            #if len(line):
            #    print(line)

        # Dump the file
        #print('###################### Dumping File #####################')
        i = 0
        while (one_byte := f.read(1)):
            #print('\r%d'%i, end='')
            i+=1
            ser.write(one_byte)
            time.sleep(.01) # So we don't overrun bus pirate running at 1200
            if ser.in_waiting > 0:
                b = ser.read(1)
                if b:
                    print(b.decode('utf-8', errors='backslashreplace'), end='')
                    #sys.stdout.buffer.write(b)
                    #sys.stdout.buffer.flush()

    
