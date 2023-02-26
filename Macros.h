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
	int m_Invocations;
	STR m_Name;							// macro name
	int m_LineNb;						// line counter
	CMacro();							// default constructor
	~CMacro();							// destructor
	int Declare(STR name, STR params);	// macro declaration
	STR AppendLine(CSTR line);			// add line to body
	int Invoke(STR label, STR params);	// initial invocation
	STR NextLine();						// expand one body line
};