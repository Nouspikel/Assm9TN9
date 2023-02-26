#include <malloc.h>
#include <string.h>
#include "Strings.h"

CString::CString()
{
	pData=NULL;
}

CString::CString(char* s)
{
	pData=_strdup(s);
}

CString::CString(CString &st)
{
	pData=_strdup(st.pData);
}

CString::~CString()
{
	if(pData) free(pData);
}

CString CString::operator=(char* s)
{
	if(pData) free(pData);
	pData=_strdup(s);
	return *this;
}

CString CString::operator=(CString st)
{
	if(pData) free(pData);
	pData=_strdup(st.pData);
	return *this;
}

CString CString::operator+(CString st)
{
	char* temp=_strcata(pData,st.pData);
	if(pData)free(pData);
	pData=temp;

	return *this;
}

CString CString::operator+(char* s)
{
	char* temp=_strcata(pData,s);
	if(pData)free(pData);
	pData=temp;

	return *this;
}

//--------------------------------------------------------
// Concatenates string, allocating new space
//--------------------------------------------------------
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

//--------------------------------------------------------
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
