* Macros for structured error handling
* ====================================
* INITSH: Must appear at top of file (or top of local segment)
* TRY: When executed remeber next CATCH, saves workspace
* TRYEND: When executed, unhooks current TRY and reverts to previous one (if any)
* THROW: When executed, throws an error that will land by proper CATCH
* CATCH: Must appear after a TRY. Only executed if it matches the thrown error 
* CATCHALL: Alternative to CATCH: catches all errors
* BOUNCE: Alternative to CATCH: reject matching errors back to THROW
* PASSUP: Alternatice to CATCH: pass error to a previous TRY
* RETHROW: Program equivalent to PASSUP, to be executed only after a CATCH
* THROWBACK: Program equivalent to BOUNCE, to be executed only after a CATCH
* GETREGS: Restores workspace and registers saved by TRY. 
*
*-----------------------------------
* Init structured error handling
*-----------------------------------
INITSEH	MACRO
		JMP		SKIPALL			; skips subroutines
		IF {"%1"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%1"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		REQU	_$TRYER%S,0		; init try counter
		REQU	_$CATCHER%S,1	; init catch counter

* Subroutine called by TRY (with BLWP)
*-------------------------
_$TRYING%S	CTE DATA WREGS,$+2
		
		MOV	*14,1			; ptr to data space in TRY
		INCT 1				; skip link
		MOV	13,*1+			; always save workspace pointer
		MOV	@TOTRY,*1+		; save link to existing TRY (if any)
		MOV	*14+,@TOTRY		; update link to new TRY

		MOV	*14+,0			; number of registers to save
		JEQ	SK2				; none: ve are done
		JLT	SK2				; in case it's negative
		SLA	0,12			; keep only 4 bits
		SRL 0,11			; multiply be 2
		AI	1,32			; skip entire workspace buffer
		S	0,1				; first register to save	
		MOV	13,2			; get error workspace
		AI	2,32			; point to end of it
		S	0,2				; first target register
LP1		MOV	*2+,*1+			; save workspace registers
		DECT 0
		JGT	LP1
		RTWP

* Subroutine called by TRYEND(with BLWP)
*-------------------------
_$TRYEND%S	CTE DATA WREGS,$+2
		MOV	@TOTRY,8		; get link to existing TRY (if any)
		JEQ SK1				; none
		MOV	@4(8),@TOTRY	; replace with upper one
SK1		RTWP
		

* Subroutine called by PASSUP (with B)
* ---------------------------
_$PASSED%S 
		MOV	@4(9),9			; link to previous TRY
		JNE	SK3				; assuming there's one
GOBACK	LWPI WREGS			; back to _$THROWN workspace, return to THROW
		RTWP

* Subroutine called by RETHROW (with BLWP)
* --------------------------
_$RETHROWN%S	CTE DATA WREGS2,$+2
GOUP	MOV	@4(9),9			; link to previous TRY
		JEQ	GOBACK			; there's none
		JMP	SK3				; rethrow R0 and R1 set by _$THROWN

* Subroutine called by THROW (with BLWP)
* --------------------------
_$THROWN%S	CTE DATA WREGS,$+2
DUMMY
		REQU DUMMY,0		; make it a code label
HERE
		MOV	13,10			; copy RTWP info to WREGS2 workspace R13-R15
		MOV	14,11
		MOV	15,12
		C	*14+,*14+		; adjust return point
		LWPI WREGS2			; to preserve R13-R15 from THROW
		MOV	@TOTRY,9		; ptr to current TRY
		MOV	*14+,0			; get error code
		JNE	SK4
		MOV	*13,0			; 0 means get it from R0
SK4		MOV	*14+,1			; get extra info
		JNE	SK3
		MOV	@2(13),1		; 0 means get it from R1
SK3		MOV	*9,8			; link to first CATCH
		JEQ	GOUP			; none: TRY one level up
		BL	@DUMMY(8)		; branch to it 
		JMP	GOUP			; if comes back: not found, TRY one level up
		JMP GOBACK			; force bounce

		REQU DUMMY,HERE		; restore to avoid error in pass 2
		
* Subroutine called by THROWBACK (with BLWP)
* ------------------------------
_$THROWBACK%S	 CTE DATA WREGS,$+2	; use _$THROWN workspace
		RTWP				; go back to THROW


* Subroutine called by CATCH (with BL)
* --------------------------
_$CAUGHT%S	 
		MOV	*11+,3			; number of registers to restore
		MOV	11,14			; change return point to after CATCHer
		MOV	 @TOTRY,4		; data saved in current TRY
		INCT 4				; skip link
		MOV	3,3				; check if negative
		JLT	SK5				; -1 means do not restore WP
		MOV	*4,13			; restore workspace ptr (otherwise, provided by THROW)
SK5		MOV	0,*13			; put error code into future R0
		MOV	1,@2(13)		; put errro info into future R1
SK6		ABS	3				; remove negation
		JEQ	SK2				; no registers: done
		SLA 3,12			; keep only 4 bits
		SRL	3,11			; 2 bytes per register
		AI	4,36			; skip WP, ptr to old TRY and entire workspace buffer
		S	3,4				; first register to restore	
		MOV	13,5			; get future workspace
		AI	5,32			; point to end of it
		S	3,5				; first target register
LP2		MOV	*4+,*5+			; restore workspace registers
		DECT 3
		JGT	LP2
SK2		RTWP

* Subroutine called by GETREGS (with BLWP)
* ----------------------------
_$GETWREGS%S	 CTE DATA WREGS2,$+2
		MOV	 @TOTRY,4		; data saved in current TRY
		INCT 4				; skip link
		MOV	*14+,3			; number of registers to restore
		JLT	SK6				; negative means do not restore WP, but still do regs
		MOV	*4,13			; restore WP			
		JMP SK6				; restore registers (if any)

* Data space
* ----------
		VAR:
TOTRY	DATA 0				; link to active TRY
WREGS2	DATA[3]	{}			; workspace 2, overlaps with WREGS, except for R13-R15
WREGS	DATA[16] {}			; workspace to preserve THROW return vectors

SKIPALL
		ENDM		

*-----------------------------------
* TRY macro, opens a handler section
*-----------------------------------
TRY		MACRO	0-2{14}
		IF {"%2"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%2"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		REQU	_$TRYER%S,_$TRYER%S+1	; increment try counter
		SETPAR	7,_$TRYER%S
			
		IF	_$T%7CATCHER%S>0
			SETPAR	8,_$T%7CATCHER%S-1	; only on pass 2: last catcher
			REQU	_$T%7C%8S%S,0	; end-of-chain link
		ENDIF
		REQU	_$T%7CATCHER%S,1	; init catcher
		SETPAR	9,_$T%7CATCHER%S		; current catcher

		BLWP	@_$TRYING%S	; save workspace registers		
		CTE DATA TOCATCH	; pointer to local data space
		CTE	DATA %1

		VAR:
TOCATCH	DATA _$T%7C0S%S		; link to first CATCH
WP		DATA 0				; workspace pointer saved be TRY
OLDLINK	VAR	DATA 0
WRBUF	DATA[16] {}			; buffer to save user's workspace

		ENDM

*-----------------------------------
* TRYEND macro, ends handler section
*-----------------------------------
TRYEND	MACRO	0-1
		IF {"%1"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%1"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		BLWP	@_$TRYEND%S
		ENDM

*-----------------------------------
* CATCH macro, catches thrown error codes
*-----------------------------------
CATCH	MACRO	0-4{0,>FFFF,14}
		IF {"%4"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%4"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		SETPAR	7,_$TRYER%S		; use parameters to generate label names
		SETPAR	9,_$T%7CATCHER%S		; current catcher
		SETPAR	8,_$T%7CATCHER%S-1	; previous catcher
		REQU	_$T%7CATCHER%S,_$T%7CATCHER%S+1	; increment catcher counter
		REQU	_$T%7C%8S%S,$		; modify previous link to point here
DUMMY
HERE	
		IF	%0>1			; value range
			CI	0,%1		; lower limit
			JL	ANOTHER		; no
			CI	0,%2		; upper limit
			JLE	FOUND		; in range, error caught
			JH	ANOTHER		; no
		ELIF %0>0			; single value
			CI	0,%1		; caught
			JNE	ANOTHER		; no
		ENDIF				; value met or no param = catch all
		JMP FOUND			; error caught

ANOTHER	LI	8,_$T%7C%9S%S		; get link to next CATCH
		MOV	8,8				; make sure there's one
		JEQ	NOMORE
		REQU	DUMMY,_$T%7C%9S%S	; make it a code label
		B	@DUMMY			; take next link
		REQU	DUMMY,HERE	; to avoid error on pass 2
NOMORE	B	*11				; no error handler, back to _$THROWN

FOUND	BL	@_$CAUGHT%S		; error caught, restore wregs
		CTE DATA %3

		ENDM

*-----------------------------------
* CATCHALL macro, catches all error codes
*-----------------------------------
CATCHALL MACRO	0-2{14}
		IF {"%2"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%2"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		BL	@_$CAUGHT%S		; restore wregs
		CTE DATA %1

		ENDM


*-----------------------------------
* PASSUP macro, relays thrown error codes to upper TRY
*-----------------------------------
PASSUP	MACRO	0-3{0,>FFFF}
		IF {"%3"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%3"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		SETPAR	7,_$TRYER%S		
		SETPAR	9,_$T%7CATCHER%S	
		SETPAR	8,_$T%7CATCHER%S-1
		REQU	_$T%7CATCHER%S,_$T%7CATCHER%S+1	
		REQU	_$T%7C%8S%S,$		
DUMMY
HERE	
		IF	%0>1		
			CI	0,%1	
			JL	ANOTHER	
			CI	0,%2
			JLE	FOUND	
			JH	ANOTHER	
		ELIF %0>0		
			CI	0,%1	
			JNE	ANOTHER	
		ENDIF			
		JMP FOUND		

ANOTHER	LI	8,_$T%7C%9S%S	
		MOV	8,8			
		JEQ	NOMORE
		REQU	DUMMY,_$T%7C%9S%S
		B	@DUMMY			
		REQU	DUMMY,HERE	
NOMORE	B	*11				


FOUND	B		@_$PASSED%S	; error caught but passed up
		ENDM

*-----------------------------------
* BOUNCE macro throws error back to calling THROW
*-----------------------------------
BOUNCE	MACRO	0-3{0,>FFFF}
		IF {"%3"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%3"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		SETPAR	7,_$TRYER%S		
		SETPAR	9,_$T%7CATCHER%S	
		SETPAR	8,_$T%7CATCHER%S-1
		REQU	_$T%7CATCHER%S,_$T%7CATCHER%S+1	
		REQU	_$T%7C%8S%S,$		
DUMMY
HERE	
		IF	%0>1		
			CI	0,%1	
			JL	ANOTHER	
			CI	0,%2	
			JLE	FOUND	
			JH	ANOTHER	
		ELIF %0>0		
			CI	0,%1	
			JNE	ANOTHER	
		ENDIF
		INCT 11					; skip a JMP upon return			
NOMORE	B	*11				

ANOTHER	LI	8,_$T%7C%9S%S		
		MOV	8,8			
		JEQ	NOMORE
		REQU	DUMMY,_$T%7C%9S%S	
		B	@DUMMY			
		REQU	DUMMY,HERE	

		ENDM

*-----------------------------------
* THROW macro, throws an error code
*-----------------------------------
THROW	MACRO	1-3{0}
		IF {"%3"=="LOCAL"}					; get segment number
			SETPAR S,A$$M.$SEGNB
		ELIF {"%3"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) ; check segment local/global status
			SETPAR S,A$$M.$SEGNB
		ENDIF
		IF	%0>1
			BLWP @_$THROWN%S	; call dedicated subroutine
			CTE DATA %1			; pass error code
			CTE DATA %2			; pass optional data
		ELSE
			BLWP @_$THROWN%S	; call dedicated subroutine
			CTE DATA %1			; pass error code 
			CTE DATA 0			; no optional data
		ENDIF

		ENDM

*-----------------------------------
* RETHROW macro, throws the same error to parent TRY
*-----------------------------------
RETHROW	MACRO 0-1	
		IF {"%1"=="LOCAL"}				
			SETPAR S,A$$M.$SEGNB
		ELIF {"%1"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) 
			SETPAR S,A$$M.$SEGNB
		ENDIF
		BLWP @_$RETHROWN%S		; call dedicated subroutine
		ENDM

*-----------------------------------
* THROWBACK macro, return to THROW
*-----------------------------------
THROWBACK	MACRO	
		IF {"%1"=="LOCAL"}				
			SETPAR S,A$$M.$SEGNB
		ELIF {"%1"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) 
			SETPAR S,A$$M.$SEGNB
		ENDIF
		BLWP @_$THROWBACK%S		; call dedicated subroutine
		ENDM

*-----------------------------------
* GETWREGS macro, restores workspace registers
*-----------------------------------
GETWREGS	MACRO 0-1{14}
		IF {"%1"=="LOCAL"}				
			SETPAR S,A$$M.$SEGNB
		ELIF {"%1"<>"GLOBAL"}&&(A$$M.$SEGFL&>4000) 
			SETPAR S,A$$M.$SEGNB
		ENDIF
		BLWP @_$GETWREGS%S		; call dedicated subroutine
		CTE DATA %1
		ENDM
