*=================================
* Object-oriented assembly routines
* ---------------------------------
* This file must be included in your program. Alternatively, you may use the DF80 version and REF the relevant routines
* REF OOINIT,OOEND,NEW,DELETE
* 
* Call OOINIT when beginning, OOEND when terminating you program.
* Call NEW to create a "soft" object on the fly and DELETE to delete it
* MALLOC and FREE are reserved for internal use
*---------------------------------------------------------------------------------
* Data structures generated be the assembler
* ---------------
*$INITAB				data to init v-table and call CTOR (located at end of class)
*		DATA	DTOR	address/offset of DTOR (0 if none)
*		DATA	SIZE	size of object data space
*		PROC*	PR1		proc ptr in object data space	
*		DATA	0		flag for B @
*		DATA	PR1A	real address/offset of PR1
*		PROC*	PR2		another proc
*		DATA	WS		workspace for BLWP procs
*		DATA	PR2A	real address/offset of PR2
*       ...				repeat for other procs
*		DATA	0		endmark
*		DATA	CTOR	address/offset of CTOR (0 if none)
*		DATA	0		$INIOBJ list of nested objects (0 if none)
*			
*$INIOBJ				list of hardcoded objects to init (global at end of program + segment-local at end of segment, class members at end of class)	
*		CLASS*	OB1		object ptr (offset for nested objects)
*		DATA	INITAB	initab ptr for this class
*		DATA	ptr1	ptr to init data just after object declaration (0 if none or nested)
*       ...				repeat for other objects
*		DATA	0		endmark
*
*
*MYOBJ	MYCLASS parlist	data init params for CTOR (located after object declaration)
*
*ptr1	DATA*	P1		address/offset of parameter
*		DATA	SIZE	number of bytes to copy
*		BYTE	B1,B2,B3	init data
*		EVEN
*       ...				repeat for other params
*		DATA	0		endmark
*
*=================================
		USING	"OONEEDED"
				B	@SKIPALL				skip to the end (non executable from here)

* Procedures calles with BLWP
* ---------------------------
OOINIT	CTE DATA	OOWR1,INIOO1
OOEND	CTE DATA	OOWR1,ENDOO1
OONEW	CTE DATA	OOWR1,OONEW1
OONEW2	B	@OONEW3	
OODEL	CTE DATA	OOWR1,OODEL1
OORTOR	CTE DATA	OOWR1,RTOR1	
MALLOC	CTE DATA	OOWR1,MALLOC2
FREE	CTE DATA	OOWR1,FREE2	

		USING	~"OONEEDED"

		NAMESPACE	"OONEEDED"
*
	
OOWR1	VAR DATA 0,1,2,3,4,5,6,7,8,9,10,11,1213,14,15
OOWR2	VAR DATA 0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
*-------------------------------
* OOINIT command
* --------------
* Must be called once to initialize hard objects and/or prepare the heap
*-------------------------------
*OOINIT	CTE DATA	OOWR1,INIOO1	vectors for BLWP

* Init heap (where to store objects created with NEW)

INIOO1	MOV	*14+,3		get heap ptr
	MOV	*14+,1		get heap size	
	JEQ SK16		no heap needed
	MOV	1,*3		save it to heap top
	A	3,1		point to end of heap
	CLR	*1		place endmark	

* Init hard-coded objects (i.e. declared as variables) List at end of segment/program
* Init nested objects (i.e. declared as class members) List at end of class

SK16	CLR	6			init object ptr
	CLR 4
	MOV	*14+,1		get ptr to list of hardcoded objects
	JNE LP13		return if none
SK27	RTWP

LP13	A	*1,6		new object ptr/offset (nested objects are always offsets)
	MOV	4,*6	save current list ptr into object, for recursivity
	S	*1,6	will be modified again below
	MOV	1,4		set new list ptr

	MOV	*4,0		test object ptr
	JEQ	SK25		no more: done with this list
	CI	0,>2000		ptr or offset ?
	JL	SK26		offset
	CLR 6			ptr: reset offset
SK26	A	0,6		coin object ptr

