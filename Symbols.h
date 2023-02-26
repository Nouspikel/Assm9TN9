////////////////////////////////////////////////////////////////////////////////////////////
// Header file for the Symbols class
// ---------------------------------
// This class regroups most symbols use throughout the program: labels, datatypes, segments, etc.
// It's mainly used to pack everything into a single global object
///////////////////////////////////////////////////////////////////////////////////////////
class CSymbols
{
public:
	int Pass;
	void SetPass(int pass);
	STR NextAnonym();
	STR PrevAnonym();
	int SegNb;
	int m_LastAnon;
	CMacro* pCurMacro;
	CLabel* FindLabel(STR Name, int Scope=0);
	STR ScopeLabel(STR name);
	void FixRef();
    CSTRtree Aliases;
    CSTRtree Macros;
    CSTRtree Labels;
    CSTRtree Types;
    CSTRtree Segments;

	CSourcefile* pSource;
    CSegment* pCurSeg;
    CProc* pCurProc;
	CClass* pCurClass;
	STR CurLine;

    CSymbols();
	~CSymbols();
    void Init();
	static void ResetPC(CAVLnode* pNode, int i);
 	static void ResetMacro(CAVLnode* pNode, int i);
	static void DeleteLabel(CAVLnode* pNode, int i);
    static void DeleteType(CAVLnode* pNode, int i);
    static void DeleteSegment(CAVLnode* pNode, int i);
protected:
		STR _strcata(const STR str1, const STR str2);
		CLabel*	m_pLastRef;
    };