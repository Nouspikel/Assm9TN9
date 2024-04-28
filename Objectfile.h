class CObjectfile
{
protected:
	CSegment* m_pSegment;
	int m_OldSegment;
	ofstream m_File;										// file object
	STR m_ModuleName;										// name of program segment
	int m_OutsegNb;											// remember segment number
	int m_RecNb;											// current record number
	int m_RecLen;											// current record length
	int m_NominalLen;										// official record length
	int m_RecMax;											// maximum length before adding end-of-line decoration
	int m_Compressed;										// flag: compressed output
	int m_AddCR;											// flag: add endline mark
	int m_Numbered;											// flag: number records
	int m_PadRec;											// flag: pad record
	int m_TagF;												// flag: use tag F at end of line
	char m_PadChar;											// character to pad record with
	STR	m_EndLine;											// endline string
public:
	void SetFormat(int reclen, int compressed, int tagF, int padrec, int padchar, int numbered, int addcr, STR endline);
	void Close();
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


};
