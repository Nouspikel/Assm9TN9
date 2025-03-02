class CLabel;				// forward declaration needed by CType
class CCalltype;			// forward declaration needed by CLabel
class CClass;				// forward declaration needed by CLabel

class CValue
{
public:
	int	Value;				// the value itself
	int Flags;				// associated characteristics (segment, reloc, REF, etc)
	CLabel* pLabel;			// in case the value comes from a label

	CValue();				// default constructor
};

class CChain
{
public:
	int Length(int i=0);
	void Remove(STR Name, CChain** ppParent, int Purge=0, int Nb=0);
	CChain();									// default constructor
	CChain(CChain* pLab);						// copy constructor
	CChain(CLabel* pLab, CChain* pNxt=NULL, int optional=0);	// constructor adding label to chain
	CChain(char* name, CChain* pNxt=NULL, int optional=0);		// constructor adding string to chain
	void Purge(int what);						// empty payload
	~CChain();									// destructor
	CChain* Add(CLabel* pLab, int where, int optional=0);		// add label to chain
	static CChain* Add(CLabel* pLab, CChain* Ptr, int where, int optional=0);	// static version, add label to chain
	CChain* Add(char* name, int where, int optional=0);			// add string to chain
	static CChain* Add(char* name, CChain* Ptr, int where, int optional=0);		// static version, add name to chain
	CChain* AddChain();							// add parallel chain (chain of chains)
	static CChain* AddChain(CChain* Ptr);				// static version, add parallel chain
	CLabel* Find(STR name);						// find label or string by name
	static CLabel* Find(STR name, CChain* Ptr);	// static version, find label or string by name

	CChain *m_pNext;		// next link
	CLabel *m_pLabel;		// payload: label ptr
	char* m_Name;			// payload: string ptr
	CChain* m_pChain;		// payload: chain ptr (chain of chains)
	int	m_Option;			// payload: optional value
};

class CSegment
{
public:
	int m_OldByte;
	STR m_Name;				// segment name
	int m_Size;				// size in bytes
	int m_PC;				// current offset
	int m_Flags;			// segment type: code vs data, ROMable, etc
	int m_Number;			// internal number for output file
	CSegment* m_pDataseg;	// associated data segment (for code segments)
	CChain m_Objects;		// list of objects to initialize

	CSegment();				// default constructor
	CSegment(STR name);		// constructuor with name
	CSegment(STR name, int flags);	// constructor with name and flags
	CSegment(STR name, int flags, int number);	// constructor with name, flags and segment number
};


class CType
{
public:
	STR m_Name;				// type name
	int m_Size;				// size in bytes (0 = variable)
	int m_Align;			// aligments (1,2,4...)
	int m_Compat;			// compatibility flags
	int m_Demand;			// flags that must be set for type matching
	int m_Forbid;			// flags not accepted for type matching
	int m_Allow;			// flags accepted for type matching (warning if mismatch)
	int m_Dimensions;		// for arrays: number of dimensions
	short m_Dim[4];			// for arrays: number of elements in each dimensions
	int m_Min;				// minimum value (for enum)
	int m_Max;				// maximum value
	int m_Step;				// step value
	CChain* m_pMembers;		// for classes, structures and unions: list of member variables

	CType();				// default constuctor
	CType(STR name);
	CType(STR name, int size, int align, int compat=0, int demand=0, int forbid=0, int allow=0);
	~CType();				// destructor
	CType* Create(CType* pSource);	// copy from another type
	int Validate(int val);	// check if value is valid for this type
	int Compat(CType* pType);	// check if type is compatible with another
	int Compat(int LabFlags, int LabSize=0, int Ignore=0);	// check if type is compatible with  label flags
};

class CLabel
{
public:
	void Copy(CLabel* pLab);
	int Compat(CLabel* pLab, int checksize=1);	// check type compatibility
	STR m_Name;				// label name
	int m_Value;			// value
	CType* m_pType;			// ptr to type
	CSegment* m_pSegment;	// segment it belongs to
	int m_Flags;			// array, structure, union,...
	int m_Size;				// total size
	short m_Dim[4];			// dimensions	
	CChain* m_pMembers;		// for classes, structures and unions: list of member variables
	CCalltype* m_pCalltype;	// calling type (for PROCs)
	CClass* m_pClass;		// class (for objects)

	CLabel();				// default constructor
	CLabel(STR name, CType* pType, CSegment* pSegment=NULL); // constructor with name, type and segment
	CLabel(STR name, CClass* pClass, CSegment* pSegment=NULL); // constructor with name, class and segment
	CLabel(STR name, int value, CSegment* pSegment=NULL, CType* pType=NULL, CClass* pClass=NULL);	// contructutor with name, value, segment and type
	virtual ~CLabel();		// destructor
	void Create(STR name, CType* pType, int size, int flags, CSegment* pSegment=NULL);
};


class CProc : public CLabel
{
public:
	CProc(STR name, int type, CSegment* pSegment);
	int	m_Uses;				// writable registers
	int	m_NestedUse;		// include registers used by nested calls
	CChain* m_pParams;		// parameter list
	CLabel* m_pRetval;		// return value
	CValue m_Wregs;			// workspace (for BLWP procs)
	CSegment* m_pCodeSeg;	// segment where code is (for member procs)
	int m_Address;			// code address (for member procs)
	int m_Offset;			// offset in object data space (for member procs)
};


class CClass: public CLabel
{
public:
	CClass* FindInnerclass(STR classname);
	int IsFriend(STR name);
	CClass* FindBaseclass(STR classname);
	CLabel* FindMember(STR name, int which=1);
	CClass(STR name);
	CClass();

	CClass *m_pBaseClass;	// base class ptr
//	int m_Heritance;		// type of inheritance
	CChain* m_pImplements;	// list of implemented interfaces
	CChain* m_pFriends;		// list of friend functions
	CChain* m_pMemberProcs;	// list of member procs
	CChain m_Objects;		// list of objects to initialize
	int	m_IniClass;			// PC address of v-tab init data
	int m_MaxSize;
};


