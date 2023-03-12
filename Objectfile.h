class CObjectfile
{
protected:
	CSegment* m_pSegment;
	int m_OldSegment;
	ofstream m_File;										// file object
	int m_OutsegNb;
public:
	void Close();
	int m_AddCR;
	~CObjectfile();
	CObjectfile();											// default constructor
	CObjectfile(char* filename);							// constructor with file name
	int Open(char* filename);								// open the file
	void OutputTag(char tag);
	void OutputWord(int value);
	void OutputString(STR str, int size=6);
	void EncodeByte(short value, int indata=0, int segment=SN_NONE);
	void EncodeWord(int value, int indata=0, int segment=SN_NONE);
	void EncodeLabel(char tag, int value, STR name, int segnum=SN_NONE);
	void CheckPC(int segnum=SN_NONE);
	void EncodePC(int segnum=SN_NONE);
	void EncodeValue(char tag, int value);
	void Encode2Values(char tag, int value1, int value2);
	void NextRec(int bytes, int chars=0);
	void Header();
	void Footer();
	void TreeInorder(CAVLnode *t, int tag);
	int m_Compressed;
	int m_RecLen;
	STR m_ModuleName;


};
