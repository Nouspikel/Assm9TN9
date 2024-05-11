////////////////////////////////////////////////////////////////////////////////////////////
// Implementation file for macros
// ------------------------------
// Implements the macro object and its syntax
// 
///////////////////////////////////////////////////////////////////////////////////////////
/*
Macro syntax
============

label ALIAS any_text

label MACRO						; no parameter. No comments allowed on MACRO line
      ...						; some code to be expanded when the macro <label> is invoked
	  ENDM						; end macro

label MACRO n					; n is number of parameters. Can be a range 0-3 or 4-5 or 1-99 (max=35, so 99 needs greedy param)
      ABS  %1					; params are named %1 - %9 then %A - %Z. %0 is the number of params (decimal string)
	  CLR  %2
	  ENDM

label MACRO %X,%Y				; param named in declaration, same names as above but in any order
	  ABS   %X					; called by name when expanded, as above
	  CLR   %Y
	  ENDM

Specifying separators
---------------------
MYMAC MACRO ;n					; use ; instead of , (use \w for spaces). Always the same for a given macro.
      ENDM

	  MYMAC R1;R2				; must invoke macro with same separator


MYMAC MACRO %1-->%2;%3			; use whatever appears before next % sign. May differ between params.
	  ENDM

	  MYMAC R1-->R2;@TEST		; invoke macro with the same separator(s)

Default parameters
------------------
MYMAC MACRO 0-3 <R1,R2,@TEST>	; supply param list, starting from first optional param. Missing params are empty strings
	  ABS   %1
	  MOV   %2,%3
	  ENDM

	  MYMAC ,R3					; invoked with parameter 2 only
expands as:
	  ABS   R1					; use default
	  MOV   R3,@TEST			; use specified, then default


	  MACRO %X='R1',%Y=<R2>		; specify default text value between '' or "" or () or [] or {} or <>

Required parameters
-------------------
	  MACRO 3 R1,,!,R4			; %1 defaults to R1, %2 and %4 not required but no default, %3 required

      MACRO %A="R1",%!Y			; second parameter is mandatory, and no default specified

Greedy parameter
----------------
Must be the last parameter in list: accumulates all extra arguments
 
      MACRO  2-3+ R1			; has 2 or 3 parameters. If more supplied, all go in %3 (greedy parameter)					; 

	  MACRO  %O,%K%,%+Z			; parameter %Z is greedy

      ROTATE n					; rotate parameters: %1->%Z, %2->%1, first param in %3->%2, remaining params still in %3. Repeat n times
  

*/
#include <string.h>
#include <malloc.h>
#include <stdio.h>
#include <fstream.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include  "Logfile.h"
#include "Macros.h"

extern CLogfile g_Log;
///////////////////////////////////////////////////////////
// CMacro class
///////////////////////////////////////////////////////////
//----------------------------------------------------------------------------------
// Default constructor
//----------------------------------------------------------------------------------
CMacro::CMacro()
{
	m_Name=NULL;									// init all strings as NULL ptr
	m_Body=NULL;
	m_Invocations=0;
	m_pNext=NULL;
	for(int i=0;i<=35;i++)
	{
		m_Param[i]=NULL;							// in case it will be reused
		m_Sep[i]=NULL;
		m_Default[i]=NULL;
		m_Order[i]=i;								// ordered numerically
	}
}


//----------------------------------------------------------------------------------
// Copy constructor
//----------------------------------------------------------------------------------
CMacro::CMacro(CMacro* pMac)
{
	int i;

	m_Name=NULL;									// init all strings as NULL ptr
	m_Body=NULL;
	m_Invocations=0;
	m_pNext=NULL;
	for(i=0;i<=35;i++)
	{
		m_Param[i]=NULL;							// in case it will be reused
		m_Sep[i]=NULL;
		m_Default[i]=NULL;
		m_Order[i]=i;								// ordered numerically
	}
	if(pMac==NULL) return;							// safety check

	if(pMac->m_Name) m_Name=_strdup(pMac->m_Name);	// copy existing variables into new strings
	if(pMac->m_Body) m_Body=_strdup(pMac->m_Body);

	for(i=0;i<=35;i++)
	{
		if(pMac->m_Param[i]) m_Param[i]=_strdup(pMac->m_Param[i]);
		if(pMac->m_Sep[i]) m_Sep[i]=_strdup(pMac->m_Sep[i]);
		if(pMac->m_Default[i]) m_Default[i]=_strdup(pMac->m_Default[i]);
	}
}


