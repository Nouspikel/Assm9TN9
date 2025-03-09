***********************
* Test member procs   *
***********************
		INCLUDE	"INIT99.S"
		CSEG	"TEST","MYDATA",LOCAL,LOCALDATA
		PRAGMA ERRORS	1,1
		JMP	START			skip class code

* Define a class
* --------------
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

* Declare objects

	VAR:
PTR1 CL1*	0					a pointer
OB1  CL1	"5678",PTR1,>12		an object
MPTR DATA	0					a memory pointer
HEAP DATA[256]	{0}				heap for new objects

* Initialisation 
* --------------
* User must include this macro at start of program / segment:
*	OOINITM	stackname,stacksize,objectlist

* This macro expands as:
START	LWPI	>20BA	
	BLWP	@OOINIT	
	CTE DATA	HEAP		stack address	
	CTE DATA	256			size of dynamic stack (can be 0)
	CTE DATA	$INIOBJ_TEST		list of objects to init in TEST segment	

* Construction
* ------------
*	NEW	pointer,class(initialisation)	This pseudo-macro expands as:

	BLWP	@OONEW			create new object, return with dedicated workspace !
	CTE DATA	PTR1			adress of pointer to future object		
	CTE DATA	$INICLASS:CL1	class	v-table init data at end of class code
	PASSPARAMS				macro to pass parameters to constructor (use R3 indexed variables)
	BL	@OONEW2				call constructor (with current workspace, constructor ptr in *R1, returns with RTWP)

* Test procedure call
* -------------------
*	MOV	@PTR1,R1
*	BLWP @PR2:CL1(R1)

* Test memory allocation
* ----------------------
	LI	0,>0010			size needed
	LI	1,MPTR			pointer
	BLWP @OOMALLOC

	LI	0,>0010			size needed
	CLR	1				repeat, no pointer
	BLWP @OOMALLOC

	BLWP	@OOCURATE	gets amount of free space
	CTE DATA 0

* Destruction		
* -----------
*	DELETE pointer		this macro expands as:

	BLWP	@OODEL
	CTE DATA	PTR1		object ptr
	CTE DATA	$INICLASS:CL1	v-table init data at end of class code

* Test heap defragmentation
* -------------------------
	BLWP	@OODEFRAG

* Test memory freeing
* -------------------
	LI		1,MPTR
	BLWP	@OOFREE

	BLWP	@OODEFRAG		defragment again

	BLWP	@OOCURATE		frees orphan slots
	CTE DATA >0001


* Termination		
* ----------- 
* User should include this macro at end of program/segment
*	OOEND	objectlist

* This macro expands as:
	BLWP	@OOEND		
	CTE DATA	$INIOBJ_TEST

		BLWP	@0
		INCLUDE "OONEEDED.S"
		CEND


	PRAGMA SUBTABLE MEMBERS NAME SIZE DIMS(20)
	PRAGMA	TABLE TYPES NAME SIZE MEMBERS
	PRAGMA TABLE SYMBOLS
	PRAGMA SUBTABLE MEMBERS NAME VALUE SIZE TYPE
	PRAGMA TABLE CLASSES NAME MEMBERS
		END

