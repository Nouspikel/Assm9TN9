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

		CSEG	"TEST"
	B	@START

CL1	CLASS
MB1	DATA	0

CL1	PROC
	B	*11	
	
T1	TEXT "1234"
D1	DATA 0
B1	BYTE 1,2
	PARAM T1,D1,B1

	ENDP

DESTROY	PROC
	B	*11
	ENDP

PR2	PROCW	>83E0
	RTWP
	ENDP

	ENDC

DUMMY DATA	>1234
PTR1 CL1*	0
OB1  CL1	"5678",PTR1,>12


* Initialisation 
* --------------
* User must include this macro at start of program / segment:
*	OOINIT	stackname,stacksize

* This macro expands as:
START	BLWP	@OOINIT	
	CTE DATA	HEAP		stack address	
	CTE DATA	256			size of dynamic stack (can be 0)
	CTE DATA	$INIOBJ:TEST		list of objects to init in TEST segment	

* Construction
* ------------
*	NEW	PTR1,class(initialisation)	This macro expands as:

	BLWP	@OONEW			create new object, return with dedicated workspace !
	DATA	PTR1			adress of pointer to future object		
	DATA	$INICLASS:CL1	class	v-table init data at end of class code
	PASSPARAMS				macro to pass parameters to constructor (use R3 indexed variables)
	BL	@OONEW2				call constructor (with current workspace, constructor ptr in *R1, returns with RTWP)

* Test procedure call
* -------------------
	MOV	@PTR1,R1
	BLWP @PR2:CL1(R1)

* Destruction
* -----------
*	DELETE PTR1		this macro expands as:

	BLWP	@OODEL
	DATA	PTR1		object ptr
	DATA	$INICLASS:CL1	v-table init data at end of class code


* Termination
* ----------- 
* User should include this macro at end of program/segment
*	OOEND

* This macro expands as:
	BLWP	@OOEND		
	DATA	$INIOBJ:TEST

	COPY "OONEEDED.S"

HEAP	DATA[256]
		CEND
		END

