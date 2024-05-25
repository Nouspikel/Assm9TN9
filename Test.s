* Test inner classes and complex addressing
* =========================================
	PRAGMA LIST FILENAME("Test.lst",1) SHOW(1,1,1) ADDRESS_SEGMENT(2) ADDRESS_SEPS(:|) CODE_SIZE(15,78,999) CODE_TAG(1) CODE_SEPS( |) SOURCE_SIZE(0,60,999) SOURCE_MACRO(0)
	CSEG	"TEST","$DATA"

	LI		R1,>1111	start mark

* Class definition
* ----------------
CL1	CLASS	INSIDE CL2
M0	DATA	0
M1	BYTE[2]	{0,0}
	ENDC

CL2	CLASS
M2	DATA	0
M3	CL1
M4	STATIC DATA >8888
	ENDC

* Structure type definition
* -------------------------
ST1	TYPEDEF STRUCT
M1	DATA	0
M2	BYTE[6]	{0}
	ENDT

* Declare data
* ------------
	VAR:
*O1	CL1		illegal
O2	CL2
AO	CL2[3]
	
S1	STRUCT
M1	DATA	>1234
M2	BYTE[]	{1,2,3,4,5,6}
	ENDT

S2	ST1		{>5678,{7,8,9,10,11,12}}

* Access structures
* -----------------
	LI		R1,>2222	start of code mark
	LI		R1,S1
	LI		R2,S2
	CLR		@S1.M1
	MOVB	@S1.M2[0],@S2.M2[1]	

* Access class members
* --------------------
	LI		R1,O2
	MOV		@O2.M2,@O2.M3.M1
	SETO	@O2.M4
	LI		R1,AO
	LI		R0,AO[0]
	LI		R1,AO[1]
	LI		R1,AO[2]
	MOV		@AO[1].M3.M1,@AO[0].M2
	SETO	@AO[1].M4

	LI		R2,>3333	endmark

	CEND
	END