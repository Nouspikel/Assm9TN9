#include <malloc.h>
#include <string.h>
#include <ctype.h>
#include "Strings.h"

// Default contructor
CString::CString()
{
//	pData=NULL;
}

// Constructor initialized to a string
CString::CString(char* s)
{
	pData=_strdup(s);
}

// Copy constructor initialized to a CString
CString::CString(CString &st)
{
	pData=_strdup(st.pData);
}

// Destructor
CString::~CString()
{
	if(pData) free(pData);
}

// Returns buffer ptr
char* CString::operatorLPCSTR()
{
	return pData;
}

// Assigment to a CString
CString CString::operator=(CString &st)
{
	if(pData) free(pData);
	pData=_strdup(st.pData);
	return *this;
}

// Assigment to a string
CString CString::operator=(char* s)
{
	if(pData) free(pData);
	pData=_strdup(s);
	return *this;
}

// Append a CString
CString CString::operator+=(CString &st)
{
	char* temp=_strcata(pData,st.pData);
	if(pData)free(pData);
	pData=temp;

	return *this;
}

// Append a string
CString CString::operator+=(char* s)
{
	char* temp=_strcata(pData,s);
	if(pData)free(pData);
	pData=temp;

	return *this;
}

// Append a char
CString CString::operator+=(char c)
{
	char buf[]={' ',0};

	buf[0]=c;

	char* temp=_strcata(pData,buf);
	if(pData)free(pData);
	pData=temp;
	
	return *this;
}
/*
CString operator+(CString s1, CString s2)
{
	char* temp=CString::_strcata(s1.pData,s2.pData);
	pData=temp;

	return *this;
}

CString operator+(char* s)
{
	char* temp=_strcata(pData,s);
	if(pData)free(pData);
	pData=temp;

	return *this;
}*/

// Returns the number of characters in a CString object. 
int CString::GetLength( )
{
	if(pData) return (int)strlen(pData);
	else return 0;
}

// Tests whether a CString object contains no characters.
int CString::IsEmpty()
{
	if(pData) return (strlen(pData)==0);
	else return 1;
}

// Returns the character at a given position. If negative: from the end
char CString::GetAt(int nIndex)
{
	if(pData==NULL) return 0;

	if(nIndex>=(int)strlen(pData)) return 0;
	if(nIndex>=0) return pData[nIndex];
	if(-nIndex>(int)strlen(pData)) return 0;
	return pData[strlen(pData)-nIndex];
}

// Operator substitution for GetAt
char CString::operator[](int nIndex)
{
	return GetAt(nIndex);
}
	
// Sets a character at a given position.
void CString::SetAt(int nIndex, char ch)
{
	if(ch==0x00)										// handle string truncation
	{

	}

	if(nIndex>=(int)strlen(pData)) return;
	if(nIndex>=0) pData[nIndex]=ch;
	else if(-nIndex>(int)strlen(pData)) return;
	else pData[strlen(pData)-nIndex]=ch;
}

// Forces a string to have 0 length.
void CString::Empty()
{
	if(pData) free(pData);
	pData=_strdup("");									// make it an empty string
}

// Compares two strings (case sensitive).
int CString::Compare(CString st, int n)
{
	if(n=0)
		return strcmp(pData,st.pData);
	else
		return strncmp(pData,st.pData,n);
}

// Compares two strings (case insensitive).
int CString::CompareNoCase(CString st, int n)
{
	if(n=0)
		return _stricmp(pData,st.pData);
	else
		return _strnicmp(pData,st.pData,n);
}

// Check if two strings are equal
int CString::operator==(CString st)
{
	return (strcmp(pData,st.pData)==0);
}

// Check if this string is smaller (i.e. comes first)
int CString::operator<(CString st)
{
	return (strcmp(pData,st.pData)<0);
}

// Check if this sting is larger
int CString::operator>(CString st)
{
	return (strcmp(pData,st.pData)>0);
}

