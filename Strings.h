class CString
{
public:
	CString operator=(char* s);
	CString operator=(CString st);
	CString operator+(char* s);
	CString operator+(CString st);
	CString(char* s);				// initialized constructor
	CString(CString &st);			// copy constructor
	CString();						// default constructor
	~CString();						// destructor
	// Helpers
	char* _strcata(char* str1, char* str2);
	char* _strcatap(char* str1, char* str2, char* str3);
protected:
	char* pData;
};