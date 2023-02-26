class CScript : public CParser
{
    protected:
    	ifstream m_File;										// file object
		CSTRtree m_Segments;									// segment table tree
		CSTRtree m_Labels;										// symbol table tree
		void CheckTags(ifstream* pFile1, ifstream* pFile2, STR tocheck, STR skipped);	// compare files tag-wise
		int MakeLabel(char tag, STR label, short value, int nFile, int check=0);	// create/update label entry
		int GetValue(ifstream* pFile,int comp);					// read number from file, compresssed or not
		void GetLabel(ifstream* pFile, STR label1, int Size=6);	// read string from file
		int SkipTag(char tag, ifstream* pFile, int* pComp, int* pBytes, int nFile); // skip a tag without comparison;
    public:
        CScript();                                              // default constructor
        CScript(STR filename);                                  // constructor with filename
        int Open(STR filename);                                 // open the file
        void Run();                                             // parse and execute script commands
        int Assm(STR* pLine);                                   // assemble a file
        int Comp(STR* pLine);                                   // compare 2 files
        int Cmd(STR* pLine);                                    // execute a command line
};