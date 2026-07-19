////////////////////////////////////////////////////////////////////////////////////////////
// Header file for the CEngine class
// -----------------------------------------
// This class handles assembler commands
//
///////////////////////////////////////////////////////////////////////////////////////////
class CEngine: public CParser
{
public:
	int m_Initialized;
	void IsInit(STR* pLine);
	void EvenOut(int val, int indef=0);
	int GenerateMove(int command, STR* pLine, CMacro* pMacro, CLabel* pLabel, int stacksize, int* pFlags=NULL, int* pImmed=NULL);	// generate macro code to access variables
	int ParseParams(STR* pLine, CProc* pProc);
	CEngine();												// constructor
	~CEngine();												// destructor
	void Init();											// finishes initialisation
	void Reset();											// reset macro invocation counters (for next pass)
	int Parse(CMacro *pMacro, STR filename);				// main parsing routine
	int Command(STR label, STR cmd, PTR value, STR* pLine);	// command dispatcher
	CLabel* DataLabel(STR Name, CType* pType, CClass* pClass=NULL);				// create data label
	CLabel* CodeLabel(STR Name, CType* pType=NULL, CClass* pClass=NULL);		// create code label
	int ParseCall(STR* pLine, STR macroname);				// parse a proc call
	int DeclareData(STR label, STR opcode,PTR payload, STR* pLine);		// data declaration inline
	int DeclareArray(CLabel* pLabel, STR* pLine);
	int DeclareObject(STR label, CClass* pClass,STR* pLine);	// object inline declaration
	int InitData(CType* pType, int grain, STR* pLine, int inarray=0, int isptr=0, CClass* pClass=NULL, int maxsize=0);		// data initialization on declaration line
	int InitArray(STR* pLine, CLabel* pLabel, int ofwhat);	// array initialization on declaration line
	int InitObject(CClass* pClass, STR* pLine, CLabel* pLabel, int arraysize=-1);		// object initialization on declaration line
//	CValue ResolveName(STR* pLine, int digits=4);			// resolve label name (override CParser)
	static void ListObjects(CAVLnode* pNode, int i);				// generate object intialization list

	int m_InCalldef;										// flag: inside a calltype def
	int m_Depth;											// nesting level for macros/source file
	int m_Recursivity;										// maximum nesting level for macros
	int m_MaxLoops;											// maximum number of repeats for conditional loops
	int m_CmdFlags;											// flags for data declaration (VAR, CTE, etc.)

	int Alias(STR label, STR cmd, STR* pLine);				// various commands
	int Align(STR label, STR cmd, STR* pLine);
	int Allow(STR label, STR cmd, STR* pLine);
	int Aorg(STR label, STR cmd, STR* pLine);
	int CallDef(STR label, STR keyword, STR* pLine);
	int Class(STR label, STR cmd, STR* pLine);
	int Clone(STR label, STR cmd, STR* pLine);
	int Compat(STR label, STR cmd, STR* pLine);
	int Def(STR label, STR cmd, STR* pLine);	
	int DeleteObject(STR label, STR cmd, STR* pLine);	
	int Demand(STR label, STR cmd, STR* pLine);
	int EndBlock(STR label, STR cmd, STR* pLine);
	int EndClass(STR label, STR cmd, STR* pLine);
	int EndNamespace(STR label, STR cmd, STR* pLine);
	int EndProc(STR label, STR cmd, STR* pLine);
	int EndType(STR label, STR cmd, STR* pLine);
	int Enum(STR label, STR cmd, STR* pLine);
	int Equate(STR label, STR cmd, STR* pLine);
	int Equatxt(STR label, STR cmd, STR* pLine);
	int Error(STR label, STR cmd, STR* pLine);
	int Even(STR label, STR cmd, STR* pLine);
	int Forbid(STR label, STR cmd, STR* pLine);
	int Forward(STR label, STR cmd, STR* pLine);
	int Friend(STR label, STR cmd, STR* pLine);
	int Ifs(STR label, STR keyword, STR* pLine);
	int Implements(STR label, STR cmd, STR* pLine);
	int Include(STR label, STR cmd, STR* pLine);
	int Macro(STR label, STR cmd, STR* pLine);
	int Move(STR label, STR cmd, STR* pLine);
	int Namespace(STR label, STR cmd, STR* pLine);
	int NewObject(STR label, STR cmd, STR* pLine);
	int NoCommand(STR label, STR cmd, STR* pLine);
	int Params(STR label, STR cmd, STR* pLine);
	int Pragma(STR label, STR cmd, STR* pLine);
	int Proc(STR label, STR cmd, STR* pLine);
	int PutRetval(STR label, STR cmd, STR* pLine);
	int Ref(STR label, STR cmd, STR* pLine);
	int Retval(STR label, STR cmd, STR* pLine);
	int Rorg(STR label, STR cmd, STR* pLine);
	int Rotate(STR label, STR cmd, STR* pLine);
	int SegEnd(STR label, STR cmd, STR* pLine);
	int Segment(STR label, STR cmd, STR* pLine);
	int SetPar(STR label, STR cmd, STR* pLine);
	int Size(STR label, STR cmd, STR* pLine);
	int Struct(STR label, STR cmd, STR* pLine);
	int Typdef(STR label, STR cmd, STR* pLine);
	int Uses(STR label, STR keyword, STR* pLine);
	int Using(STR label, STR keyword, STR* pLine);
	int Valid(STR label, STR cmd, STR* pLine);
	int VarCte(STR label, STR cmd, STR* pLine);

	int SetLabel(STR* pLine);

//	CLabel* FindLabel(STR Name, STR Context);				// find a label within a scope
//	STR ScopeLabel(STR Name, int macronumber);				// generate label name with scope (proc and macro)

protected:
	int m_BlockComment;
	CSTRtree m_Commands;									// tree of valid commands (most) and ptr
	CMacro* m_pMacrobody;									// used when expanding a macro
	CLabel* m_pLabel;										// used within structure or union (not as typedef)
	CCalltype* m_pCalltype;									// used within a calling type definition
	int m_TypeType;											// subsection type (typedef, structure, union)
	int m_CurrFlags;										// flags to be used within typedef
	int m_MacroNumber;										// unique identifier for each macro expansion (for labels)
	int m_AnonymousNb;										// unique identifier for each occurence of the $$ anonymous label
	int m_InMacro;											// flag: inside macro body
	int m_InLoop;											// type of loop (1:repeat, 2:while, 3:for)
	int m_NestedLoops;										// loop nesting level
	int	m_NbLoops;											// loop number
	CMacro m_PassParams;									// special macro for parameter passing
	CMacro m_GetRetval;										// special macro to get return value (in caller)
	CMacro m_PutRetval;										// special macro to set return value (in epilog)
	CMacro m_ImmedData;										// special macro for immediate parameters
	CMacro m_NewDel;										// special macro for new and delete commands (on objects)
	CType* m_pTypeEquate;									// frequently used type
	CType* m_pTypeCodelabel;
private:
	CChain* m_pCallerChain;									// chain of calling macro names, stored as labels
};
