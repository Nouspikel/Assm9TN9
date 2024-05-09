* Test conditional loops
* ======================
	CSEG	"TEST","$DATA"

	REQU X,0
	WHILE X<2
L1	LI	R0,>1111

		REPEAT
L2		B	@L2
		REQU	X,X+1
		UNTIL X&1==0
	
	LOOP

	CEND
	END