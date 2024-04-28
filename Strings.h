class CString
{
public:
	// constructors
	CString(char* s);					// initialized constructor
	CString(CString &st);				// copy constructor
	CString();							// default constructor
	~CString();							// destructor

	// assignments
	CString operator=(char* s);			// set to string	
	CString operator=(CString &st);		// set to CString
	CString operator+=(char c);			// append char
	CString operator+=(char* s);		// append string
	CString operator+=(CString &st);	// append CString
//	friend CString operator+(CString, CString);
	void SetAt(int nIndex, char ch);

	// simple sub-string extraction
	CString Mid(int nFirst, int nCount);
	CString Mid(int nFirst);
	CString Right(int nCount);
	CString Left(int nCount);
	CString SpanIncluding(CString s2);
	CString SpanExcluding(CString s2);

	// modifications
	void Empty();
	void TrimLeft();
	void TrimRight();	
	void MakeReverse();
	void MakeUpper();
	void MakeLower();

	// comparisons // TODO: char* versions
	int operator==(CString st);	
	int operator<(CString st);
	int operator>(CString st);
	int operator<=(CString st);
	int operator>=(CString st);
	int CompareNoCase(CString st, int n=0);	
	int Compare(CString st, int n=0);

	// searches
	int Find(char c);
	int Find(CString s2);
	int Find(char* s2);
	int ReverseFind(char c);
	int FindOneOf(CString s2);
	int FindOneOf(char* s2);

	// access and tests
	char* operatorLPCSTR();
	char operator[](int nIndex);
	char GetAt(int nIndex);  
	int GetLength( );
	int IsEmpty();


	// Helpers
	char* _strcata(char* str1, char* str2);
	char* _strcatap(char* str1, char* str2, char* str3);
protected:
	void AllocBuffer(int n);
	void CString::AllocCopy(CString& dest, int nCopyLen, int nCopyIndex, int nExtraLen);
	char* pData;
};

/* TODO:





operator =		Assigns a new value to a CString object.
operator +		Concatenates two strings and returns a new string.
operator +=		Concatenates a new string to the end of an existing string.





Format			Format the string as sprintf does.




Optional:
GetBuffer	Returns a pointer to the characters in the CString.
GetBufferSetLength	Returns a pointer to the characters in the CString, truncating to the specified length.
ReleaseBuffer	Releases control of the buffer returned by GetBuffer.

 */