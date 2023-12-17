* Test NAMESPACE and USING
* ========================

	NAMESPACE "A"

	NAMESPACE "B1"
L0	JMP	L0+2
L1	JMP L1+2		namespace /A/B1
	ENDN

L1	JMP	L1+2		namespace /A

	NAMESPACE "B2"
L1	JMP L1+2		namespace /A/B2
L3	JMP	L3+2
	ENDN

	USING	"B1"
	USING	"/A/B2"

	JMP	L3			using B2
	JMP	L0			using B1

	NAMESPACE "B1"
L2	JMP L2+2		namespace /A/B1
	JMP	L1			namespace /A/B1 other chunk
	ENDN

	USING	~"B1"	forget B1
	USING	0		forget all namespaces
	ENDN

	END
