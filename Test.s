************************
* Test PROCW vectors   *
************************
		CSEG	"TEST","MYDATA",LOCAL,LOCALDATA
		PRAGMA ERRORS	1,1
		JMP	START			skip class code

* Define a class
* --------------
CL1	CLASS

M_WREGS	DATA[16]

MP1	PROCW	>83E0	
	RTWP	
	ENDP

MP2	PROCW	(M_WREGS)	
	RTWP	
	ENDP

	PROCW	*MP3
	RTWP
	ENDP

MP3	CTE DATA[2]	{>83E0,MP3.$CODE}
MP4	CTE DATA[2]	{>83E0,MP4.$CODE}

	PROCW	*MP4
	RTWP
	ENDP

	ENDC

* Declare objects

	VAR:
PTR1	CL1*		0			a pointer
OB1		CL1						an object
WREGS	DATA[16]	{0}			workspace
HEAP	DATA[256]	{0}			heap for new objects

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

* Destruction		
* -----------
*	DELETE pointer		this macro expands as:

	BLWP	@OODEL
	CTE DATA	PTR1		object ptr
	CTE DATA	$INICLASS:CL1	v-table init data at end of class code

* Termination		
* ----------- 
* User should include this macro at end of program/segment
*	OOEND	objectlist

* This macro expands as:
	BLWP	@OOEND		
	CTE DATA	$INIOBJ_TEST

		BLWP	@0


P1	PROCW	WREGS
	RTWP
	ENDP

PX	PROCW	*P2
	RTWP
	ENDP

P3	DATA[2]	{WREGS,P3.$CODE}
P2	DATA[2]	{WREGS,P2.$CODE}

PX	PROCW	*P3
	RTWP
	ENDP

	INCLUDE "OONEEDED.S"
	CEND

	PRAGMA TABLE PROCS
	PRAGMA SUBTABLE MEMBERS NAME LONGNAME SIZE DIMS(20)
	PRAGMA TABLE CLASSES NAME SIZE NMEMBERS MEMBERS
	PRAGMA TABLE SYMBOLS
	PRAGMA SUBTABLE MEMBERS NAME VALUE SIZE TYPE
	PRAGMA TABLE CLASSES NAME MEMBERS
		END

