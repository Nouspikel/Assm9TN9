* Test structures and unions
* ==========================
	CSEG	"TEST","$DATA"

	VAR:
* A simple structure

S1	STRUCT
D1	DATA	>1111
D2	DATA	>2222
T1	TEXT	"ABCD"
	ENDT

	CLR	@S1.D1
	MOVB @S1.D2,@S1.T1

* A structure type (no data)

ST	TYPEDEF	STRUCT
D1	DATA	0
D2	DATA	0
T1	TEXT	"1234"
A1  BYTE[6] {}
	ENDT

* A structure of this type 

S2	ST		{>3333,>4444,"wxyz",{1,2,3,4}}	


	CLR	@S2.D1
	MOVB @S2.A1[2],@S2.T1

* An array of structures

AS1 ST[3]	{{>0101},{>0202,>2222,"2222",{1,2,3}},{>0303}}  

	CLR	@AS1[0].D1
	MOVB	@AS1[1].A1[2],@AS1[2].T1

* A nested structure

S3	STRUCT
D1	DATA	>5555
SS1	ST		{>6666,>7777,"0000",{5,6,7,8}}
	ENDT

	CLR	@S3.D1
	SETO @S3.SS1.D1
	MOVB @S3.SS1.D2,@S3.SS1.T1

	CEND
	END