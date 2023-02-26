* Testing macros
*---------------

* Labels

M0	MACRO
L1	DEC	R0
	JNE L1
	JMP %$
	ENDM

LP4	M0
LP5	M0
LP6	M0

* More labels: params and external

M1	MACRO	%X
_L3	MOV	R11,R10
	JMP	%X	
	ENDM

M2	MACRO	1
	JMP	_L3
%1	B	*R11
	ENDM

	M1	_LP1
	CLR	R11
	M2	_LP1

LP3	MOV	R11,R10				crosscheck
	JMP LP2
	CLR	R11
	JMP	LP3
LP2	B	*R11

* Separators

M3	MACRO %A,%C-->%B		passed by name
	MOV	%A,%B
	CLR	%C
	ENDM

	M3	R0,R1-->R2

M4	MACRO	:3				;passed by number
	MOV	%1,%3
	CLR	%2
	ENDM

	M4	R0:R1:R2

	MOV	R0,R2				crosscheck
	CLR	R1

* Default parameters

M5	MACRO 0-3 <R1,R2,@TEST>	 by number
	ABS   %1
	MOV   %2,%3
	ENDM

	M5

	ABS R1					crosscheck
	MOV R2,@TEST

	M5	,R9

	ABS	R1					crosscheck
	MOV R9,@TEST

M6	MACRO %X='R1',%Y=<R2>	by name
	MOV %X,%Y
	ENDM

	M6
	MOV R1,R2				crosscheck

	M6	R3
	MOV	R3,R2				crosscheck

	M6	,R5
	MOV	R1,R5				crosscheck

	M6	R3,R4
	MOV	R3,R4				crosscheck

* Required parameters

M7	MACRO %X='R1',%!Y		by name
	S	%X,%Y
	ENDM

	M7	R0,R2
	M7	R0

	S	R0,R2				crosscheck

M8	MACRO	2-5 <R3,R4,12>		by number
	A	%1,%2
	A	%3,%4
	CLR	@TEST+0%5
	ENDM

	M8	R1,R2
	M8	,R2,44
	M8	

	A	R1,R2				crosscheck
	A	R3,R4
	CLR @TEST+012

TEST	DATA 0
	END