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

* Procedures called with BLWP
* ---------------------------
OOINIT	CTE DATA	OOWR1,INIOO1
OOEND	CTE DATA	OOWR1,ENDOO1
OONEW	CTE DATA	OOWR1,OONEW1
OONEW2	B	@OONEW3	
OODEL	CTE DATA	OOWR1,OODEL1
OORTOR	CTE DATA	OOWR1,RTOR1	
OOMALLOC	CTE DATA	OOWR1,MALLOC2
OOFREE	CTE DATA	OOWR1,FREE2	
OODEFRAG	CTE DATA	OOWR1,DEFRAG1

		IF	{'OOEXTRA' =@ A$$M.$_SYMBOLS_}
OOCURATE CTE DATA	OOWR1,CURATE1
OOREHEAP CTE DATA	OOWR1,REHEAP1
		ENDIF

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
	MOV	1,1
	JEQ	LP11	no init data
	MOV	6,@OOWR2+18	pass "this" pointer into future R9
	MOV	*1,@OOWR2+22	pass destructor address into R11
	JEQ	LP11		no desctructor for this object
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
* Creates a new "soft" object on the heap, initializes it
*-------------------------------
*OONEW	CTE DATA	OOWR1,OONEW1	vectors for BLWP

OONEW1	MOV	*14+,1		get pointer address
	CLR	*1			set as NULL, in case it fails
	MOV	*14+,2		get v-table init ptr
	INCT	2		skip destructor
	MOV	*2+,0		get object size	
	BL	@MALLOC1		obtain memory (size in R0)
	JEQ	SK10		memory full
	INCT 6			skip link to next slot
	MOV	1,*6+		save ptr address at top of slot, before object	
	MOV	6,*1		save object address into ptr
	MOV	2,1			for later
	BL	@INITAB		init v-table
	B	*14		return with same workspace (will come back at OONEW2)	
*
OONEW3	MOV	11,14		trick to return to caller with RTWP
	BL	@CLCTOR		constructor calling routine
* 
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
SK3	MOV	@-2(6),11	get pointer address (was saved on heap above object)
	JEQ	SK40		none (should never happen if created with NEW)
	CLR	*11			set the pointer as NULL
SK40 AI 6,-4		point to slot link
	BL	@FREE1		free memory (slot address in R6, clears pointer if any saved)
SK5	RTWP
*
*-------------------------------
* Calling RTOR
* ------------
* Calls copy constructor RTOR to safely copy an object into another
* BLWP @OORTOR
* DATA flags			>FsAd F: >8 = s is register, >4 = s is ptr, >2 = d is register, >1 = d is ptr  A: >8 = s array of ptrs, >4 = d is array of ptrs, >2 = parent class, >1 = array 	
* DATA source			unless register
* DATA dest				unless register
* DATA array_elements		only if array
* DATA array_size		only if array
* DATA inheritance		only if not same class
* DATA RTOR				routine to call
*
* Registers used (if not array, preserve only R0, else preserve R0-R5).
* R0: number of objects
* R1:	source object
* R9: destination object
* R2: copy of source argument (in case ptr) 
* R3: copy of destination argument (in case ptr)
* R4: object size
* R5: flags
* R6: parenting level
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
	SRC  5,1			check if pointer array (bit >0040)
	JNC	SK21			object address
	MOV	5,11			get number of indirections (**label notation)
	SLA	11,2			clear flags
	SRC	11,12			right align
LP17	MOV	*9,9			get object address from current ptr
	DEC	11			next indirection
	JNO	LP17
SK21	MOV	2,1			prepare source
	SRC	5,1			check if pointer array (bit >0080)
	JNC	SK22			object address 
	MOV	*1,1			get object address from current ptr
SK22	CLR 6			0 means same class
	SRC	5,13			test inheritance (bit >0020)
	JNC	SK72			same class		
	MOV	*14+,6
SK72	MOV *14,11			get RTOR address
	CI	11,>2000			address or offset ?
	JHE	SK23			absolute address
	A	9,11			offset: make it an address
SK23	MOV	6,@OOWR2	pass inheritance level into R0
	MOV	1,@OOWR2+2		pass source ptr into R1
	MOV	9,@OOWR2+18		pass this ptr into R9
	MOV	11,@OOWR2+22		pass RTOR address into R11
	LWPI	OOWR2		switch to dedicated workspace
	BL	*11			call RTOR
	LWPI	OOWR1		back to our workspace
	DEC	0			decrement counter
	JEQ	SK30			done

	SRC	5,1			dest is array of ptrs (bits >0040)
	JOC	SK31	
	A	4,3			dest is object address: add size
	JMP	SK32