LP4	INCT 4			skip ptr
	MOV	*4+,1		get v-table init data ptr for nested object
	C	*1+,*1+		skip destructor and data size
	BL	@INITAB		init v-table (R1 now points at constructor)
	BL	@INIPAR		init CTOR params (if any, inct R4)
	BL	@CLCTOR		call constructor (R1 now points at nested objects)
	MOV	*1,*1	check for nested objects
	JNE	LP13	go down one level

SK25	MOV	6,0		current object ptr
LP14	S	@-6(4),0	remove previous offset
	MOV	*4,2		more objects in list ?
	JEQ	SK4			no
	CI	2,>2000		ptr or offset ?
	JHE	SK29		ptr
	A	0,2			offset: make it a ptr
SK29	MOV	*6,*2		copy parent list ptr
	MOV	2,6			next object in list
	JMP	LP4
			
SK4	MOV	*6,4		retrieve parent list ptr
	JEQ	SK27		0 = done
	MOV	0,6			current parent object
	JMP	LP14
*
*-------------------------------
* OOEND command
* -------------
* Should be called when terminating program to destroy hard objects
*-------------------------------
*OOEND	CTE DATA	OOWR1,ENDOO1	vectors for BLWP

ENDOO1	MOV	*14+,4		get list ptr
	JEQ	SK5		none
LP11 MOV	*4+,6		get object dataspace ptr
	JEQ	SK5		done
LP3	MOV	*4+,1		get v-table init data ptr (destructor address)
	INCT	4	skip constructor param list
	MOV	6,@OOWR2+18	pass "this" pointer into future R9
	MOV	*1,@OOWR2+22	pass destructor address into R11
	JEQ	LP3		no desctructor for this object
	LWPI	OOWR2	switch to dedicated workspace
	CI	11,>2000
	JHE	SK13
	A	9,11
SK13	BL	*11		call destructor
	LWPI	OOWR1	back to our workspace
	JMP	LP11		next object
*
*-------------------------------
* NEW command
* -----------
* Creates a new "soft" object on the heap, initia	lizes it
*-------------------------------
*OONEW	CTE DATA	OOWR1,OONEW1	vectors for BLWP

OONEW1	MOV	*14+,2		get pointer address
	MOV	*14+,1		get v-table init ptr
	INCT	1		skip destructor
	MOV	*1+,0		get object size	
	BL	@MALLOC1		obtain memory (size in R0)
	JEQ	SK10		memory full
	MOV	6,*2		save into ptr
	BL	@INITAB		init v-table
	B	*14		return with same workspace (will come back at OONEW2)	
*
OONEW3	MOV	11,14		trick to return to caller with RTWP
	BL	@CLCTOR		constructor calling routine
* TODO: init nested objects
SK10	RTWP
*
*-------------------------------
* Init v-table
*-------------------------------
INITAB	
LP1	MOV	*1+,2		get offset in object data space
	JEQ	SK1		no more (offset 0 is SAVR9, never initialized)
	A	6,2		make offset an address
	MOV	*1+,0		get first data word
	JNE	SK7		0 is code for B @
	LI	0,>0460		this is B @	
	JMP	SK2
SK7	CI	0,>2000		is data word offset or address ?
	JHE	SK2		address
	A	6,0		make offset an address
SK2	MOV	0,*2+		copy first data word
	MOV	*1+,*2		copy second data word (always an address)
	JMP	LP1		next
*
*-------------------------------
* Init constructor parameters
*-------------------------------
INIPAR 	MOV	*4+,5		get ptr to constructor init list
	JEQ	SK1		no constructor or no parameters	
LP5	MOV	*5+,2		get ptr to param
	JEQ SK1		no more
	CI	2,>2000	check if it's a member
	JHE	SK24
	A	6,2		make offset an address
SK24	MOV	*5+,0		# of bytes to copy for this param
	JEQ	LP5		none (should never happen)
LP2	MOVB	*5+,*2+		copy 1 byte
	DEC	0		decount
	JH	LP2		next byte
	INC	5
	ANDI 5,>FFFE	even
	JMP	LP5		next param
*
*-------------------------------
* Call constructor
*-------------------------------
CLCTOR	MOV	*1+,@OOWR2+22 	put constructor address into R11
	JEQ	SK1		none
	MOV	6,@OOWR2+18 	put "this" pointer into R9
	LWPI	OOWR2		switch to dedicated workspace
	CI	11,>2000		address or offset ?
	JHE  SK11			address
	A	9,11			make offset an address
