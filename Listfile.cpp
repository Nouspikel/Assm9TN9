#include <malloc.h>
#include <iostream.h>
#include <stdio.h>
#include <fstream.h>
#include <string.h>
#include "Defines.h"
//#include "Trees.h"
//#include "Labels.h"
//#include "Class.h"
//#include "Source.h"
//#include "Parser.h"
//#include "Macros.h"
//#include "Symbols.h"
#include "Listfile.h"

//extern CSymbols g_Symbols;

//////////////////////////////////////////////////////////
// CListfile class. Handles the log file
//////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CListfile::CListfile()
{
	m_SourceLine=NULL;
	m_CodeLine=NULL;
	m_AddressLine=NULL;
	m_SourceMax=999;
	m_SourceSize=72;
	m_SourceMargin=0;
	m_CodeMax=999;
	m_CodeSize=72;
	m_CodeMargin=18;
	m_ShowTag=1;
	m_ShowSegment=5;
	m_ShowMacro=2;
	m_ShowAddress=m_ShowCode=m_ShowSource=1;
	m_Sep1=m_Sep3='|';
	m_Sep0=':';
	m_Sep2=' ';
	}

//--------------------------------------------------------
// Constructor, with file name
//--------------------------------------------------------
CListfile::CListfile(char* filename)
{
	if((m_File)&&(m_File.is_open())) m_File.close();

	m_SourceLine=NULL;
	m_CodeLine=NULL;
	m_AddressLine=NULL;
	m_SourceMax=999;
	m_SourceSize=80;
	m_SourceMargin=0;
	m_CodeMax=999;
	m_CodeSize=60;
	m_CodeMargin=18;
	m_ShowTag=1;
	m_ShowSegment=5;
	m_ShowMacro=2;
	m_ShowAddress=m_ShowCode=m_ShowSource=1;
	m_Sep1=m_Sep3=' ';
	m_Sep0=':';
	m_Sep2=' ';

	m_File.open(filename,ios::out);
	if(!m_File)
	{
		cout << "Cannot open list file:" << filename << "\n";
		return;
	}
}


//--------------------------------------------------------
// Opens the file (if created with default constructor)
//--------------------------------------------------------
int CListfile::Open(char* filename,int append)
{
	if((m_File)&&(m_File.is_open())) m_File.close();

	if(append)
		m_File.open(filename,ios::app);					// open in append mode
	else
		m_File.open(filename,ios::out);					// open afresh

	if(!m_File)
	{
		cout << "Cannot open list file:" << filename << "\n";
		return 1;
	}
	return 0;
}

//--------------------------------------------------------
// Outputs memorized line(s)
//--------------------------------------------------------
void CListfile::Output()
{
	STR	ptr;
	int tot,size=0,old=0,i;

	if((!m_File)||(!m_File.is_open()))return;			// no file
	if((m_CodeLine==NULL)&&(m_SourceLine==NULL)) return;	// nothing to output

	if(m_AddressLine&&m_ShowAddress)					// output address
	{
		m_File.write(m_AddressLine,(int)strlen(m_AddressLine));	// output address field
	}

	if(m_ShowCode)										// output hexadecimal code
	{
		if(m_CodeLine)
		{
			old=(int)strlen(m_CodeLine);
			for(ptr=m_CodeLine,tot=min(m_CodeMax,old);tot>0;)
			{
				size=min((int)strlen(ptr),m_CodeSize);	// what's allowed on one line
				m_File.write(ptr,size);					// output one line
				tot=tot-size;
				ptr=ptr+size;
				if(tot>0)								// line is too long
				{
					m_File.put('\n');					// we need another line
					for(i=0;i<m_AddressSize-1;i++)
						m_File.put(' ');				// create margin
					if(m_Sep1) m_File.put(m_Sep1);		// append separator, if any
				}
			}
			free(m_CodeLine);							// start over
			m_CodeLine=NULL;
		}
		if(old>m_CodeMax)								// we truncated the line
		{
			m_File.write("...",3);						// indicate it
			size+=3;									// count elipsis size
		}
		old=0;
		if(size>m_CodeMargin)							// we passed the margin
		{
			m_File.write(" vv\n",4);					// indicate source is on next line
			size=-m_AddressSize;						// after standard margin
		}
		
		for(;size<m_CodeMargin;size++)
		{
			m_File.put(' ');							// pad rest of line with spaces
		}
		if(m_Sep3) m_File.put(m_Sep3);					// append separator
	}

	if(m_SourceLine&&m_ShowSource)						// output source line
	{
		old=(int)strlen(m_SourceLine);
		for(ptr=m_SourceLine,tot=min(m_SourceMax,old);tot>0;)
		{
			size=min((int)strlen(ptr),m_SourceSize);	// what's allowed on one line
			m_File.write(ptr,size);						// output one line
			tot=tot-size;
			ptr=ptr+size;
			if(tot>0)									// line is too long
			{
				m_File.put('\n');						// we need another line
				for(i=0;i<m_AddressSize+m_CodeMargin;i++)
					m_File.put(' ');					// create margin
				if(m_Sep3) m_File.put(m_Sep3);			// append separator, if any
			}
		}
		free(m_SourceLine);								// start over
		m_SourceLine=NULL;
		if(old>m_SourceMax)								// we truncated the line
			m_File.write("...",3);						// indicate it
		for(;size<m_SourceMargin;size++)
		{
			m_File.put(' ');							// pad rest of line with spaces
		}
	}
	m_File.put('\n');									// end of line
}

