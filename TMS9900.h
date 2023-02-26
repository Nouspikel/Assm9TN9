
class CTMS9900 : public CParser
{
protected:
//	ifstream m_File;										// file object
	int m_Recursivity;
	CSTRtree m_Opcodes;
public:
	virtual CValue ResolveName(STR* pLine, int digits=4);
	CTMS9900();
	CAVLnode* FindOpcode(STR opcode);
	int Assemble(int value,STR* pLine);	
	int OperandSize(STR* pLine);
	int GetGlobal(STR* pLine,int writing=0);
	int GetRegister(STR* pLine,int writing=0);
	void CodeLabel(STR name);
};