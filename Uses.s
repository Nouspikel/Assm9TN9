* Test USES: registers used by a PROC

P5	PROC
	USES R1,R14,R15,R0
	MOV	R1,R1		ok
	MOV	R1,R2		R2 modified #1
	MOV	R3,R14		R3 not modified $1
	MOV	R1,*R2		R2 not modified	$2
	MOV	R1,*R2+		R2 incremented #2
	MOV *R2+,R1		R2 incremented #3
	MOV	R1,@>1234(R2) R2 not modified $3
	CB	R1,R2		R2 not modified $4
	CLR	R1			ok
	CLR R2			R2 modified #4
	X	R1			ok
	X	R2			R2 not modified $5
	LI	R1,>1234	ok
	LI	R2,>1234	R2 modified #5
	CI	R2,>1234	R2 not modified $6
	STST R1			ok
	STST R2			R2 modified #6
	SRL R1,5		ok
	SRL R2,5		R2 modified #7
	COC	R1,R2		R2 not modified $7
	XOR	R1,R2		R2 modified #8
	SBO	1			R12 not modified $8
	LDCR R1,1		R12 not modified $9
	B	@P6			ok
	BL	@P6			R11 not declared #9
	BLWP @P6		ok
	RTWP			R13 not declared #10
	MPY R14,R1		R1 ok, R2 modified #11
	MPY R14,R13		R13 modified, R14 ok #12
	MPY	R14,R4		R4+R5 modified #13
	MPY	R14,R15		writing one word after R15 #14
	DIV R14,R1		R2 modified (remainder) #15
	DIV R14,R13		R13 modified #16
	DIV R14,R14		ok
	DIV R14,R15		writing one word after R15 (remainder) #17
	ENDP

P6	PROC
	USES =>4002		this is R14 and R1
	ABS R0			R0 not declared #18
	ABS R1			ok
	ABS R2			R2 not declared #19
	ABS R13			R13 not declared #20
	ABS	R14			ok
	ABS R15			R15 not declared #21
	ENDP

P2	PROC
	USES R11,R10,R0
	MOV	11,10
	BL	@P3			reusing R0 #22
	SETO 0
	B	*10
	ENDP

P3	PROC
	USES R0
	CLR	R0
	BLWP @P4
	B	*11			R11 not declared $10
	ENDP

P1	PROC
	USES R9			
	MOV	11,9		R11 not declared $11
	BL	@P2			R11 modified #23
	B	*9
	ENDP
	
P4	PROCW >83E0
	USES 13,14
	RTWP			R15 modified #24
	ENDP

	END