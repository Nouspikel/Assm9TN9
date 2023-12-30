* Test NAMESPACE and USING
* ========================
LF_LOCAL	EQU	>4000

	CSEG	"TEST",LF_LOCAL
	NAMESPACE "A"

	NAMESPACE "B1"
J0	JMP	J0+2
J1	JMP J1+2		namespace /A/B1
	ENDN

J1	JMP	J1+2		namespace /A

	NAMESPACE "B2"
J1	JMP J1+2		namespace /A/B2
J3	JMP	J3+2
	ENDN

	USING	"B1"
	USING	"/A/B2"

	JMP	J3			using B2
	JMP	J0			using B1

	NAMESPACE "B1"
J2	JMP J2+2		namespace /A/B1
	JMP	J1			namespace /A/B1 other chunk
	ENDN

	USING	~"B1"	forget B1
	USING	0		forget all namespaces
	ENDN
J4	JMP	J4+2		no namespace

* Test global and local proc

G0	GLOBAL	DATA 0		global no proc: label
L0	LOCAL	DATA 0		local no proc: label#segname

PR1	PROC	LOCAL
	B	*11
G1	GLOBAL	DATA 0		global in local proc: label
L2	LOCAL	DATA 0		local in local proc: label#segname
P3	DATA 0				in local proc: label@procname#segname
	ENDP

PR2 PROCW	>83E0,GLOBAL
	RTWP
G2	GLOBAL DATA 0		global in global proc: label
L2	LOCAL	DATA 0		local in global proc: label#segname
P2	DATA 0				in global proc: label@procname
	ENDP

PR3	PROC	CLONE
	B	*R11
	ENDP

	BL	@PR1		local from segment
	BLWP @PR2		global from segment
	BL	@PR3		segment-defined from segment

* Test global and local classes

CL1	CLASS	CLONE

G4	GLOBAL DATA 0		global in local class: label
L4	LOCAL	DATA 0		local in local class: label#segname
P4	DATA 0				member in local class: label:classname

PR1	PROC
	B	*11 
G5	GLOBAL DATA 0		global in member proc in local class: label
L5	LOCAL	DATA 0		local in member proc in local class: label#segname
P5	DATA 0				in member proc in local class: label@procname:classname#segname
	ENDP
	ENDC

CL2	CLASS	GLOBAL

G6	GLOBAL	DATA 0		global in global class: label
L6	LOCAL	DATA 0		local in global class: label#segname
P6	DATA 0				member in global class: label:classname
PR1	PROC
	B	*11
G7	GLOBAL DATA 0		global in member proc in local class: label
L7	LOCAL	DATA 0		local in member proc in local class: label#segname
P7	DATA 0				in member proc in local class: label@procname:classname
	ENDP
	ENDC

O1	CL1				local class from same segment
O2	CL2				global class from same segment
	CEND

	CLONE	PR3,"TEST"
	CLONE	CL1,"TEST"
	BL	@PR1		error: local proc from outside segment
	BLWP @PR2		global from outside: ok
	BL	@PR3		segment-defined from outside: error if local segment

O3	CL1				error: local class from outside segment
O4	CL2				global class from outside segment: ok
	END
