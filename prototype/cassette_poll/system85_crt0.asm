;-------------------------------------------------------------------------
; Embedded target System85 by Daniel Riechers
; Based on Micro8085 by Anders Hjelm
; https://hackaday.io/project/176653-micro8085
; for target clib support see /z88dk/examples/micro8085/micro8085.h
;-------------------------------------------------------------------------
        module system85_crt0

;-------------------------------------------------------------------------
; Include zcc_opt.def to find out some info
;-------------------------------------------------------------------------
        defc    crt0 = 1
        INCLUDE "zcc_opt.def"
;-------------------------------------------------------------------------
; Some scope definitions
;-------------------------------------------------------------------------
        EXTERN    _main           ;main() is always external to crt0 code

        PUBLIC    __Exit         ;jp'd to by exit()
        PUBLIC    l_dcal          ;jp(hl)
        
        PUBLIC    _urxbuf
        PUBLIC    _putidx
        PUBLIC    _getidx
        PUBLIC    _get_msec
        PUBLIC    _led_on
        PUBLIC    _led_off
        PUBLIC    _poll_82c52_uart
	PUBLIC    _poll_sio_uart
	PUBLIC    _sio_uart_putc

        PUBLIC    puart_tbr
        PUBLIC    puart_usr
;        PUBLIC    pspiclk
;        PUBLIC    pselect
;        PUBLIC    padc1
;        PUBLIC    padc2

;        PUBLIC    uenabl
;        PUBLIC    udtr
;        PUBLIC    urts

;        PUBLIC    eepgsz
        PUBLIC    CPU_CLK_kHz

;-------------------------------------------------------------------------
; *** IO PORT MAP AND RELATED DEFINES FOR SYSTEM85 ***
piocmd    equ  00H
pioa      equ  01H
piob      equ  02H
pioc      equ  03H
ptiml     equ  04H
ptimh     equ  05H

puart_tbr  equ  80H
puart_ucr  equ  81H
puart_mcr  equ  82H ; R/W
puart_brsr equ  83H

puart_rbr  equ  80H
puart_usr  equ  81H
puart_msr  equ  83H

BITTIME    equ  0113H
HALFBIT    equ  010AH
BITSOUT    equ  11
BITSIN     equ  9


;pspiclk equ  20H    ;DUMMY WRITE TO GENERATE CLOCK
;pselect equ  30H    ;TWO BIT OUTPUT REGISTER
;padc1   equ  40H    ;ADC CONV.TIME 140 MICROSEC FROM
;padc2   equ  50H    ;OUT(WRITE/START) TO IN(READ)
;pdac    equ  60H

; *** 82c52 UART COMMANDS ETC ***
ucr_init  equ 3FH ;00111111b 00 = reserved, 11 = 8 DATA, 11x = 1 parity none, 1 = 2 stop bit
mcr_init  equ 20H ;00100000b 0 = must, 0 modem int disabled, 1 rx enable, 00 normal mode, 0 int disabled,, 00 DTR RTS high
; XTAL is 1.8432 MHz prescale 3 divisor 32 give 1200 baud
;brsr_init equ 0A9H ;10101011b 1 = co is baud rate gen 01010 = divisor 128, 01 = prescale 5 = 300 baud
brsr_init equ 0A3H ;10100011b 1 = co is baud rate gen 01000 = divisor 32, 01 = prescale 5 = 1200 baud

; *** SERIAL EEPROM COMMANDS AND SIZE ***
;eepgsz  equ  64     ;IMPLEMENTATION ALLOWS MAX PAGE SIZE 256 BYTE
;eesize  equ  32768  ;IMPLEMENTATION ALLOWS MAX SIZE 65536 - PAGE SIZE

;-------------------------------------------------------------------------
        defc    CRT_ORG_CODE = 0x0000
        defc    CRT_ORG_DATA = 0x8000
        defc    CRT_ORG_BSS  = 0x8000

