
* Define call type
* ----------------
LF_BL EQU 1

CT_BL CALLDEF LF_BL
	ENDT

	CSEG	"TEST","$DATA"
	LOCAL:
	B	@START

* Base class
* ----------
CL1	CLASS
	VAR:
M1 PUBLIC DATA 0
M2 PROTECTED DATA 0
M3 PRIVATE DATA 0

	FRIEND PROC5

PROC1	PROC CT_BL PUBLIC
	B	*R11
C1	DATA	1
C2	DATA	2
	PARAM C1
	ENDP

PROC2	PROC CT_BL PROTECTED
	B	*11
C3	DATA	3
C4	DATA	4
	PARAM C3
	ENDP

PROC3	PROC CT_BL PRIVATE 
C5	DATA	5
C6	DATA	6
	PARAM C5
	B	*R11
	ENDP

	ENDC

* Derived class
* -------------
CL2	CLASS	EXTENDS CL1
MB1	DATA 0

PROC4	PROC
	CLR @M1(9)	allowed 1
	CLR @M2(9)	allowed 2
	CLR @M3(9)	not allowed 1
	B *R11
	ENDP

	ENDC

* Data space
* ----------
	VAR:
OB1  CL1
OB2 GLOBAL CL2
V1	LOCAL  DATA 1
V2	GLOBAL DATA 2	

* Access member variables
* -----------------------

START	MOV	11,10
	CLR	@OB1+M1:CL1		allowed 3
	CLR	@OB1+M2:CL1		not allowed 2
	CLR	@OB1+M3:CL1		not allowed 3

	CLR	@OB1+M1:CL2		allowed 4
	CLR	@OB1+M2:CL2		not allowed 4
	CLR	@OB1+M3:CL2		not allowed 5

	B	*10

PROC5	PROC
	CLR	@OB1+M1:CL1		friend allowed 1
	CLR	@OB1+M2:CL1		friend allowed 2
	CLR	@OB1+M3:CL1		friend allowed 3
	B	*11

PV1	DATA 1
PV2	LOCAL DATA 2
PV3 GLOBAL DATA 3
	ENDP
	

		CEND

	CLR	@V1				local in another segment 1
	CLR	@V2				global in another segment 1
	CLR	@OB1+M1:CL1		local in another segment 2
	CLR	@OB2+M1:CL2		global in another segment 2
	CLR	@PV1
	CLR	@PV2
	CLR	@PV3

		END

