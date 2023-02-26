	IF 1>0
	 ABS	R0
	ENDIF

	IF (1>0)&&(2>1)
	 ABS	R1
	ENDIF

	IF (0>1)&&(0<1)||(1<2)&&!(1>2)
	 ABS  R2

	IF ((0>1)||(0<1))&&!(2<=1)
	 ABS	R3
	ENDIF

	IF (0&&1)<(0||1)
	 ABS R4
	ENDIF
	END