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

        # Clear State
        ser.write(b'\xff\xff\xf9')

        # Tracking States
        DISABLED = 0
        CMD_SEQ = 1
        PROC_CMD = 2
        ESCAPED = 3
        ENABLED = 4

        # Meatpack Modes
        STANDARD = 1
        NO_SPACE = 2

        state = DISABLED
        mode = DISABLED
        blank_line = True
        while (one_byte := f.read(1)):
            ser.write(one_byte)

            #if ser.in_waiting > 0:
            #    print(ser.readline().decode('utf-8').strip())

            b = ord(one_byte)

            # What did we send?

            # State transitions based on what we sent
            # may not really be disabled when switching between standard and no space.
            if state == DISABLED:
                if b == 0xff:
                    state = CMD_SEQ
            elif state == CMD_SEQ:
                if b == 0xff:
                    state = PROC_CMD
                # FF can indicate escape when enabled
                elif mode != DISABLED:
                    state = ENABLED

            elif state == PROC_CMD:
                blank_line = True
                if b == 0xf6 or b == 0xfa:
                    state = DISABLED
                    mode = DISABLED
                elif b == 0xfb:
                    print("################### Enabling Standard Packing ##################")
                    mode = STANDARD
                    state = ENABLED
                elif b == 0xf7:
                    print("################### Enabling No Space Packing ##################")
                    mode = NO_SPACE
                    state = ENABLED
                else:
                    print("################### UNKNOWN COMMAND \\xff\\xff\\x%x ##################" % b)
            elif state == ESCAPED:
                state = ENABLED
            elif state == ENABLED:
                print("\\x%x"%b, end="")
                if b == 0xff:
                    state = CMD_SEQ
                elif b & 0xf0 == 0xf0 or b & 0x0f == 0x0f:
                    state = ESCAPED

                ## Did we send a newline?
                if b & 0xf0 == 0xc0 or b & 0x0f == 0x0c:
                    if not blank_line:
                        print("")
                        # Wait for ok 
                        line = '\n'
                        while line != 'ok':
                            line = ser.readline().decode('utf-8').strip()
                            if len(line):
                                print(line)

                    blank_line = True
                else:
                    blank_line = False

        # Disable meatpack
        ser.write(b'\xff\xff\xfa')
