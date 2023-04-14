////////////////////////////////////////////////////////////////////////////////////////////
// Header file for the CEngine class
// -----------------------------------------
// This class handles assembler commands
//
///////////////////////////////////////////////////////////////////////////////////////////
class CEngine: public CParser
{
public:
	CLabel* DataLabel(STR Name, CType* pType);
	CLabel* CodeLabel(STR Name, CType* pType);
	int ParseCall(STR* pLine, STR macroname);
	~CEngine();
	int m_InCalldef;
	int Enum(STR label, STR cmd, STR* pLine);
	int Class(STR label, STR cmd, STR* pLine);
	int m_Depth;
	int m_Recursivity;
	CValue ResolveName(STR* pLine, int digits=4);
	int m_Flags;
	CEngine();												// constructor
	int Parse(CMacro *pMacro, STR filename);				// main parsing routine
	int Command(STR label, STR cmd, PTR value, STR* pLine);	// command dispatcher

	int Include(STR label, STR cmd, STR* pLine);
	int Alias(STR label, STR cmd, STR* pLine);
	int Macro(STR label, STR cmd, STR* pLine);
	int Typdef(STR label, STR cmd, STR* pLine);
	int Size(STR label, STR cmd, STR* pLine);
	int Align(STR label, STR cmd, STR* pLine);
	int Demand(STR label, STR cmd, STR* pLine);
	int Forbid(STR label, STR cmd, STR* pLine);
	int Allow(STR label, STR cmd, STR* pLine);
	int EndType(STR label, STR cmd, STR* pLine);
	int EndBlock(STR label, STR cmd, STR* pLine);
	int Struct(STR label, STR cmd, STR* pLine);
	int Segment(STR label, STR cmd, STR* pLine);
	int SegEnd(STR label, STR cmd, STR* pLine);
	int Proc(STR label, STR cmd, STR* pLine);
	int EndProc(STR label, STR cmd, STR* pLine);
	int VarCte(STR label, STR cmd, STR* pLine);
	int Rorg(STR label, STR cmd, STR* pLine);
	int Aorg(STR label, STR cmd, STR* pLine);
	int Even(STR label, STR cmd, STR* pLine);
	int Def(STR label, STR cmd, STR* pLine);	
	int Ref(STR label, STR cmd, STR* pLine);
	int Uses(STR label, STR keyword, STR* pLine);
	int Ifs(STR label, STR keyword, STR* pLine);
	int CallDef(STR label, STR keyword, STR* pLine);

	int DeclareData(STR label, STR opcode,PTR payload, STR* pLine);		// data declaration
	int DeclareArray(CLabel* pLabel, CType* pType, int grain, STR* pLine);
	int InitData(CType* pType, int grain, STR* pLine, int inarray=0, int isptr=0);		// data initialization on declaration line
	int InitArray(STR* pLine, CLabel* pLabel, int ofptrs);

	CLabel* MakeLabel(STR Name, CType* pType, STR scope);	// create label with a scope
//	CLabel* FindLabel(STR Name, STR Context);				// find a label within a scope
//	STR ScopeLabel(STR Name, int macronumber);				// generate label name with scope (proc and macro)

protected:
	CSTRtree m_Commands;									// tree of valid commands (most) and ptr
	CType* m_pTypedef;										// used within a typedef, structure or union declaration
	CMacro* m_pMacrobody;									// used when expanding a macro
	CLabel* m_pLabel;										// used within structure or union (not as typedef)
	CCalltype* m_pCalltype;									// used within a calling type definition
	int m_TypeType;											// subsection type (typedef, structure, union)
	int m_CurrFlags;										// flags to be used within typedef
	int m_MacroNumber;										// unique identifier for each macro expansion (for labels)
	int m_AnonymousNb;										// unique identifier for each occurence of the $$ anonymous label
	int m_InMacro;											// flag: inside macro body
private:
	CChain* m_pCallerChain;									// chain of calling macro names, stored as labels
};
