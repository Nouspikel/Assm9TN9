* Test nested conditions
* ======================
 IF 0
	IF 0
	 ABS	R0	false, 2nd if
	ELSEIF 0
	 ABS R1	false, 2nd elif
	ELSE
	 ABS R2	false, 2nd else
	ENDIF
 ELSEIF 1
	IF 1
	 ABS R3	true, 2nd if
	ELSEIF 1
	 ABS R4	true but skipped, 2nd elif
	ELSE
	 ABS R5	skipped, 2nd else
	ENDIF
 ELSEIF 1
	ABS R6	true but skipped, 1st elif
 ELSE
    ABS R7		skipped, first else
 ENDIF

	ABS R8	crosscheck

	END