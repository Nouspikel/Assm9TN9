class CSourcefile
{
protected:
public:
	int m_LineNb;
	STR m_Filename;
	STR NextLine();
	ifstream m_File;										// file object
	~CSourcefile();
	CSourcefile();											// default constructor
	CSourcefile(char* filename);							// constructor with file name
	int Open(char* filename);								// open the file
};