//----------------------------------------------------------------------------------
// Destructor
//----------------------------------------------------------------------------------
CMacro::~CMacro()
{
	if(m_Name) free(m_Name);							// free name							
	Reset(3);											// free all strings that were used											

}

//----------------------------------------------------------------------------------
// Reset content (1=body, 2=params, 3=both)
//----------------------------------------------------------------------------------
void CMacro::Reset(int what)
{
	if((what&0x01)&&(m_Body))							// free body text
	{
		free(m_Body);
		m_Body=NULL;
	}

	if(what&0x02)										// free parameters
	{
		for(int i=0;i<=35;i++)
		{
			if(m_Param[i]) free(m_Param[i]);
			if(m_Sep[i]) free(m_Sep[i]);
			if(m_Default[i]) free(m_Default[i]);
			m_Param[i]=NULL;							// in case it will be reused
			m_Sep[i]=NULL;
			m_Default[i]=NULL;
			m_Order[i]=i;								// ordered numerically
		}
	}

	if(what&0x04)										// rewind to first line
	{
		m_Line=m_Body;									// start expansion from beginning
		m_LineNb=0;										// init line counter (for error messages)
	}
}


//----------------------------------------------------------------------------------
// Macro declaration line
//----------------------------------------------------------------------------------
int CMacro::Declare(STR name, STR params)
{
	int i=0,j=1,p,req,greedy,min,max;
	char sep=',',quote;
	STR temp;
	STR dummy=",";

	m_Name=_strdup(name);								// set name

	if((!params)||(*params==0)) return 0;				// no parameters

		// parameters declared by name

	if(*params=='%')									
	{
		params++;										// skip the %
		while(1)										// process named parameter
		{
			if((req=*params)=='!')						// mandatory parameter
				params++;								// skip the !
			if((greedy=*params)=='+')					// greedy parameter
				params++;								// skip the +
			if(*params=='!')							// in case syntax is %+!1 instead of %!+1
			{
				req=1;									// required
				params++;								// skips the !
			}
			if(strchr("123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ",*params)==NULL)		// get 1-char name
				;										// illegal parameter name
			p=*params-0x30;								// convert to number
			if(p>9)p-=7;								// for A-Z
			params++;									// skip the name
			m_Order[j++]=p;								// passed in numerical order

			if(*params=='=')							// default provided
			{
				params++;								// skip the =
				quote=*params;							// get open quote character
				switch(quote)							// select matching close quote
				{
				case '(':
					quote=')';
					break;
				case '[':
					quote=']';
					break;
				case '{':
					quote='}';
					break;
				case '<':
					quote='>';
					break;
				case '"':
				case '\'':
					break;
				default:									// illegal 
					g_Log.Error("Illegal delimiter for default parameter list",ERR_ENDLINE);
					return 2;							// error
				}
				params++;								// skip the initial quote mark
				temp=strchr(params,quote);				// find next end of quoted string
				if(temp==NULL)
					;									// illegal delimiter in default param
				*temp=0;								// insert end mark
				m_Default[p]=_strdup(params);			// grab default
				params=temp+1;							// skips the default
			}
			else if(req)
				m_Default[p]=_strdup("");				// special mark for required param with no default

			if(*params==0) break;						// end of line

			temp=strchr(params,'%');					// find next end of quoted string
			if(temp==NULL) break;						// no more

			*temp=0;									// insert end mark
			m_Sep[p]=_strdup(params);					// grab separator
			params=temp+1;								// skip separator and former % mark			
		}
	}

			// declared  by number
	
	else if((strchr("0123456789",*params))||(strchr("0123456789",params[1])))	// declared number of parameters
	{
		if(strchr("0123456789",*params)==NULL)			// first char is not a digit
		{
			sep=*params;								// make it the separator
			params++;									// skip it
		}
		else sep=',';									// default is comma
		dummy[0]=sep;									// to allow _strdup

		sscanf(params,"%d",&min);						// grab number of parameters
		while(strchr("0123456789 ",*params)&&(*params)) params++;	// skip the number and spaces

		if(*params=='-')								// range provided (required-total)
		{
			params++;									// skip the -
			sscanf(params,"%d",&max);					// grab total number of parameters
			while(strchr("0123456789 ",*params)&&(*params)) params++;	// skip the number and spaces
		}
		else
			max=min;									// no optional parametes

		for(i=0;i<max;i++)								// use same separator for all
		{
			if(m_Sep[i]) free(m_Sep[i]);
			m_Sep[i]=_strdup(dummy);
		}

		if(greedy=(strchr(params,'+')!=NULL))			// last param is greedy
			params++;									// skip + sign

		while(strchr(" \t",*params)&&(*params)) params++;			// skip tabs and spaces

		if((*params)&&(params[0]!=';'))					// initialization provided
		{
			quote=*params;								// get open quote character
			switch(quote)								// select matching close quote
			{
			case '(':
				quote=')';
				break;
			case '[':
				quote=']';
				break;
			case '{':
				quote='}';
				break;
			case '<':
				quote='>';
				break;
			case '"':
			case '\'':
				break;
			default:									// illegal
				g_Log.Error("Illegal delimiter in default parameter list",ERR_WARNING);
				return 2;
			}
			params++;									// skip the initial quote mark

			for(p=1;p<=min;p++)							// for all required parameters
			{
				m_Default[p]=_strdup("");				// trick: empty string means required
			}

			for(;p<=max;p++)							// for all optional params
			{
				if((p==max)&&greedy)					// last param grabs them all
				{
					if(temp=strchr(params,quote))		// find next end of list
					{
						*temp=0;						// insert end mark
						m_Default[p]=_strdup(params);	// grab last default
						m_Order[p]=p;					// passed in numerical order
						params=temp+1;					// skips the list
					}
					else
						;								// no matching delimiter in default parameter list
					break;								// done
				}
				if(temp=strchr(params,sep))				// find next separator
				{
					*temp=0;							// insert end mark
					m_Default[p]=_strdup(params);		// grab default
					m_Order[p]=p;						// passed in numerical order
					params=temp+1;						// skips the default
				}
				else if(temp=strchr(params,quote))		// no more: find end-of-list mark
				{
					*temp=0;							// insert end mark
					m_Default[p]=_strdup(params);		// grab last default
					m_Order[p]=p;						// passed in numerical order
					params=temp+1;						// skips end mark
					break;								// done
				}
				else
				{
					g_Log.Error("No matching delimiter in default parameter list",ERR_MISCODE);
					break;
				}
			}											// end optional param loop
		}												// end default list											
	}													// end declaration by number

	return 0;
}


