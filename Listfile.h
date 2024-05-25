#define STR char*
#define CSTR const char*
class CListfile
{
protected:
	int m_ShowAddress;										// flag: include address in output
	int m_ShowSegment;										// size of segment number in address field (0=don't show)
	char m_Sep0;											// separator after segment
	char m_Sep1;											// separator after address
	int m_ShowCode;											// flag: include hex code in output
	int m_ShowTag;											// flag: include tag in code output
	int m_CodeMax;											// maximum output for code line
	int m_CodeSize;											// line breakpoint for code line
	int m_CodeMargin;										// minimal padding for code line
	char m_Sep2;											// separator after code word
	char m_Sep3;											// separator after code line
	int m_ShowSource;										// flag: include soure line in output
	int m_ShowMacro;										// flag 0=no macro, 1=only standard macros, 2=include special macros
	int m_SourceMax;										// maximum output for source line
	int m_SourceSize;										// line breakpoint for source line
	int m_SourceMargin;										// minimal padding for source line
	ofstream m_File;										// file object
	int m_AddressSize;										// size of address field
	char* m_SourceLine;										// memorized source line
	char* m_CodeLine;										// coined code line
	char* m_AddressLine;									// address code line
	char* _strcata(CSTR str1, CSTR str2, int del);			// helper fct, concatenate with malloc
public:
	void SetFormat(int show=-1, int segsep=-1, int addrseg=-1, int addrsep=-1, int code1=-1, int code2=-1, int code3=-1, int codetag=-1, int wordsep=-1, int codesep=-1,int source1=-1,int source2=-1, int source=-1, int sourcemac=-1);
	CListfile();											// default constructor
	CListfile(char* filename);								// constructor with file name
	int Open(char* filename,int append=0);					// open the file
	void Address(int offset, int segment);					// memorize address
	void CodeWord(int value, char tag);						// memorize 1 code word
	void SourceLine(STR line, int pass, STR macro);			// memorize source line
	void Output();											// ouput 1 list line
};