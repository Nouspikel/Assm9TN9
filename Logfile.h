class CLogfile
{
protected:
	ofstream m_File;										// file object
public:
	void Report();
	int m_ErrMax;
	int m_ErrCount;
	int m_WarnCount;
	void Comment(STR message);
	void Error(STR message, int level, int pass=3);			// announce error
	CLogfile();												// default constructor
	CLogfile(char* filename);								// constructor with file name
	int Open(char* filename,int append=0);					// open the file

	int m_WarnLevel;										// issue message
	int m_ErrLevel;											// announce error instead of warning
	int	m_FatalLevel;										// abort processing
	CChain m_Ignored;										// ignored error messages
};