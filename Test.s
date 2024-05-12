* Test conditional loops
* ======================
	PRAGMA MAXLOOPS 20

	CSEG	"TEST","$DATA"

	CLR	R2

* FOR-NEXT loop
* -------------

	FOR "REQU X,0","X<2","REQU X,X+1"
L1		LI	R0,>1111

		FOR "REQU Y,0","Y<2","REQU Y,Y+1"
L2			LI	R0,>2222
			B	@L2
		NEXT
		B		@L1
	NEXT

* WHILE-LOOP loops
* ----------------
	
	REQU X,0
	WHILE X<3
L1		LI	R0,>3333
		REQU Y,0
		WHILE Y<2
L2			B	@L2
			REQU	Y,Y+1
		LOOP
		REQU	X,X+1
	LOOP
	
* REPEAT-UNTIL loops
* ------------------

	REQU X,0
	REPEAT
L1		LI	R0,>4444
		REQU Y,0
		REPEAT
L2			B	@L2
			REQU	Y,Y+1
		UNTIL Y>2
		REQU	X,X+1
	UNTIL X>2

* Mixed loop
* ----------
	FOR "REQU X,0","X<2","REQU X,X+1"
L1		LI	R0,>5555
		REQU Y,0
		REPEAT
L2			B	@L2
			REQU Z,2
			WHILE Z>0
L3				SETO R0
				REQU Z,Z-1
			LOOP
			REQU	Y,Y+1
		UNTIL Y>2
	NEXT

	CEND
	END