//--------------------------------------------------------
// Macro invocation: grab parameters and check for errors
//--------------------------------------------------------
int CMacro::Invoke(STR label, STR params)
{
	int n=0,i;
	char* ptr;

	for(i=0;i<=35;i++)									// initialize
	{
		if(m_Param[i])
		{
			free(m_Param[i]);							// remove params from previous invocation (if any) 
			m_Param[i]=NULL;
		}
	}

	if((label)&&(label[0]))
		m_Label=_strdup(label);							// save label, if any
	else
		m_Label=NULL;

	while(params&&(*params))							// grab provided parameters
	{
		i=m_Order[n+1];									// get param index in order of appearance
		if(i==0) break;									// no more declared

		if(m_Sep[i]&&(ptr=strstr(params,m_Sep[i])))		// find first separator
		{
			*ptr=0;										// replace with end mark
			m_Param[i]=_strdup(params);					// save first parameter
			n++;										// count it
			params=ptr+strlen(m_Sep[i]);				// skip to next param
		}
		else
		{
			m_Param[i]=_strdup(params);					// copy to end of line
			n++;
			break;
		}
	}

	if(m_Param[0]) free(m_Param[0]);
	m_Param[0]=_strdup("1111");							// create dummy number
	sprintf(m_Param[0],"%d",n);							// number of parameters (decimal string)

	for(n=1;n<=35;n++)									// required params
	{
		i=m_Order[n];									// get param index in order of appearance
		if(i==0) break;									// no more

		if((!m_Param[i])||(!*m_Param[i]))				// no param provided upon invocation
		{
			if(m_Param[i])
			{
				free(m_Param[i]);						// delete empty string, if any
				m_Param[i]=NULL;
			}
			if((m_Default[i])&&(!*m_Default[i]))		// required and no default provided
			{
				g_Log.Error("Mandatory macro parameter missing",ERR_ENDLINE);	// error: missing parameter upon macro invocation
				return 1;								// abort with error
			}
			else if(m_Default[i])
				m_Param[i]=_strdup(m_Default[i]);
		}
	}

	m_Line=m_Body;										// start expansion from beginning
	m_LineNb=0;											// init line counter (for error messages)
	m_Invocations++;									// increment invocation counter
	return 0;											// ok
}

