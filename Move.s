* Test MOVE instruction

LF_STACKRT EQU 4
LF_STACKVAR EQU 8
LF_VIRTUAL EQU 256
LF_MEMBER EQU >1000
LF_BL EQU 1
LF_BLWP EQU 2
CT_SYMBOLIC EQU 0
CT_INDIRECT EQU 1
CT_OBJECT EQU 2
CT_PTR EQU 3
CT_REGISTER EQU 4
CT_REGPTR EQU 5

SAVR9 EQU 0

		CSEG	"TEST","$DATA"

* Class to test member variables
CL1		CLASS
MB1		DATA	>1122
		ENDC

* Global variables
		VAR:
SAVR1	DATA	9
SAVR2	DATA	0
VAR1	DATA[3][2]	{1,2,3,4,5,6}
VAR2	DATA	>3344		
OBJ1	CL1	
PTR1	CL1*	OBJ1	

* Test regular assembly addressing modes			
		MOVE	@VAR2,R1				symbolic, register
		MOVE	12,*1					immediate, indirect
		MOVE	"ab",*R1+				text, incremented
		MOVE	@VAR2+12,@VAR2(5)		symbolic+offset, symbolic indexed
		MOVE	@VAR2+34(R2),@>A004		symbolic+offset indexed, absolute
		MOVE	@>BCCC(R1),R3			absolute, indexed

* Arrays and structures
		MOVE	@VAR1[0][0],@VAR1[2][1]

* Test moving more than 1 word
		MOVE	@VAR2,@VAR1				smaller into larger
		MOVE	@VAR1,@VAR1				same size
		MOVE	@VAR1,*3				larger into smaller
		MOVE	@VAR1,*3+				should fit

* Test access to member variables
		MOVE	@OBJ1,@OBJ1				entire object
		MOVE	*PTR1,*PTR1				entire object through pointer
		MOVE	@VAR2,@OBJ1.MB1			member through object
		MOVE	@VAR2,*PTR1->MB1		member through pointer
		MOVE	@VAR2,*1->CL1:MB1		member through register

		CEND
		END