// Check if this string is smaller or equal to another
int CString::operator<=(CString st)
{
	return (strcmp(pData,st.pData)<=0);
}

// Check if this string is larger or equal to another
int CString::operator>=(CString st)
{
	return (strcmp(pData,st.pData)>=0);
}

//Converts all the characters in this string to uppercase characters.
void CString::MakeUpper()
{
	_strupr(pData);
}

// Converts all the characters in this string to lowercase characters.
void CString::MakeLower()
{
	_strlwr(pData);
}
// Reverses the characters in this string.
void CString::MakeReverse()
{
	_strrev(pData);
}

// Extracts the left part of this string.
CString CString::Left(int n)
{
	int len;

	if(n<0) n=0;
	else if(n>(len=strlen(pData))) n=len;

	CString dest;
	AllocCopy(dest,n,0,0);
	return dest;
}

// Extracts the right part of this string. 
CString CString::Right(int n)
{
	int len;

	if(n<0) n=0;
	else if(n>(len=strlen(pData))) n=len;

	CString dest;
	AllocCopy(dest,len-n,len-n,0);
	return dest;
}

// Extracts the middle part of this string, up to the end of it.
CString CString::Mid(int nFirst)
{
	int len;

	if(nFirst<0) nFirst=0;
	else if(nFirst>(len=strlen(pData))) nFirst=len;

	CString dest;
	AllocCopy(dest,nFirst,len-nFirst,0);
	return dest;
}

// Extracts the middle part of this string.
CString CString::Mid(int nFirst, int nCount)
{
	int len=strlen(pData);								// get length

	if(nFirst<0) nFirst=0;								// sanity checks
	if(nCount<0) nCount=0;
	if(nFirst+nCount>len) nCount=len-nFirst;
	if(nFirst>len) nCount=0;

	CString dest;
	AllocCopy(dest,nCount,nFirst,0);
	return dest;
}

// Extracts a substring that contains only the characters in a set.
CString CString::SpanIncluding(CString s2)
{
	int n=strspn(pData,s2.pData);

	CString dest;
	AllocCopy(dest,n,0,0);
	return dest;
}

// Extracts a substring that contains only the characters not in a set.
CString CString::SpanExcluding(CString s2)
{
	int n=strcspn(pData,s2.pData);

	CString dest;
	AllocCopy(dest,n,0,0);
	return dest;
}

// Trim leading whitespace characters from the string.
void CString::TrimLeft()
{
	int n,len=strlen(pData);

	for(n=0;n<len;n++)
		if(!isspace(pData[n])) break;
	
	if(n=0) return;										// no leading spaces

	char* temp=_strdup(pData+n);
	if(pData)free(pData);
	pData=temp;
}

// Trim trailing whitespace characters from the string.
void CString::TrimRight()
{
	int n=strcspn(pData," \t");
	int len=strlen(pData);

	if(n=len) return;									// no trailing spaces

	char* temp=_strdup(pData);
	if(pData)free(pData);
	pData=temp;
}

// Finds a character inside this string.
int CString::Find(char c)
{
	char* p=strchr(pData,c);
	if(p==NULL) return -1;

	return p-pData;
}

// Finds a CString inside this string.
int CString::Find(CString s2)
{
	char* p=strstr(pData,s2.pData);
	if(p==NULL) return -1;

	return p-pData;
}

// Finds a substring inside this string.
int CString::Find(char* s2)
{
	char* p=strstr(pData,s2);
	if(p==NULL) return -1;

	return p-pData;
}

// Finds a character inside a larger string; starts from the end.
int CString::ReverseFind(char c)
{
	char* p=strrchr(pData,c);
	if(p==NULL) return -1;

	return p-pData;
}

// Finds the first matching character from another CString.
int CString::FindOneOf(CString s2)
{
	char* p=strpbrk(pData,s2.pData);

	if(p==NULL) return -1;
	return p-pData;
}

// Finds the first matching character from a string.
int CString::FindOneOf(char* s2)
{
	char* p=strpbrk(pData,s2);

	if(p==NULL) return -1;
	return p-pData;
}