SK31	INCT	3			next ptr in array
SK32	SRC	5,1			source is array of ptrs (bits >0080)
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
* The heap is a list of memory slots, free or used, each starting with a size word (that includes itself)
* Flag >8000 is set if slot is in use. the list ends with size word >0000.
* The next word in a slot is the address of its pointer (so it can be updated). The pointer points at the 3rd word in the slot.

*-------------------------------
* MALLOC command
* --------------
* Allocates memory on the heap. Requested size in R0, pointer address in R1 (unless 0). 
* Fuses free chunks until if finds one that can accomodate requested size.
* MALLOC1 returns slot address in R6. JEQ if error
* OOMALLOC puts slot address into caller's R1 or *R1 (pointer).
*-------------------------------
*MALLOC	CTE DATA	OOWR1,MALLOC2	vectors for BLWP

MALLOC2	ANDI	15,>E000		clear Eq flag to return with no error
	MOV		*13,0			get size
	JEQ		SK14			safety check
	BL		@MALLOC1		allocate memory
	JEQ		SK14			no more
	INCT	6				skip size word
	MOV		@2(13),*6+		save pointer address on heap (or zero)
SK36 MOV		@2(13),7		get ptr address from R1
	JNE		SK34			>0000 means not pointer provided
	MOV		6,@2(13)		put address into R1
	JMP		SK35
SK34 MOV		6,*7			put address into pointer, i.e. *R1
SK35 RTWP
			
SK14	CLR	6				pointer will contain NULL
	ORI	15,>2000			set Eq flag to indicate error
	JMP	SK36


MALLOC1	MOV	3,7		start of stack
	AI	0,>0005		add room for link and pointer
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
* Releases memory. Pointer address in R1. If >0000, then slot address in R0
* Fuses freed chunk with any subsequent free chunk(s). Clears pointer if any.
* --------------------
*FREE	CTE DATA	OOWR1,FREE2	vectors for BLWP

FREE2	ANDI	15,>E000		clear Eq flag to return with no error
	MOV	@2(13),6	get pointer address from R1
	JEQ	SK37	none
	MOV	*6,6	get slot address from pointer (i.e. *R1)
	JMP	SK38
SK37 MOV	*13,6	get slot address from R0 (if R1 is zero)
SK38 AI	6,-4	back to link (slot size)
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

SK15 MOV @2(13),1	get pointer address
	JEQ	SK39	none was provided
	CLR	*1		set the pointer as NULL
SK39 BL	@FREE1	free space	
SK43 RTWP

FREE1	SZCB	@H80,*6		remove flag	
LP10	MOV	6,7
	A	*6,7		point at next slot
	MOV	*7,*7		test it
	JLT	SK9		used
	JEQ	SK9		end of list
	A	*7,*6		merge free slots
	JMP	LP10		check again

H80	CTE DATA >8000

*-------------------------------
* DEFRAG command
* --------------
* Merges all used slots at bottom of heap, updates pointers
*-------------------------------
*DEFRAG	CTE DATA	OOWR1,DEFRAG1	vectors for BLWP
*
DEFRAG1 ANDI 15,>E000	clear Eq flag to return with no error
		MOV	3,7			start of heap
LP19	MOV	*7,0		find first free slot
		JEQ	SK43		end of heap reached
		JGT	SK44		free slot found
		ANDI 0,>7FFF	remove flag
		A	0,7			next slot
		JMP	LP19
SK44	MOV	7,6			now find next used slot
		SETO	2		trick not to check size
		BL	@LP21		shift loop
		MOV	6,*7	
		S	7,*7		size of last fee slot
		JMP	SK43	

LP21	MOV	*6,0		get slot size
		JEQ	SK52		no more, done
		JLT	SK41		used slot found
		A	0,6			skip free slot
		JOC	SK56		bad link
		JMP	LP21

SK41	MOV	@2(6),1		get ptr address
		JEQ	SK42		none
		S	6,*1
		A	7,*1		update ptr
SK42	ANDI 0,>7FFF	remove flag
		S	0,2
		JNC	SK52		too big
LP20	MOV	*6+,*7+		move used slot into free space
		DECT 0
		JNE	LP20
		JMP	LP21		check next slot
SK52	B	*11