;------ place uart rx buff at top of ram align to 256 byte boundary ------
;------ locate get & put index together for single 16bit r/w access ------
; TODO cleanup maybe at some point
        defc    _urxbuf   = 0xFF00
        defc    _putidx   = (_urxbuf-1)
        defc    _getidx   = (_urxbuf-2)
        defc    _mstick   = (_urxbuf-4)
        defc    _scrtchpd = (_urxbuf-16)

;------ below rx buffer and some additional data we place the stack ------
        defc    REGISTER_SP = _scrtchpd
        defc    CLIB_EXIT_STACK_SIZE = 0
        defc    __CPU_CLOCK = 6144000
        defc    CPU_CLK_kHz = 6144

;------ overide default definition clib_fopn_max = 10 in crt_rules ------
        defc    DEFINED_CLIB_FOPEN_MAX = 1
        defc    CLIB_FOPEN_MAX = 3
        INCLUDE "crt/classic/crt_rules.inc"

;-------------------------------------------------------------------------
        org     CRT_ORG_CODE
rst0:   ld      sp,__register_sp
        jp      program         ;RST0 standard entry 
        defs    $08-ASMPC

rst1:   ret                     ;RST1 not used
        defs    $10-ASMPC

rst2:   ret                     ;RST2 not used
        defs    $18-ASMPC

rst3:   ret                     ;RST3 not used
        defs    $20-ASMPC

rst4:   ret                     ;RST4 not used
        defs    $24-ASMPC

trap:   ret                     ;TRAP not used
        defs    $28-ASMPC

rst5:   ret                     ;RST5 not used
        defs    $2C-ASMPC

rst55:  ret                     ;RST5.5 not used
        defs    $30-ASMPC

rst6:   ret                     ;RST6 not used
        defs    $34-ASMPC

rst65:  ret
        defs    $38-ASMPC

rst7:   ret                     ;RST7 not used
        defs    $3C-ASMPC

rst75:  di                      ;RST7.5 timer isr
        push    af
        push    hl 
        lhld    _mstick         ;millisec count location
        inc     hl              ;increment milliseconds
        shld    _mstick         ;back to its location
        ld      a,10H           ;reset rst7.5 f/f
        sim
        pop     hl 
        pop     af 
        ei
        ret

;-------------------------------------------------------------------------
; extern uint16 get_msec(void)  ;returns the millisec tick value
_get_msec:
        di
        lhld    _mstick         ;millisec count location
        ei
        ret

_led_on:
	push	af
	ld	a, 0C0h
	sim
	pop	af
	ret

_led_off:
	ld	a, 40h
	sim
	ret

; extern char poll_82c52_uart(char *c)  ;returns 1 when polled to c 0 when no data
; TODO this may stop working and need a pop pop push push
_poll_82c52_uart:
	rim
	and 20h
	jz no_82c52_data
	in a, (puart_rbr)      ; Data is ready so read it to a
	ld (hl), a        ; Write it to *c
	ld l, 1
	ret
no_82c52_data:
	ld h, 0
	ld l, 0
	ret

;-------------------------------------------------------------------------
; SIO commands bitbang SID and SOD pins on 8085 to act as a 9600 baud UART
;-------------------------------------------------------------------------

; extern char poll_sio_uart(char *c)  ;returns 1 when polled to c 0 when no start bit detected
; This should be polled every half bit (180 us or 1104 machine cycles) to ensure framing.
_poll_sio_uart:
	pop	de
        di
        mvi     b,BITSIN        ; Loop count is number of bits to be read minus one
CI1:                            ;   does not include stop bits
        rim                     ; Wait for a zero indicating a start bit
        ora     a
        jm      no_sio_data:
;        lxi     h,HALFBIT       ; delay a half bit time to get to the middle of the start bit
	lxi	h, 5
CI2: ;half bit may run past current bit
        dcr     l
        jnz     CI2
;        dcr     h
;        jnz     CI2
CI3:
        lxi     h,BITTIME       ; delay to the middle of the next data bit
