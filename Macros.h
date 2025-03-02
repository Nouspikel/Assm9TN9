////////////////////////////////////////////////////////////////////////////////////////////
// Header file for macros
// ----------------------
// Defines macro object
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
	int m_Type;							// parameter type 0=no params, 1=numeric 2=named
	int m_Greedy;						// greedy parameter index (0 if none)
	char m_GreedySep;					// separator for greedy parameter					
	int m_MaxPar;						// total number of parameters declared
	int m_MinPar;						// number of mandatory parameters
	int m_Invocations;					// invocation counter
	STR m_Name;							// macro name
	int m_LineNb;						// line counter
	CMacro* m_pNext;					// for chains in CALLDEF
	STR m_Filename;						// name of source file
	int m_FileLine;						// line number in source file

	CMacro();							// default constructor
	CMacro(CMacro* pMac);				// copy constructor
	~CMacro();							// destructor
	int Declare(STR name, STR params, STR filename=NULL, int linenb=0);	// macro declaration
	STR AppendLine(CSTR line);			// add line to body
	int Invoke(STR label, STR params);	// initial invocation
	STR NextLine();						// expand one body line
	void Reset(int what);				// empty body, reset params
	void SetParam(char name, STR content);	// programatically set a parameter
	STR GetParam(char name, int what=0);	// programatically retrieve a parameter
	int GetInfo(int what);				// get various info on the macro
	STR _strcatap(CSTR str1, CSTR str2, CSTR str3); // helper for string manipulation
	int Rotate(int n, STR separator);	// rotate macro parameters
};

class CCalltype
{
public:
	STR m_Name;							// type name
	CMacro* m_pProlog;					// prolog macros (can only be one)
	CMacro* m_pEpilog;					// list of epilog macros
	CMacro* m_pCaller;					// list of caller macros
	int	m_Flags;						// flags

	CCalltype();						// constructors
	CCalltype(STR name);
	~CCalltype();						// destructor
	CMacro* Add(CMacro* pMacro, int type, STR name=NULL);	// add new calltype to chain
	CMacro* Find(STR name, int type);	// find a calltype
};