SK56	ORI	15,>1000		set Carry bit to signal bad link
SK55	ORI	15,>2000		set Eq bit to signal error
		NEG	2				missing memory
		MOV	2,*13			place it in caller's R0
		RTWP	

		IF	{'OOEXTRA' =@ A$$M.$_SYMBOLS_}

*------------------------------
* REHEAP command
* --------------
* Various heap operations. 
* CTE DATA word with several command flags:
* >0001: use heap in R1 from now on
* >0002: create/reset heap in R1 (0 = current), new size in R0
* >0004: resize heap in R1 (0 = current), new size in R0
* >0008: move current heap to address in R1, size in R0
* >0010: return current heap into R1
* >4000: get heap to move from R2
* >800x: get command word from register Rx
* If error JEQ, extra memory needed into R0, JOC if bad chain of slots.
*-------------------------------
*REHEAP	CTE DATA	OOWR1,REHEAP1	vectors for BLWP

REHEAP1 ANDI 15,>E000		clear Eq flag to return with no error
		MOV	*14+,0			get command word
		JGT	SK71
		JEQ	SK71
		SLA	0,8				remove >8000 "get command from Rx" flag 
		SRL	0,7				multiply by 2
		A	13,0			add caller's workspace
		MOV	*0,0			get command word from caller's reg
SK71	MOV	3,6				get current heap
		MOV	@2(13),7		get new heap from caller's R1
		JNE	SK57
		MOV	3,7				if zero, use current heap

SK57	COC	@H0001,0		check "change heap" flag
		JNE	SK50			don't change
		MOV	7,3				assign new default heap
SK50	MOV	*13,2			get new size from caller's R0
		JEQ	SK45			can't do anything else if size is zero

		COC	@H0002,0		check "create heap" flag
		JNE	SK73			don't create			
		MOV	7,11			target heap
		MOV	2,*11			put size word at top of heap
		A	2,11			point to end
		CLR	*11				install endmark

SK73	COC	@H0004,0		check "resize heap" flag
		JNE	SK74			don't resize
		MOV	7,4				target heap
		JMP	SK75
LP24	A	11,4			so far so good, next slot
		JOC	SK56			bad link
SK75	MOV	4,1				remember this slot
		MOV	*4,11			get slot size
		JEQ	SK76			done
		ANDI 11,>7FFF		remove flag
		S	11,2			decount its size
		JGT	LP24			room enough
LP25	MOV	*4,11			too small: make sure all remaining slots are free
		JEQ	SK77			done
		JLT	SK55			used: error
		A	11,4			next slot
		JOC	SK56			bad link
		JMP	LP25			check next slot	
SK77	A	*1,2			remaining allocated size if too small	
SK76	MOV	2,*1			set size of last slot
		A	2,1				point at end
		CLR	*1				set endmark
				
SK74	COC	@H0008,0		check "move heap" flag
		JNE	SK59			don't move: done
		COC	@H4000,0		check "get source from R2" flag
		JNE	SK58			use current heap
		MOV	@4(13),6		get source from caller's R2	
		JEQ	SK59			sanity check		
SK58	BL	@LP21			copy loop
		MOV	*6,11			check if we're on endmark
		JNE	SK55			no: memory full
		MOV	2,*7			remaining free space
		A	2,7				point at it
		CLR	*7				set endmark

SK59	COC	@H0010,0		check "return current heap" flag
		JNE	SK45
		MOV	6,@2(13)		place current heap (prior to change) into R1
SK45	RTWP


*-------------------------------
* CURATE command
* --------------
* Curates memory slots. 
* CTE DATA word with several command flags:
* >0001: free slots that have no associated pointer
* >0002: free slots with a NULL pointer
* >0004: free slots with an illegal pointer (not pointing at the slot)
* >0008: free slots with normal pointer
* >0010: fix slots that have no associated pointer (place it into *R1+)
* >0020: fix NULL pointers
* >0040: fix illegal pointers
* >0080: set freed pointers as NULL
* >0100: count slots that have no associated pointer
* >0200: count slots with a NULL pointer
* >0400: count slots with an illegal pointer
* >0800: count slots with normal pointer
* >1000: count free slots 
* >2000: count only largest slot
* >4000: get heap address from R0
* >800x: get command word from register Rx
* Returns counted memory into R0, counted slots into R2
*-------------------------------
*CURATE	CTE DATA	OOWR1,CURATE1	vectors for BLWP
*
CURATE1 ANDI 15,>E000	clear Eq flag to return with no error
		MOV	*14+,0		get action flags
		JGT	SK51
		JEQ	SK51
		SLA	0,8			remove >8000 "get command from Rx" flag 
		SRL	0,7			multiply by 2
		A	13,0		add caller's workspace
		MOV	*0,0		get command flags from caller's reg