CI4:
        dcr     l
        jnz     CI4
        dcr     h
        jnz     CI4

        rim                     ; read the next data bit
        ral                     ; shift the data bit into the carry flag
        dcr     b               ; exit if all of the bits have been read
        jz      CI5
        mov     a,c             ; character in progress into A
        rar                     ; shift the data bit from carry into the MSB
        mov     c,a             ; store the character back into C
        nop
        jmp     CI3             ; get the next bit

CI5:
        mov     a,c             ; return the character in A
        out     0FAH            ; DEBUG: output the char value for the logic analyzer
        ;ei
	pop	hl
	mov	m, a
	push	hl
	ld l, 1
	push	de
        ret
no_sio_data:
	ld h, 0
	ld l, 0
	push	de
        ret

; extern void sio_uart_putc(char c)
_sio_uart_putc:
	di; add back if we ever use interrupts
	pop	de
	pop	hl
	push	hl
	push	de
	mov	c, l
	;push	bc
	mvi     b,BITSOUT       ; Number of output bits
	xra     a               ; Clear carry for a zero start bit
CO1:
	mvi     a,080H          ; Set the MSB to shift into the SDE flag
	rar                     ; Shift one into SDE and carry into SOD flag
	cmc                     ; ??? This appears to be useless, carry is  set below
	sim                     ; Output start, data, or stop bit
	lxi     h,BITTIME       ; Load the time delay for one bit width
CO2:
	dcr     l               ; Wait for bit time
	jnz     CO2
	dcr     h
	jnz     CO2
	stc                     ; Shift in ones for stop bit(s)
	mov     a,c             ; Get char to send
	rar                     ; LSB of char into carry to send
	mov     c,a             ; Store rotated data
	dcr     b
	jnz     CO1             ; Send next bit
	ret

;-------------------------------------------------------------------------
program:
        call    target_init
        call    crt0_init
        INCLUDE "crt/classic/crt_init_heap.inc"

        call    _main           ;void main(void) so no args or retval

__Exit:
        call    crt0_exit
        jp      rst0            ;restart if main should return

l_dcal:  jp     (hl)            ;Used for function pointer calls

;-------------------------------------------------------------------------
target_init:
        ld      hl,0
        shld    _getidx         ;RESET PUT & GET INDEXES
        shld    _mstick         ;RESET MILLISEC COUNT
;8252_uart
        ld      a,ucr_init      ;UART configuration
        out     (puart_ucr),a   ;WRITE IT TO 8252
        ld      a,brsr_init     ;Baud Generator configuration
        out     (puart_brsr),a  ;WRITE IT TO 8252
        ld      a,mcr_init      ;Modem Configuratoin and enable
        out     (puart_mcr),a   ;WRITE IT TO 8252
;8155_timer
        ld      hl,CPU_CLK_kHz
        sra     hl              ;DIV BY 2 TO GET TIMER COUNT
        ld      a,l             ;LOW BYTE OF COUNT
        out     (ptiml),a       ;SEND TO TIMER LOW REGISTER
        ld      a,h             ;COUNTER IN 8155 IS 14 BIT
        and     3FH             ;MAKE SURE BITS 6,7 ARE ZERO
        or      40H             ;SET MODE CONT. SQUARE WAVE
        out     (ptimh),a       ;SEND TO TIMER HI REGISTER
        ld      a,0C0H          ;START TIMER COMMAND
        out     (piocmd),a      ;SEND TO 8155 CONFIG REG
;8085_interrupt
;Commenting out interrupt enable code. May want this back later
	;ld      a,1Dh
        ;ld      a,19H           ;RST F/F & ENABLE 7.5 & 6.5
        ;sim                     ;SET THE NEW MASK
        ;ei                      ;ENABLE INTERRUPT
        ret

;-------------------------------------------------------------------------
        defc    __crt_org_bss = CRT_ORG_BSS
        defc    __crt_model = 1

        INCLUDE "crt/classic/crt_runtime_selection.inc" 
        INCLUDE "crt/classic/crt_section.inc"

;-------------------------------------------------------------------------
