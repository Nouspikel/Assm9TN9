////////////////////////////////////////////////////////////////////////////////////////////
// Header file for the Symbols class
// ---------------------------------
// This class regroups most symbols use throughout the program: labels, datatypes, segments, etc.
// It's mainly used to pack everything into a single global object
///////////////////////////////////////////////////////////////////////////////////////////
class CSymbols
{
public:
	int CurFlags;
	CClass* FindClass(STR Name, STR Innerclass=NULL);
	int Pass;				// pass number
	int SegNb;				// next segment number
	int m_LastAnon;			// last anonymous label so far
	int isLocal;			// flag: local to segment or global
    CSTRtree Aliases;		// list of aliases
    CSTRtree Macros;		// list of macros
    CSTRtree Labels;		// list of labels
    CSTRtree Types;			// list of types
    CSTRtree Segments;		// list of segments
    CSTRtree Calltypes;		// list of calling types
	CSTRtree Classes;		// list of classes
	CSTRtree Strings;		// list of string variables
	CSourcefile* pSource;	// source file
	int SourceNb;			// source file number
    CSegment* pCurSeg;		// current segment
    CProc* pCurProc;		// current procedure
	CClass* pCurClass;		// current class
	CMacro* pCurMacro;		// current macro
	CType* pCurTypedef;		// current typedef
	STR	CurNamespace;		// current namespace
	CChain* pUsing;			// chain of namespaces being used
	STR CurLine;			// buffer for current line
    CSegment* pPSEG;		// $PSEG segment
	int m_Initialized;		// init flag: 0= not yet, 1= done, -1=never
	CLabel* m_pAssm;		// A$$M label
    CSymbols();
	~CSymbols();
    void Init();
	void IsInit();
	void SetPass(int pass);
	STR NextAnonym();
	STR PrevAnonym();
	CLabel* FindLabel(STR Name, int Scope=0, CClass* pClass=NULL, CAVLnode** ppNode=NULL);
	CLabel* FindMember(STR member, STR classname, STR procname=NULL, int flags=LF_PUBLIC);
	STR ScopeLabel(STR name, int what=0x07, int invar=0);
	void FixRef();
	static void ResetPC(CAVLnode* pNode, int i);
 	static void ResetMacro(CAVLnode* pNode, int i);
	static void DeleteLabel(CAVLnode* pNode, int i);
    static void DeleteType(CAVLnode* pNode, int i);
    static void DeleteSegment(CAVLnode* pNode, int i);
    static void DeleteString(CAVLnode* pNode, int i);
	static void ResetCalltype(CAVLnode* pNode, int i);
	static void ResetClass(CAVLnode* pNode, int i);
protected:
		CLabel*	m_pLastRef;	// last ref

		STR _strcata(const STR str1, const STR str2, int del=0);
		STR _strndup(const char* str, int n);
		STR _strclip(const char* str, const char* end);

private:
	CLabel* SearchNamespace(STR nspace, STR s1, STR s2, STR s3, STR s4, STR Name, int Scope, CClass* pClass, CAVLnode** ppNode=NULL);
    };