//--------------------------------------------------------
// Set macro parameter content (outside from invocation string)
//--------------------------------------------------------
void CMacro::SetParam(char name, STR content)
{
	int i;

	i=name-'0';											// get param index from name
	if(i>9) i-=7;										// if A-Z
	if((i<0)||(i>35)) return;							// ignore illegal names

	if(m_Param[i]) free(m_Param[i]);					// delete if previously assigned
	if(content) m_Param[i]=_strdup(content);			// assign new value
	else m_Param[i]=NULL;
}

//--------------------------------------------------------
// Get pointer to macro parameter 
//--------------------------------------------------------
STR CMacro::GetParam(char name)
{
	int i;

	i=name-'0';											// get param index from name
	if(i>9) i-=7;										// if A-Z
	if((i<0)||(i>35)) return NULL;						// ignore illegal names

	return m_Param[i];									// return ptr
}


//--------------------------------------------------------
// Macro expansion: fetch one line at a time
//--------------------------------------------------------
STR CMacro::NextLine()
{
	int i;
	char* old,*ptr;
	STR output=NULL;
	STR temp=NULL;

	if(!m_Line) return NULL;							// safety check (not invoked ?)

	for(ptr=old=m_Line;*ptr;old=ptr)					// scan macro body
	{
		temp=output;
		if(!(ptr=strpbrk(ptr,"%\n")))					// find a param name (a % char)
		{												// no more
			output=_strcata(temp,old);					// copy rest of string to output
			free(temp);
			break;										// exit loop
		}
		if(*ptr!='%')									// end of line mark
		{
			ptr++;										// skip /n
			output=_strcatap(temp,old,ptr);				// copy rest of string to output
			free(temp);
			break;
		}


		if(ptr[1]=='%')									// %% found: escape for actual % char
		{
			ptr++;										// skip the first %
			output=_strcatap(temp,old,ptr);				// append to output, upto first % sign inclusive
			free(temp);
			ptr++;										// skip the second %
		}
		else if(ptr[1]=='$')							// %$ means label on macro invocation line
		{
			temp=_strcatap(output,old,ptr);				// append to output, not including % 
			free(output);
			output=_strcata(temp,m_Label);				// copy label, if any
			free(temp);
			ptr+=2;										// skip the %$
		}
		else if(!strchr("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ",ptr[1]))
		{
			g_Log.Error("Illegal parameter % name in macro body",ERR_ENDLINE);
			break;
		}
		else
		{
			i=ptr[1]-0x30;								// get param index from name
			if(i>9) i-=7;								// if A-Z
			*ptr=0;										// insert endmark
			output=_strcata(temp,old);					// append to output, not including % 
			free(temp);
			*ptr='%';									// restore macro body
			if(m_Param[i])
			{
				temp=output;
				output=_strcata(temp,m_Param[i]);		// substitute parameter for its name
				free(temp);
			}
			ptr+=2;										// skip the %x
		}
	}
	m_Line=ptr;											// point at next line
	m_LineNb++;											// increment counter
	return output;										// return updated line
}

