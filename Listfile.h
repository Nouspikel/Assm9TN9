#define STR char*
#define CSTR const char*
#define NFIELDS 16
class CListfile: public CParser
{
protected:
	int m_Indata;
	CValue GetModifier(STR* pLine, int Default);			// get (modifiers) after a field
	int	m_Demand;											// filter flags: mandatory flags
	int m_Forbid;											// filter flags: forbidden flags
	int m_ShowAddress;										// flag: include address in output
	int m_ShowSegment;										// size of segment number in address field (0=don't show)
	int m_ShowFalseif;										// flag: show false if conditions
	int m_ShowLinenb;										// flag: show source line number
	int m_ShowFilename;										// flag: show new filename
	int m_ShowMacroline;									// flag: show macro line number
	int m_ShowMacrofile;									// flag: show macro origin (filename + line number)
	char m_Sep0;											// separator after segment
	char m_Sep1;											// separator after address
	int m_ShowCode;											// flag: include hex code in output
	int m_ShowTag;											// flag: include tag in code output
	int m_CodeMax;											// maximum output for code line
	int m_CodeSize;											// line breakpoint for code line
	int m_CodeMargin;										// minimal padding for code line
	char m_Sep2;											// separator after code word
	char m_Sep3;											// separator after code line
	char m_Sep4;											// separator after source line number 
	char m_SepM;											// separator between source line number and macro line
	int m_ShowSource;										// flag: include soure line in output
	int m_ShowMacro;										// flag 0=no macro, 1=only standard macros, 2=include special macros
	int m_SourceMax;										// maximum output for source line
	int m_SourceSize;										// line breakpoint for source line
	int m_SourceMargin;										// minimal padding for source line
	ofstream m_File;										// file object
	int m_AddressSize;										// size of address field
	int m_DataddrSize;										// size of data address field
	char* m_SourceLine;										// memorized source line
	char* m_CodeLine;										// coined code line
	char* m_AddressLine;									// address line
	char* m_DataddrLine;									// data address line
	char* m_Selected;										// selected name
	int m_Select;											// selection flag: 0=none, 1=partial match, 2=full match
	int m_Order[3*NFIELDS+1];								// field to output, by order of appearance
	int m_Size[3*NFIELDS+1];								// size of text fields
	char m_Pad[3*NFIELDS+1];								// padding characters
	char m_Sep[3*NFIELDS+1];								// separators
	STR m_SubHeader;										// subtable 1 header
	STR m_SubHeader2;										// subtable 2 header
public:
	void OutputAlias(STR Name, STR Value);					// output one alias
	void AliasTable(STR* pLine, int table);					// output alias table (0) or string table (1)
	void OutputMacro(CMacro* pMac, int subtable);			// output one macro
	void MacroTable(STR* pLine, int subtable);				// output macro table
	void OutputCalltype(CCalltype* pType);					// output one call type
	void CalltypeTable(STR* pLine);							// output call type table
	void OutputType(CType* pType);							// output one data type
	void TypeTable(STR* pLine);								// output data type table
	void OutputSegment(CSegment* pSeg);						// output one segment
	void SegmentTable(STR* pLine);							// output segment table
	void OutputClass(CLabel* pLab);							// output one class
	void ClassTable(STR* pLine);							// output class table
	void OutputProc(CLabel* pLab,int subtable);				// output one proc
	void ProcTable(STR* pLine, int subtable);				// output proc table
	void OutputSymbol(CLabel* pLab, int subtable);			// output one label
	void SymbolTable(STR* pLine, int subtable);				// output symbol table
	static void OutputItem(CAVLnode* pNode, int i);			// output one item in a table
	void SetFormat(int show=-1, int segsep=-1, int addrseg=-1, int addrsep=-1, int code1=-1, int code2=-1, int code3=-1, int codetag=-1, int wordsep=-1, int codesep=-1,int source1=-1,int source2=-1, int source=-1, int sourcemac=-1, int sourcesep=-1, int macrosep=-1);
	CListfile();											// default constructor
	CListfile(char* filename);								// constructor with file name
	int Open(char* filename,int append=0);					// open the file
	void Address(int offset, int segment, int dataseg);		// memorize address
	void CodeWord(int value, char tag, int indata);			// memorize 1 code word
	void SourceLine(STR line, int pass, STR macro,int falseif);			// memorize source line
	void Output();											// ouput 1 list line
};