SK11	BL	*11		call constructor
	LWPI	OOWR1		back to our workspace
SK1	B	*11	
*
*-------------------------------
* DELETE command
* --------------
* Deletes an object from its pointer, calls destructor if any
*-------------------------------
*OODEL	CTE DATA	OOWR1,OODEL1	vectors for BLWP
*
OODEL1	MOV	*14+,6		get object ptr 
	MOV	*6,6		get object address (in data space)
	MOV	*14+,1		get init data ptr
	MOV	*1,@OOWR2+22	get destructor ptr into future R11
	JEQ	SK3		no destructor
	MOV	6,@OOWR2+18	get "this" pointer into future R9
	LWPI	OOWR2		switch to dedicated workspace
	CI	11,>2000		offset or address
	JHE	SK12			address
	A	9,11			make offset an address
SK12	BL	*11		call destructor
	LWPI	OOWR1		back to our workspace
SK3	BL	@FREE1		free memory (ptr in R6)
SK5	RTWP
*
*-------------------------------
* Calling RTOR
* ------------
* Calls copy constructor RTOR to safely copy an object into another
* BLWP @OORTOR
* DATA flags			>FsAd F: >8 = s is register, >4 = s is ptr, >2 = d is register, >1 = d is ptr  A: >8 = s array of ptrs, >4 = d is array of ptrs, >1 = array 	
* DATA source			unless register
* DATA dest				unless register
* DATA RTOR				routine to call
* DATA array_elements		only if array
* DATA array_size		only if array
*
* Registers used (if not array, preserve only R0, else preserve R0-R5).
* R0: number of objects
* R1:	source object
* R9: destination object
* R2: copy of source argument (in case ptr) 
* R3: copy of destination argument (in case ptr)
* R5: flags
* R4: object size
*-------------------------------
*OORTOR	CTE DATA	OOWR1,RTOR1		vectors for BLWP
*
RTOR1 MOV	*14+,5		get flags	
	JLT	SK17			test register flag (bit >8000)
	MOV	*14+,2			get data word (object or ptr)
	SRC	5,15			test ptr flag (bit >4000)
	JNC	SK18
	MOV	5,11			get indirection counter
	SLA	11,3			clear flags
	SRC 	11,12			right align
LP16	MOV	*2,2			source is ptr (not array): get object address
	DEC	11			more indirections (**label syntax)
	JNO	LP16			yes: next one
	JMP	SK18			no: done with source	
SK17	MOV	5,2				register
	ANDI	2,>0F00			isolate register number
	SRL	2,7			make it even
	A	13,2			add workspace
	MOV	*2,2			address of object
	SRC	5,15			skip ptr flag
SK18	SRC 	5,15				test destination flag (bit >2000)
	JLT	SK20				register
	MOV	*14+,3			get data word
	SRC	5,15			test ptr flag (bit >1000)
	JOC	SK19
	MOV	*3,3			dest is ptr (not array): get object address
	JMP 	SK19				
SK20	MOV	5,3				register
	ANDI	3,>003C			isolate register number
	SRL	3,1			make it even
	A	13,3			add workspace
	MOV	*3,3			address of object
	SRC	5,15			skip ptr flag
SK19	LI	0,>0001			number of repeats
	SRC	5,12			check if array (bit >0010)
	JNC	LP15			not an array
	MOV	*14+,0		# of array elements
	MOV	*14+,4		object size

LP15	MOV	3,9			prepare destination
	SRC  5,1			check if pointer array (bit >0020)
	JNC	SK21			object address
	MOV	5,11			get number of indirections (**label notation)
	SLA	11,2			clear flags
	SRC	11,12			right align
LP17	MOV	*9,9			get object address from current ptr
	DEC	11			next indirection
	JNO	LP17
SK21	MOV	2,1			prepare source
	SRC	5,1			check if pointer array (bit >0040)
	JNC	SK22			object address 
	MOV	*1,1			get object address from current ptr
SK22	MOV *14,11			get RTOR address
	CI	11,>2000			address or offset ?
	JHE	SK23			absolute address
	A	9,11			offset: make it an address
