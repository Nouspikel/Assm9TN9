////////////////////////////////////////////////////////////////////////////////////////////
// Header file for macros
// ----------------------
// Defines macro object, a macro
// 
///////////////////////////////////////////////////////////////////////////////////////////
#define STR char*

class CMacro : public CParser
{
protected:
	STR m_Param[36];					// parameters grabed upon invocation
	STR m_Default[36];					// default parameters ("" if mandatory, NULL if none)
	STR m_Sep[36];						// separators after each param
	char m_Order[36];					// order of parameter appearance (if declared by name)
	STR m_Body;							// macro body
	STR m_Line;							// next body line to return with NextLine()
	STR m_Label;						// label used upon invocation, to be expanded with first line
public:
	CMacro(CMacro* pMac);
	void Reset(int what);
	void SetParam(char name, STR content);
	int m_Invocations;
	STR m_Name;							// macro name
	int m_LineNb;						// line counter
	CMacro* m_pNext;					// for chains in CALLDEF

	CMacro();							// default constructor
	~CMacro();							// destructor
	int Declare(STR name, STR params);	// macro declaration
	STR AppendLine(CSTR line);			// add line to body
	int Invoke(STR label, STR params);	// initial invocation
	STR NextLine();						// expand one body line
};

class CCalltype
{
public:
	CMacro* Find(STR name, int type);
	CMacro* Add(CMacro* pMacro, int type, STR name=NULL);
	STR m_Name;							// type name
	CMacro* m_pProlog;					// prolog macros (can only be one)
	CMacro* m_pEpilog;					// list of epilog macros
	CMacro* m_pCaller;					// list of caller macros
	int	m_Flags;						// flags
	CCalltype();						// constructors
	CCalltype(STR name);
	~CCalltype();						// destructor
};