SK51	MOV	3,6			start of current heap
		COC	@H4000,0	check "heap in R0" flag	
		JNE	SK70
		MOV	*13,6		get heap from caller's R0
SK70	CLR	*13			reset memory counter (R0)
		CLR	@4(13)		reset slot counter (R2)
		CLR	2			in case of an error (carry bit)
		JMP	SK54

SK68	A	6,7			free slot
		JMP	SK78
LP26	A	11,7		next slot
		JOC	SK55
SK78	MOV	*7,11		is next one free ?
		JGT	LP26		yes: merge with current
		S	6,7			total size of adjacent free slots
		MOV	7,*6		patch it
		COC @H1000,0	check "count" flag for free slots
		JNE	LP22		don't count
LP23	INC	@4(13)		count slot
		COC	@H2000,0	check "count largest" flag
		JNE	SK60		no, count all
		C	7,*13		is it larger than current ?
		JNE	LP22		no
		CLR	*13			trick: add to zero
SK60	A	7,*13		count its memory
LP22	A	7,6			next slot
		JOC	SK55		error
SK54	MOV	6,11		coin start of memory chunk
		C	*11+,*11+	increment by 4 to point at memory chunk
		MOV	*6,7		get link
		JEQ	SK45		done
		JGT	SK68		free slot
		ANDI 7,>7FFF	remove flag

		MOV	@2(6),1		check for slot with no pointers
		JNE	SK46		there is a pointer
SK61	COC	@H0001,0	test "free" flag
		JNE SK62		not set: keep slot used
		SZCB @H80,*6	set: free this slot
SK62	COC	@H0010,0	check "fix" flag
		JNE	SK69
		MOV	@2(13),1	get ptr from caller's R1
		JEQ	SK69		ignore
		MOV	1,@2(6)		save pointer address into slot
		MOV	11,*1+		save memory address into ptr
		MOV	1,@2(13)	update caller's R1
SK69	COC @H0100,0	test "count" flag	
		JNE LP22		do not count slot
		JMP	LP23		count it
			
SK46	MOV	*1,*1		check for null pointer
		JNE	SK47		it's not null
		COC	@H0002,0	check "free" flag				
		JNE	SK63		
		SZCB @H80,*6	free this slot
SK63	COC	@H0020,0	check "fix" flag
		JNE	SK53
		MOV	11,*1		save memory address into ptr 
SK53	COC @H0200,0	test "count" flag	
		JNE LP22		do not count slot
		JMP	LP23		count it

SK47	C	*1,11		check for bad pointers
		JEQ	SK49		pointer ok, pointing at memory chunk
		COC	@H0004,0	check "free" flag
		JNE	SK65		keep this slot used
		SZCB @H80,*6	free this slot
SK64	COC	@H0080,0	check "clear pointers" flag
		JNE	SK65
		CLR	*1			set pointer to NULL
SK65	COC	@H0040,0	check "fix" flag
		JNE	SK66
		MOV	11,*1		save memory address into ptr 
SK66	COC @H0400,0	test "count" flag	
		JNE LP22		do not count slot
		JMP	LP23		count it

SK49	COC	@H0008,0	normal pointer, check "free" flag
		JNE SK67		use this slot
		SZCB @H80,*6	free this slot
		COC	@H0080,0	check "clear pointers" flag
		JNE	SK67
		CLR	*1			set pointer to NULL
SK67	COC @H0800,0	test "count" flag	
		JNE LP22		do not count slot
		JMP	LP23		count it
	
H0001	CTE	DATA >0001		
H0002	CTE	DATA >0002		
H0004	CTE	DATA >0004		
H0008	CTE	DATA >0008		
H0010	CTE	DATA >0010		
H0020	CTE	DATA >0020		
H0040	CTE	DATA >0040		
H0080	CTE	DATA >0080		
H0100	CTE	DATA >0100		
H0200	CTE	DATA >0200		
H0400	CTE	DATA >0400		
H0800	CTE	DATA >0800		
H1000	CTE	DATA >1000	
H2000	CTE	DATA >2000	
H4000	CTE DATA >4000	

		ENDIF

SKIPALL
	ENDN