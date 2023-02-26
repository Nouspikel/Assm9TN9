#include <string.h>
#include <malloc.h>
#include "Mystring.h"

//--------------------------------------------------------
// Duplicate string with a max number of characters
//--------------------------------------------------------
char * _strndup(const char *s, int n)
{ 

	int len=strlen(s);								// get string length
	if(n<len) len=n;									// minimum

	char* s2=(char *)malloc(len+1);						// alloc enough space (including endmark)
	if (s2==NULL) return NULL;							// allocation error

	s2[len]='\0';										// install endmark
	return (char *)memcpy(s2,s,len);					// duplicate original string content
} 

//--------------------------------------------------------
// Creates new string, from ptr to ptr
//--------------------------------------------------------
char* _strclip(const char *str, const char *end)
{
	if(end<str) return NULL;							// empty or negative size
	return _strndup(str,end-str);						// duplicate till ptr
}

//--------------------------------------------------------
// Concatenates string, allocating new space
//--------------------------------------------------------
char* _strcata(char *str1, const char *str2)
{
	if(str1==NULL)										// no destination: create one
	{
		str1=(char *)malloc(1);							// allocate one byte
		if (str1==NULL) return NULL;					// allocation error
		str1[0]=0;										// endmark
	}
	if(!str2) return str1;								// nothing to append: destination unchanged

	size_t len=strlen(str2);							// length to append
	if(len==0) return str1;								// empty string: destination unchanged
	len+=strlen(str1);

	char* str=(char *)malloc(len+1);					// allocate big enough buffer
	if (str==NULL) return NULL;							// allocation error
	
	str[0]=0;											// empty buffer
	strcat(str,str1);									// concatenate both strings
	strcat(str,str2);
	free(str1);											// delete original str1 (remember this !)

	return str;											// return new copy (must replace freed str1)
}

//--------------------------------------------------------
// Concatenates string up to ptr, allocating new space
//--------------------------------------------------------
char* _strcatap(char *str1, const char *str2, const char *str3)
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
	free(str1);											// delete original str1 (remember this !)

	return str;											// return new copy (must replace freed str1)
}


