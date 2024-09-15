* Test MOVE instruction
* =====================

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

*OORTOR	RTWP

SAVR9 EQU 0

		CSEG	"TEST","$DATA"

* Typedef to test structures
STT1	TYPEDEF	STRUCT
M1		DATA	1,2
M2		BYTE[2]	
		ENDT

* Class to test member variables
CL1		CLASS
MB1		DATA[3]
MB2		STT1	
MB3		CL1*
RTOR	PROC
		PARAMS DEST
		B	*11
DEST	CL1*
		ENDP
		ENDC

* Typedef to test structures
STT2	TYPEDEF	STRUCT
M1		CL1*	OBJ1
M2		DATA	0
		ENDT

* Global variables
CTE1	DATA	>1111
		VAR:
SAVR1	DATA	9
SAVR2	DATA	0
VAR1	DATA[3][2]	{1,2,3,4,5,6}
VAR2	DATA	>3344

* Structures
ST1		STRUCT
M1		DATA	1,2,3
M2		BYTE	2,0
M3		STT1	{1,{2,3}}
M4		DATA[3]	{1,2,3}
M5		CL1*	OBJ1
M6		DATA*	VAR2
		ENDT
ST2		STT1	{1,{2}}	
ST3		STT2	{OBJ1,1}

* Objects, pointers and their arrays
OBJ1	CL1	
OBJ2	CL1[2]
OBJ3	CL1[3]	
PTR1	CL1*	OBJ1
PTR2	CL1*[2]	{OBJ1,OBJ1}
PTR3	CL1*[3]	{OBJ1,OBJ1,OBJ1}	
PTR4	CL1[]*	OBJ2
PPTR	CL1*	PTR1
PTR5	DATA*	CTE1
PPTR1	DATA*	PTR5


* Entire objects via replicator
		MOVE	@OBJ2[1],@OBJ3[2]		entire object as an array member
		MOVE	@OBJ2,@OBJ3				array of objects
		MOVE	@ST3.M1,@ST3.M1			entire object as a structure member
		MOVE	*PTR3,*PTR4				array of ptrs vs ptr to an array
		MOVE	*@ST1.M5,@OBJ1			pointer is a structure member
		MOVE	*@OBJ1.MB3,@OBJ1		entire object pointed at by a class member

* Regular assembly addressing modes			
		MOVE	@VAR2,R1				symbolic, register
		MOVE	12,*1					immediate, indirect
		MOVE	"ab",*R1+				text, incremented
		MOVE	@VAR2+12,@VAR2(5)		symbolic+offset, symbolic indexed
		MOVE	@VAR2+34(R2),@>A004		symbolic+offset indexed, absolute
		MOVE	@>BCCC(R1),R3			absolute, indexed
		MOVE	@CTE1,@VAR2				constant to variable

* Arrays and structures
		MOVE	@VAR1[0][0],@VAR1[2][1]	same size array element
		MOVE	@ST1.M2,@ST1.M1			smaller into larger
		MOVE	@ST1.M1,@ST2.M1			same size structure members
		MOVE	@ST1.M3.M1,@ST1.M4[2]	same size, struct submember into mb array

* Moving more than 1 word
		MOVE(DATA)	@VAR2,@VAR1			smaller into larger
		MOVE	@VAR1,@VAR1				same size arrays
		MOVE	@ST1,@ST1				same size structures
		MOVE	@VAR1,*3				larger into smaller
		MOVE	@VAR1,*3+				should fit

* Member variables
		MOVE	@OBJ1,@OBJ1				entire object
		MOVE	*PTR1,*PTR1				entire object through pointer
		MOVE	@OBJ2,@OBJ3				array of objects
		MOVE	@VAR2,@OBJ1.MB1			member through object
		MOVE	@OBJ1.MB2.M1,@OBJ1.MB1[1]
		MOVE	*PTR1->MB1,*PTR1->MB1		member through pointer
		MOVE	*R2:STT1->M1,*1:CL1->MB1	member through register

* Weirdos
		MOVE	**PPTR1,@ST3			double indirection (works up to 16 *)
		MOVE	*@ST1.M6,@VAR2			pointer is a structure member (**@ also works)

		COPY	"OONEEDED.S"
		CEND
		END