// strset Set characters of a string to a character.
// strnset Initialize characters of a string to a given format.




//////////////////////////////////////////////////////////////////////////////
// Helpers for the rest of the implementation

// Allocate new buffer space.
void CString::AllocBuffer(int n)
{
	if(n=0) 
		Empty();										// init as empty string
	else
	{
		if(pData) free(pData);
		pData=(char *)malloc(n+1);						// allocate big enough buffer
	}
}

// Allocate space and copy data from a given point.
void CString::AllocCopy(CString& dest, int nCopyLen, int nCopyIndex, int nExtraLen)
{
	int nNewLen = nCopyLen+nExtraLen;

	dest.AllocBuffer(nNewLen);
	memcpy(dest.pData,pData+nCopyIndex,nCopyLen);
}


void CString::AllocCopy(CString& dest, int nCopyLen, int nCopyIndex, int nExtraLen) const
{
	// will clone the data attached to this string
	// allocating 'nExtraLen' characters
	// Places results in uninitialized string 'dest'
	// Will copy the part or all of original data to start of new string

	int nNewLen = nCopyLen + nExtraLen;
	if (nNewLen == 0)
	{
		dest.Empty();
	}
	else
	{
		dest.AllocBuffer(nNewLen);
		memcpy(dest.m_pchData, m_pchData+nCopyIndex, nCopyLen);
	}
}



// Concatenates string, allocating new space
char* CString::_strcata(char* str1, char* str2)
{
	char* str;
	size_t len=0;

	if(str1)len=strlen(str1);							// size of first string
	if(str2) len+=strlen(str2);							// size of second string
	
	str=(char *)malloc(len+1);							// allocate big enough buffer
	if (str==NULL) return NULL;							// allocation error
	
	str[0]=0;											// empty buffer
	if(str1) strcat(str,str1);							// concatenate both strings
	if(str2) strcat(str,str2);

	return str;											// return new copy
}


/*/--------------------------------------------------------
// Concatenates string up to ptr, allocating new space
//--------------------------------------------------------
char* CString::_strcatap(char* str1, char* str2, char* str3)
{
	char* str;
	int len;

	if(str2)
		len=strlen(str2);								// length to append
	if(str3)
		len=(str3-str2)<len?(str3-str2):len;				// cut to maximum
	if(str1)
		len+=strlen(str1);								// size of first string
	
	str=(char *)malloc(len+1);							// allocate big enough buffer
	if (str==NULL) return NULL;							// allocation error
	
	str[0]=0;											// empty buffer
	if(str1) 
		strcat(str,str1);								// concatenate both strings
	if(str2&&str3) 
		strncat(str,str2,str3-str2);					// upto pointer
	else if(str2) 
		strcat(str,str2);								// in case no pointer

	return str;											// return new copy
}

/*
//--------------------------------------------------------
// Concatenates string up to ptr, allocating new space
//--------------------------------------------------------
char* CParser::_strcatap(CSTR str1, CSTR str2, CSTR str3)
{
	int len;

	if(str1==NULL)										// no destination: create one
	{
		str1=(char *)malloc(1);							// allocate one byte
		if (str1==NULL) return NULL;					// allocation error
		str1[0]=0;										// endmark
	}
	if(!str2) return str1;								// nothing to append: destination unchanged

	len=strlen(str2);									// length to append
	if(len==0) return str1;								// empty string: destination unchanged
	if(str3<=str2) return str1;							// no char to copy
	if(len>str3-str2) len=str3-str2;					// maximum size
	len+=strlen(str1);

	char* str=(char *)malloc(len+1);					// allocate big enough buffer
	if (str==NULL) return NULL;							// allocation error
	
	str[0]=0;											// empty buffer
	strcat(str,str1);									// concatenate both strings
	strncat(str,str2,str3-str2);

	return str;											// return new copy (must replace freed str1)
}
*/