SK23	MOV	1,@OOWR2+2		pass source ptr into R1
	MOV	9,@OOWR2+18		pass this ptr into R9
	MOV	11,@OOWR2+22		pass RTOR address into R11
	LWPI	OOWR2		switch to dedicated workspace
	BL	*11			call RTOR
	LWPI	OOWR1		back to our workspace
	DEC	0			decrement counter
	JEQ	SK30			done

	SRC	5,14			dest is array of ptrs (bits >0020)
	JOC	SK31	
	A	4,3			dest is object address: add size
	JMP	SK32
SK31	INCT	3			next ptr in array
SK32	SRC	5,1			source is array of ptrs (bits >0040)
	JOC	SK28			source is ptr array
	A	4,2			source is object array or register: add size
	JMP	SK33
SK28	INCT	2			source is ptr array: next ptr
SK33	SRC	5,13			restore flags (after testing bit >0010)
	JMP	LP15

SK30	INCT 14			skip RTOR address
	RTWP
*
* Heap management
* ===============
* The heap is a list of memory chunks, free or used, each starting with a size word (that includes itself)
* with flag >8000 if chunk is in use. Lists ends with size word >0000.

*-------------------------------
* MALLOC command
* --------------
* Allocates memory on the heap. Requested size in R0. Returns pointer in R6. JEQ if error
* Fuses free chunks until if finds one that can accomodate requested size.
*-------------------------------
*MALLOC	CTE DATA	OOWR1,MALLOC2	vectors for BLWP

MALLOC2	ANDI	15,>E000		clear Eq flag to return with no error
	MOV		*13,0			get size
	JNE		SK14			safety check
	BL		@MALLOC1		allocate memory
	JEQ		SK14			no more
	INCT	6				skip size word
	MOV		6,@2(13)		pass to R1
	RTWP
			
SK14	CLR	@2(13)				R1 will contain NULL
	ORI	15,>2000			set Eq flag to indicate error
	RTWP


MALLOC1	MOV	3,7		start of stack
	AI	0,>0003		add room for ptr
	ANDI	0,>FFFE		even

LP9	MOV	7,6		next slot
LP6	MOV     *6,*6		check slot		
	JLT	LP8		used
	JGT	SK6		free
	B	*11		no more: memory full

LP8	MOV	*6,7		used slot: get size
	ANDI	7,>7FFF		remove flag
	A	7,6		point at next slot
	JMP	LP6		keep looking

LP7	A	*7,*6		merge free slots	
SK6	MOV	6,7		current free slot
	A	*6,7		point to next slot
	MOV	*7,*7		test it
	JGT	LP7		free

	C	*6,0		free slot big enough ?
	JL	LP9		no: keep looking

	MOV	*6,7		ok: get slot size
	MOV	0,*6		new size of reserved slot
	SOCB	@H80,*6		set flag
	S	0,7		free space left
	JEQ	SK8		no more: done
	A	6,0		point to end of it
	MOV	7,*0		create new free slot
SK8	MOV	11,11		reset Eq flag
SK9	B	*11
*
*-------------------------------
* FREE command
* ------------
* Releases memory. Pointer in R6
* Fuses freed chunk with any subsequent free chunk(s)
* --------------------
*FREE	CTE DATA	OOWR1,FREE2	vectors for BLWP

FREE2	ANDI	15,>E000		clear Eq flag to return with no error
	MOV	@2(13),6	get pointer
	DECT	6	back to slot size
	C	6,3
	JL	SK14	below stack: error
	MOV	3,1		get stack base
LP12	C	1,6		slot found ?
	JEQ	SK15	yes
	JH	SK14	passed
	MOV	*1,0	no yet: get slot size
	JEQ	SK14	no more: error
	ANDI 0,>7FFE remove busy flag
	A	0,1		next slot
	JMP	LP12

SK15 BL	@FREE1	free space	
	RTWP

FREE1	SZCB	@H80,*6		remove flag	
LP10	MOV	6,7
	A	*6,7		point at next slot
	MOV	*7,*7		test it
	JLT	SK9		used
	JEQ	SK9		end of list
	A	*7,*6		merge free slots
	JMP	LP10		check again

H80	CTE DATA >8000
SKIPALL
	ENDN