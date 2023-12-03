class CLogfile
{
protected:
	ofstream m_File;										// file object
public:
	void Comment(STR message);
	void Error(STR message, int level, int pass=3);			// announce error
	CLogfile();												// default constructor
	CLogfile(char* filename);								// constructor with file name
	int Open(char* filename,int append=0);					// open the file

	int m_WarnLevel;										// warning level: issue message
	int m_ErrLevel;											// error level: abort processing
};