//--------------------------------------------------------
// Memorize source line
//--------------------------------------------------------
void CListfile::SourceLine(STR line, int pass, STR macro)
{
	if(pass<2) return;
	if(macro)
	{
		if(m_ShowMacro==0) return;						// don't show macros
		else if(m_ShowMacro>=2);						// show all
		else if((strcmp(macro,"CALL")==0)||(strcmp(macro,"NEW")==0)||(strcmp(macro,"DELETE")==0)||(strcmp(macro,"MOVE")==0)||(strcmp(macro,"RETURN")==0)||
			(strcmp(macro,"PASSPARAM")==0)||(strcmp(macro,"GETRETVAL")==0)||(strcmp(macro,"PUTRETVAL")==0)||(strcmp(macro,"IMMEDATA")==0)) return;
		else if(strncmp(macro,"$LOOP",5)==0) return;
	}

	Output();											// issue previous line
	m_SourceLine=_strcata(m_SourceLine,line,1);			// append current line
}

//--------------------------------------------------------
// Memorize code word in text form
//--------------------------------------------------------
void CListfile::CodeWord(int value, char tag)
{
	char buffer[10];

	if(m_ShowTag)
		sprintf(buffer,"%c%04X%c",tag,value,m_Sep2);	// generate hex string with tag
	else
		sprintf(buffer,"%04X%c",value,m_Sep2);			// generate hex string without tag
	m_CodeLine=_strcata(m_CodeLine,buffer,1);			// append to current
}

//--------------------------------------------------------
// Memorize address in text form (segment:offset)
//--------------------------------------------------------
void CListfile::Address(int offset, int segment)
{
	char buffer[20];

	switch(m_ShowSegment)
	{
	case 0:
	case 1:
		sprintf(buffer,"%04X%c",offset,m_Sep1);			// generate hex string for offset only
		m_AddressSize=4;
		break;
	case 2:
	case 3:
		if(m_Sep0)
		{
			sprintf(buffer,"%02X%c%04X%c",segment,m_Sep0,offset,m_Sep1);	// generate hex strings for segment (2 digits) and offset
			m_AddressSize=7;
		}
		else											// no segment-offset separator
		{
			sprintf(buffer,"%02X%04X%c",segment,offset,m_Sep1);	// generate hex strings for segment (2 digits) and offset
			m_AddressSize=6;
		}
		break;
	default:
		if(m_Sep0)
		{
			sprintf(buffer,"%04X%c%04X%c",segment,m_Sep0,offset,m_Sep1);	// generate hex strings for segment and offset
			m_AddressSize=9;
		}
		else											// no segment-offset separator
		{
			sprintf(buffer,"%04X%04X%c",segment,offset,m_Sep1);	// generate hex strings for segment and offset
			m_AddressSize=8;
		}
		break;
	}

	if(m_AddressLine) free(m_AddressLine);				// forget previous
	m_AddressLine=strdup(buffer);						// new version

	if(m_Sep1)	m_AddressSize++;						// count separator	
}

//--------------------------------------------------------
// Concatenates string, allocating new space
//--------------------------------------------------------
char* CListfile::_strcata(CSTR str1, CSTR str2, int del)
{
	STR str;
	size_t len=0;

	if((str1==NULL)&&(str2==NULL)) return NULL;			// safety check

	if(str1)len=strlen(str1);							// size of first string
	if(str2) len+=strlen(str2);							// size of second string
	
	str=(char *)malloc(len+1);							// allocate big enough buffer
	if (str==NULL) return NULL;							// allocation error
	
	str[0]=0;											// empty buffer
	if(str1) strcat(str,str1);							// concatenate both strings
	if(str2) strcat(str,str2);

	if((del&0x01)&&(str1)) free((void*)str1);			// delete objects if requested
	if((del&0x02)&&(str2)) free((void*)str2);

	return str;											// return new copy
}

//--------------------------------------------------------
// Output format set externally
//--------------------------------------------------------
void CListfile::SetFormat(int show,int segsep, int addrseg, int addrsep, int code1, int code2, int code3, int codetag, int wordsep, int codesep,int source1,int source2, int source3, int sourcemac)
{
	if(show>=0)											// what to display
	{
		m_ShowAddress=((show&0x01)!=0);					// break down flag word
		m_ShowCode=((show&0x02)!=0);
		m_ShowSource=((show&0x04)!=0);
	}

	if(segsep>=0) m_Sep0=(char)segsep;					// segment-offset separator (0=none)
	if(addrseg>=0) m_ShowSegment=addrseg;				// number of digits for segment number
	if(addrsep>=0) m_Sep1=(char)addrsep;				// separator at end of address

	if(code1>=0) m_CodeMargin=code1;					// code padding size (margin)
	if(code2>0) m_CodeSize=code2;						// max line size for code
	if(code3>0)	m_CodeMax=code3;						// total max for code
	if((code2==0)||(code3==0))m_ShowCode=0;				// size=0 means no code

	if(codetag>=0) m_ShowTag=codetag;					// 0/1 show tag for code
	if(wordsep>=0) m_Sep2=(char)wordsep;				// separator between code words
	if(codesep>=0) m_Sep3=(char)codesep;				// separator at end of code (0=none)

	if(source1>=0) m_SourceMargin=source1;				// source padding size
	if(source2>0) m_SourceSize=max(source1,source2);	// max line size for source
	if(source3>0) m_SourceMax=max(max(source1,source2),source3); // total max size for source
	if((source2==0)||(source3==0)) m_ShowSource=0;		// size=0 means no source

	if(sourcemac>=0) m_ShowMacro=sourcemac;				// show which macros

}
