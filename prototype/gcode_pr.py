import serial
import time
import sys

PORT = 'COM3' 
#BAUDRATE = 250000
BAUDRATE = 9600

with open(sys.argv[1], 'rb') as f:
    with serial.Serial(PORT, BAUDRATE, timeout=1) as ser:
        # Wait then print out bootup messages
        time.sleep(2)
    
        for i in range(10):
            line = ser.readline().decode('utf-8').strip()
            if len(line):
                print(line)
    
        gcode_line = '\n'
        while gcode_line != b'':
            # Write a line of gcode
            gcode_line = f.readline()

            # Strip NOPs
            if gcode_line[0] == ord(b';') or gcode_line[0] == ord(b'\n'):
                continue

            ser.write(gcode_line)
            print(gcode_line.decode('utf-8').strip())
    
            # Wait for ok 
            line = '\n'
            while line != 'ok':
                line = ser.readline().decode('utf-8').strip()
                if len(line):
                    print(line)