//--------------------------------------------------------
// Append line to macro body
//--------------------------------------------------------
STR CMacro::AppendLine(CSTR line)
{
	STR temp;

	temp=_strcata(m_Body,line);							// point at start of updated m_Body
	if(!temp) return m_Body;							// this is bad (malloc error), stay unchanged

	if(m_Body) free(m_Body);							// free previous copy
	m_Body=_strcata(temp,"\n");							// append line separator
	free(temp);											// housekeeping

	return m_Body;										// in case allocation failed: return NULL
}


///////////////////////////////////////////////////////////
// CCalltype class
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CCalltype::CCalltype()
{
	m_Name=NULL;
	m_pProlog=NULL;
	m_pEpilog=NULL;
	m_pCaller=NULL;
	m_Flags=0;
}

//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CCalltype::CCalltype(STR name)
{
	m_Name=_strdup(name);									// save name 
	m_pProlog=NULL;
	m_pEpilog=NULL;
	m_pCaller=NULL;
	m_Flags=0;
}

//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CCalltype::~CCalltype()
{
	if(m_Name) free(m_Name);
}

//--------------------------------------------------------
// Insert a macro into a chain
//--------------------------------------------------------
CMacro* CCalltype::Add(CMacro* pMacro, int type, STR name)
{
	CMacro* pMac;

	switch(type)
	{
	case 0:														// PROLOG
		m_pProlog=pMacro;
		return pMacro;
	case 1:														// CALLER
		if(m_pCaller==NULL)
		{														// none yet
			m_pCaller=pMacro;									// start chain
			return pMacro;
		}
		else													// there are others										
		{
			for(pMac=m_pCaller;;pMac=pMac->m_pNext)				// see if it already exists
			{
				if(strcmp(pMac->m_Name,name)==0)				// found it
					return pMac;
				if(pMac->m_pNext==NULL) break;					// no more, stay on last
			}
			pMac->m_pNext=pMacro;								// not found: append this one
			return pMacro;
		}
		break;
	case 2:														// EPILOG
		if(m_pEpilog==NULL)
		{														// none yet
			m_pEpilog=pMacro;									// start chain
			return pMacro;
		}
		else													// there are others										
		{
			for(pMac=m_pEpilog;;pMac=pMac->m_pNext)				// see if it already exists
			{
				if(strcmp(pMac->m_Name,name)==0)				// found it
					return pMac;
				if(pMac->m_pNext==NULL) break;					// no more, stay on last
			}
			pMac->m_pNext=pMacro;								// not found: append this one
			return pMacro;
		}
		break;
	}
	return NULL;
}

//--------------------------------------------------------
// Find a macro by name
//--------------------------------------------------------
CMacro* CCalltype::Find(STR name, int type)
{
	CMacro* pMac;

	switch(type)
	{
	case 0:														// PROLOG
		return m_pProlog;
	case 1:														// CALLER
		if(m_pCaller==NULL) return NULL;
		for(pMac=m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)		// see if it already exists
		{
			if(strcmp(pMac->m_Name,name)==0)					// found it
				return pMac;
		}
		return NULL;											// not found
	case 2:														// EPILOG
		if(m_pEpilog==NULL) return NULL;
		for(pMac=m_pEpilog;pMac!=NULL;pMac=pMac->m_pNext)	// see if it already exists
		{
			if(strcmp(pMac->m_Name,name)==0)				// found it
				return pMac;
		}
		return NULL;											// not found
	}
	return NULL;
}


