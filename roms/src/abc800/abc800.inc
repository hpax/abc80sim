;; -*- mode: asm; comment-column: 40; comment-start: ";; "; -*-
;;
;; abc800.bxh
;;
;; Constants and some function definitions for ABC800
;;

;; System variables
defc IYBASE		= 65280		;; IY points here
defc ERLOB		= 65284		;; Local base for ON ERROR
defc BOFA		= 65286		;; Start of BASIC program
defc EOFA		= 65288		;; Last byte of BASIC program
defc HEAP		= 65290		;; Current top of BASIC heap
defc BOTM		= 65292		;; Bottom of BASIC RAM
defc TOP		= 65294		;; Top of BASIC RAM
defc TOPPRG		= 65296		;; Maximum program address (?)
defc CONTSP		= 65298		;; CON stack pointer
defc RESSP		= 65300		;; RESUME stack pointer
defc CMDSP		= 65302		;; Command mode stack pointer
defc LOCBAS		= 65304		;; Local variable pointers
defc FL			= 65309		;; Misc flags
defc PREC		= 65310		;; Floating point precision (bytes)
defc DIGITS		= 65311		;; DIGITS value
defc INT		= 65315		;; INT flags
defc STACK		= 65316		;; Stack pointer
defc PRSTAT		= 65318		;; Program status
defc XQS		= 65319		;; Execution status
defc VARLIST		= 65326		;; Variable list
defc COMTOP		= 65328		;; COMMON variable top
defc COMCS		= 65330		;; COMMON variable checksum
defc USERCS		= 65332		;; ABC-bus channel
defc TRCLU		= 65333		;; Logic unit for TRACE
defc TRCVAR		= 65334		;; Last variable changed
defc VAROOT		= 65336		;; Last encountered VAROOT
defc IPSAV		= 65338		;; Instruction pointer
defc RDPTR		= 65340		;; DATA read pointer index
defc RDPTR1		= 65342		;; Pointer to current DATA statement
defc LUCH		= 65344		;; First open file (always console)
defc ONERR		= 65346		;; Pointer to ON ERROR
defc ERRCOD		= 65348		;; ERRCODE value
defc SPSAV		= 65349		;; Temporary SP save
defc RNDSEED		= 65351		;; Previous random number (5 bytes)
defc CURY		= 65363		;; Row
defc CURX		= 65362		;; Column
defc WIDTH		= 65364		;; Console width
defc TEMPFILE		= 65379		;; Temporary file map
defc DEVLIST		= 65403		;; Device list
defc STMTLIST		= 65405		;; Instruction list
defc FUNCLIST		= 65407		;; Function list
defc XQTPTR		= 65411		;; Pointer to autostart command
defc CTRLCPTR		= 65413		;; Pointer to Ctrl-C flag
defc HRCLR1		= 65421		;; Clear HR graphics
defc CON_GET		= 65424		;; Console GET
defc KEYFLG		= 65506		;; Key pressed flag
defc KEYCHR		= 65507		;; Key pressed symbol
defc CLK_YEAR		= 65519		;; Clock year (20xx if xx < 70??)
defc CLK_MNTH		= 65520		;; Clock month
defc CLK_DAY		= 65521		;; Clock day (0 = stop clock)
defc CLK_HOUR		= 65522		;; Clock hour
defc CLK_MIN		= 65523		;; Clock minute
defc CLK_SEC		= 65524		;; Clock second
defc CLK_TIC		= 65525		;; Clock tick (93.25 Hz)
defc UFD_RESET		= 65526
defc UFD_OFFSET		= 65527
defc UFD_DRIVE		= 65529

;; Clock info
defc TICK		= CLK_TIC	;; Fastest ticking byte
defc HZ			= 93		;; Tick frequency, rounded

	;; BASIC subroutines (valid for all BASIC versions)
defc S_ERRST		= 0x0010    ;; RST with immediate error code
defc S_ERROR		= 0x0012    ;; Error routine (A=error)
defc S_SKIPSPACE	= 0x0018    ;; Advance HL past whitespace (RST!)
defc S_STRCOMP		= 0x001b    ;; Compile string expression
defc S_TYPCOMP		= 0x001d    ;; Compile arbitrary expression (B = type)
defc S_EVALU		= 0x0020    ;; Evaluate and return to caller
defc S_LEXSCAN		= 0x0023    ;; Search in a token table
defc S_EVALP		= 0x0028    ;; Evaluate and return to P-code
defc S_CHKLU		= 0x002b    ;; Check if file is open
defc S_RESUME		= 0x0033    ;; Invoke RESUME routine
defc S_NOTYET		= 0x0036    ;; Error 200
defc S_HLBOFA		= 0x003b    ;; LD HL,(BOFA)
defc S_XBOFA		= 0x003f    ;; LD IX,(BOFA)
defc S_HLBUF1		= 0x0051    ;; HL = command buffer, BC = buffer len
defc S_IO		= 0x005a    ;; Invoke I/O routine A for device IX
defc S_OPNCMD		= 0x005d    ;; Command mode open file
defc S_OPNX		= 0x0060    ;; D:o for preformatted file name
defc S_UNPFD		= 0x0063    ;; Parse file name
defc S_USEUTLU		= 0x0069    ;; Close temp file
defc S_ALLOZMEM		= 0x006c    ;; Allocate memory from heap

;; Console subroutines
defc CON_GET		= 0xff90    ;; Console get character
defc CON_INPUT		= 0x0005    ;; Console INPUT LINE
defc CON_PRINT		= 0x000b    ;; Console PRINT
