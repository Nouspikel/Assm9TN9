	COPY	"Init99.s"
* Test nested objects

	CSEG	"TEST",LOCAL
	B	@START

* Class declarations
* ------------------

* Embryonic class
CL3 CLASS

CTOR PROC
	LI	0,>0103
	B	*11
	ENDP

DTOR	PROC
	LI	0,>FF03
	B	*11
	ENDP

	ENDC

*

* Class with nested objects
CL2 CLASS

* Nested objects
	PUBLIC:
M1	CL3
M2	CL3

CTOR PROC
	LI	0,>0102
	B	*11
	ENDP

DTOR	PROC
	LI	0,>FF02
	B	*11
	ENDP

	ENDC

*

* More complex class
CL1	CLASS

* Member variables
	PUBLIC:
M1	CL2
M2	CL2
M3	DATA	0

* Constructor
CTOR PROC
	PARAMS PARLIST,NBPAR,(T1,D1)
	PARAMS B1,T1,(D1)

	LI	0,>0101
	MOV @PARLIST(9),1	get params list index (0 if none)			
	MOV	@NBPAR(9),0		get number of parameters passed
	B	*11

T1	TEXT "1234"		
D1	DATA 0
B1	BYTE 1,2
NBPAR DATA 0
PARLIST DATA 0
	ENDP

* Replicator
RTOR PROC
	LI	0,>0201
	MOV @M3(1),@M3(9)	copy operations
	B	*11
	ENDP
		
* Destructor
DTOR	PROC
	LI	0,>FF01		to recognize destructor
	B	*11
	ENDP

* Another proc
PR2	PROCW	>83E0,CT_BLWP
	LI	0,>0301
	RTWP
	ENDP

	ENDC

* Global data
* -----------
DUMMY DATA	>1234
	VAR:
TEMP1	GLOBAL DATA 0
PTR1 CL1*	0
OB1  CL1	"test",>1234	
OB2  CL1	; in this comment the semicolon is mandatory
OBAR CL1[3] {{"1111"},{},{"2222",>2222}}

* Initialisation 
* --------------
* User may include this macro at start of program / segment:
START	OOINITM	HEAP,256,$INIOBJ_TEST

* Alternatively, include the following (which the macro expands to)
*	BLWP	@OOINIT	
*	CTE DATA	HEAP		stack address	
*	CTE DATA	256			size of dynamic stack (can be 0)
*	CTE DATA	$INIOBJ_TEST		list of objects to init in TEST segment	

* MOVE instruction
* -----------------
	MOVE	@OB1,@OB2		test object to object copy
	LI	1,OB1
	MOV	1,@PTR1
	LI	2,OB2
	MOVE	*PTR1,@OB2		test pointer to object copy
	MOVE @OB1,*2			test object to register ptr copy
	MOVE *R2,*PTR1			test register ptr to pointer copy

* Construction
* ------------
	NEW	PTR1,CL1	

* This macro expands as:
*
*	BLWP	@OONEW			create new object, return with dedicated workspace !
*	CTE DATA	PTR1			adress of pointer to future object		
*	CTE DATA	$INICLASS:CL1#TEST	class	v-table init data at end of class code
*	PASSPARAMS				macro to pass parameters to constructor (use R3 indexed variables)
*	BL	@OONEW2				call constructor (with current workspace, constructor ptr in *R1, returns with RTWP)

* Test procedure call
* -------------------
	CALL  @OB1.PR2			call via object

* This pseudo-macro expands as:
*
*	MOV 11,@TEMP1
*	PASSPARAMS
*	BLWP @%N:%C(11)
*	GETRETVAL

	CALL *PTR1->PR2			call via ptr

* This pseudo-macro expands as:
* 	MOV 11,@TEMP1
*	MOV	@%P,11				MOV	@PTR1,R11
*	PASSPARAMS
*	BLWP @%N:%C(11)			BLWP @PR2:CL1#TEST(R11)
*	GETRETVAL

* -----------
	DELETE PTR1		this macro expands as:

*	BLWP	@OODEL
*	CTE DATA	PTR1		object ptr
*	CTE DATA	$INICLASS:CL1#TEST	v-table init data at end of class code


* Termination
* ----------- 
* User may include this macro at end of program/segment
	OOENDM	$INIOBJ_TEST

* ALternatively, use the macro expansion direclty<.
*	BLWP	@OOEND		
*	CTE DATA	$INIOBJ_TEST

HERE	JMP HERE	forever loop

	COPY "OONEEDED.S"

HEAP	VAR DATA[256]	{0}
		CEND
		END

