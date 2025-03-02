#include <malloc.h>
#include <iostream.h>
#include <stdio.h>
#include <fstream.h>
#include <string.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Class.h"
#include "Source.h"
#include "Parser.h"
#include "Macros.h"
#include "Symbols.h"
#include "Listfile.h"
#include "Logfile.h"

extern CSymbols g_Symbols;
extern CListfile g_List;
extern CLogfile g_Log;

//////////////////////////////////////////////////////////
// CListfile class. Handles the log file
//////////////////////////////////////////////////////////

// Table fields
	enum {LT_NONE,LT_NAME,LT_LONGNAME,LT_TYPE,LT_SIZE,LT_VALUE,LT_DIMS,LT_CLASS,LT_SEGMENT,LT_FLAGS,LT_NMEMBERS,LT_MEMBERS,LT_SPACE};
	enum {PT_NONE,PT_NAME,PT_LONGNAME,PT_WR,PT_SIZE,PT_VALUE,PT_ADDR,PT_OFFSET,PT_CLASS,PT_SEGMENT,PT_FLAGS,PT_USES,PT_CODESEG,PT_NPARAMS,PT_PARAMS,PT_SPACE};
	enum {CT_NONE,CT_NAME,CT_LONGNAME,CT_SIZE,CT_VALUE,CT_PARENT,CT_SEGMENT,CT_FLAGS,CT_NMEMBERS,CT_NPROCS,CT_NFRIENDS,CT_NIMPLEMENTS,CT_MEMBERS,CT_PROCS,CT_FRIENDS,CT_IMPLEMENTS,CT_SPACE};
	enum {MT_NONE,MT_NAME,MT_LONGNAME,MT_TYPE,MT_LINE,MT_INVOKED,MT_MINPAR,MT_MAXPAR,MT_NLINES,MT_GREEDY,MT_PARAMS,MT_SPACE};
	enum {ST_NONE,ST_NAME,ST_TYPE,ST_SIZE,ST_PC,ST_FLAGS,ST_NB,ST_DSEG,ST_NOBJECTS,ST_OBJECTS,ST_SPACE};
	enum {DT_NONE,DT_NAME,DT_SIZE,DT_FLAGS,DT_ALIGN,DT_DEMAND,DT_FORBID,DT_ALLOW,DT_DIMS,DT_MIN,DT_MAX,DT_STEP,DT_NMEMBERS,DT_MEMBERS,DT_SPACE};
	enum {TT_NONE,TT_NAME,TT_NCALLERS,TT_NPROLOGS,TT_NEPILOGS,TT_CALLERS,TT_PROLOGS,TT_EPILOGS,TT_SPACE};
	enum {AT_NONE,AT_NAME,AT_VALUE,AT_SPACE};

//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CListfile::CListfile()
{
	m_SourceLine=NULL;
	m_CodeLine=NULL;
	m_AddressLine=NULL;
	m_DataddrLine=NULL;
	m_Selected=NULL;
	m_SourceMax=999;
	m_SourceSize=72;
	m_SourceMargin=0;
	m_CodeMax=999;
	m_CodeSize=72;
	m_CodeMargin=18;
	m_ShowTag=1;
	m_ShowSegment=5;
	m_ShowMacro=2;
	m_ShowAddress=m_ShowCode=m_ShowSource=m_ShowLinenb=m_ShowFilename=m_ShowMacroline=m_ShowMacrofile=1;
	m_ShowFalseif=1;
	m_Sep1='|';
	m_Sep0=':';
	m_Sep2=' ';
	m_Sep3='|';
	m_Sep4=' ';
	m_SepM=':';
	m_SubHeader=NULL;
	m_SubHeader2=NULL;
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
	m_DataddrLine=NULL;
	m_Selected=NULL;
	m_SourceMax=999;
	m_SourceSize=80;
	m_SourceMargin=0;
	m_CodeMax=999;
	m_CodeSize=60;
	m_CodeMargin=18;
	m_ShowTag=1;
	m_ShowSegment=5;
	m_ShowMacro=2;
	m_ShowAddress=m_ShowCode=m_ShowSource=m_ShowLinenb=m_ShowFilename=m_ShowMacroline=m_ShowMacrofile=1;
	m_ShowFalseif=1;
	m_Sep1='|';
	m_Sep0=':';
	m_Sep2=' ';
	m_Sep3='|';
	m_Sep4=' ';
	m_SepM=':';
	m_SubHeader=NULL;
	m_SubHeader2=NULL;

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
	int tot,size=0,old=0,i,CRdone=0;

	if((!m_File)||(!m_File.is_open()))return;			// no file
	if((m_CodeLine==NULL)&&(m_SourceLine==NULL)) return;	// nothing to output

	if(m_Indata)
	{
		if(m_DataddrLine&&m_ShowAddress)					// output address
			m_File.write(m_DataddrLine,(int)strlen(m_DataddrLine));	// output address field
	}
	else
	{
		if(m_AddressLine&&m_ShowAddress)					// output address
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

	if(m_SourceLine)									// output source line
	{
		old=(int)strlen(m_SourceLine);
		CRdone=(m_SourceLine[old-1]=='\n');				// in case line ends with \n (as inside macros) 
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
	if(!CRdone) m_File.put('\n');						// end of line
}

//--------------------------------------------------------
// Memorize source line
//--------------------------------------------------------
void CListfile::SourceLine(STR line, int pass, STR macro, int falseif)
{
	char buffer[10];

	if(pass<2) return;
	Output();											// issue previous line
	if(falseif&&!m_ShowFalseif) return;
	if(macro)
	{
		if(m_ShowMacro==0) return;						// don't show macros
		else if(m_ShowMacro>=2);						// show all
		else if((strcmp(macro,"CALL")==0)||(strcmp(macro,"NEW")==0)||(strcmp(macro,"DELETE")==0)||(strcmp(macro,"MOVE")==0)||(strcmp(macro,"RETURN")==0)||
			(strcmp(macro,"PASSPARAM")==0)||(strcmp(macro,"GETRETVAL")==0)||(strcmp(macro,"PUTRETVAL")==0)||(strcmp(macro,"IMMEDATA")==0)) return;
		else if(strncmp(macro,"$LOOP",5)==0) return;
	}
	if(g_Symbols.pSource)								// if source is a file
	{
		if(m_ShowLinenb)								// show source line number
		{
			sprintf(buffer," %04d%c",g_Symbols.pSource->m_LineNb,(char)'a'+g_Symbols.SourceNb-1);		// encode line number
			m_SourceLine=_strcata(m_SourceLine,buffer,1);	// append it
			if((g_Symbols.pSource->m_LineNb==1)&&(m_ShowFilename))	// first line, show filename
			{
				m_SourceLine=_strcata(m_SourceLine,">>>\"",1);	// append >>>" 				
				m_SourceLine=_strcata(m_SourceLine,g_Symbols.pSource->m_Filename,1);	// append filename				
				m_SourceLine=_strcata(m_SourceLine,"\" ",1);	// append quotemark	and endline			
			}
			else if(g_Symbols.pCurMacro)					// if inside a macro
			{
				if(m_SepM)									// macro separator
				{
					sprintf(buffer,"%c",m_SepM);			// encode macro separator
					m_SourceLine=_strcata(m_SourceLine,buffer,1); // append it
				}
				if(m_ShowMacroline)
				{
					sprintf(buffer,"%04d",g_Symbols.pCurMacro->m_LineNb);
					m_SourceLine=_strcata(m_SourceLine,buffer,1);	// append macro line number			
				}
				if(m_Sep4)									// line number separator specified
				{
					sprintf(buffer,"%c",m_Sep4);			// encode it
					m_SourceLine=_strcata(m_SourceLine,buffer,1); // append it
				}
				if(m_ShowMacrofile&&g_Symbols.pCurMacro->m_LineNb==1)	// show macro source
				{
					m_SourceLine=_strcata(m_SourceLine,"-->\"",1);	// append >:>" 				
					m_SourceLine=_strcata(m_SourceLine,g_Symbols.pCurMacro->m_Filename,1);	// append filename				
					m_SourceLine=_strcata(m_SourceLine,"\":",1);	// append ":
					sprintf(buffer,"%04d",g_Symbols.pCurMacro->m_FileLine);
					m_SourceLine=_strcata(m_SourceLine,buffer,1);	// append source file line number			
				}
			}
			else											// not in a macro
			{
				if(m_ShowMacroline)							// macro line numbers are shown
				{
					if(m_SepM)
						m_SourceLine=_strcata(m_SourceLine,"     ",1); // 5 spaces to preserve alignment
					else
						m_SourceLine=_strcata(m_SourceLine,"    ",1); // 4 spaces if no separator
				}
				if(m_Sep4)									// separator specified
				{
					sprintf(buffer,"%c",m_Sep4);			// encode it
					m_SourceLine=_strcata(m_SourceLine,buffer,1); // append it
				}
			}
		}
	}
	if(m_ShowSource)
		m_SourceLine=_strcata(m_SourceLine,line,1);			// append current line
}

//--------------------------------------------------------
// Memorize code word in text form
//--------------------------------------------------------
void CListfile::CodeWord(int value, char tag, int indata)
{
	char buffer[10];

	if(m_ShowTag)
		sprintf(buffer,"%c%04X%c",tag,value&0xFFFF,m_Sep2);	// generate hex string with tag
	else
		sprintf(buffer,"%04X%c",value&0xFFFF,m_Sep2);	// generate hex string without tag
	m_CodeLine=_strcata(m_CodeLine,buffer,1);			// append to current

	m_Indata=indata;									// remember for address output
}

//--------------------------------------------------------
// Memorize address in text form (segment:offset)
//--------------------------------------------------------
void CListfile::Address(int offset, int segment, int dataseg)
{
	char buffer[20];
	int size=0;

	switch(m_ShowSegment)
	{
	case 0:
	case 1:
		sprintf(buffer,"%04X%c",offset&0xFFFF,m_Sep1);		// generate hex string for offset only
		size=4;
		break;
	case 2:
	case 3:
		if(m_Sep0)
		{
			sprintf(buffer,"%02X%c%04X%c",segment,m_Sep0,offset&0xFFFF,m_Sep1);	// generate hex strings for segment (2 digits) and offset
			size=7;
		}
		else											// no segment-offset separator
		{
			sprintf(buffer,"%02X%04X%c",segment,offset&0xFFFF,m_Sep1);	// generate hex strings for segment (2 digits) and offset
			size=6;
		}
		break;
	default:
		if(m_Sep0)
		{
			sprintf(buffer,"%04X%c%04X%c",segment,m_Sep0,offset&0xFFFF,m_Sep1);	// generate hex strings for segment and offset
			size=9;
		}
		else											// no segment-offset separator
		{
			sprintf(buffer,"%04X%04X%c",segment,offset&0xFFFF,m_Sep1);	// generate hex strings for segment and offset
			size=8;
		}
		break;
	}
	if(m_Sep1) size++;									// count separator	

	if(dataseg)											// data segment
	{
		if(m_DataddrLine) free(m_DataddrLine);			// forget previous
		m_DataddrLine=strdup(buffer);					// new version
		m_DataddrSize=size;
	}
	else												// code segment
	{
		if(m_AddressLine) free(m_AddressLine);			// forget previous
		m_AddressLine=strdup(buffer);					// new version
		m_AddressSize=size;
	}
}

/*/--------------------------------------------------------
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
}*/

//--------------------------------------------------------
// Set output format, called externally
//--------------------------------------------------------
void CListfile::SetFormat(int show,int segsep, int addrseg, int addrsep, int code1, int code2, int code3, int codetag, int wordsep, int codesep,int source1,int source2, int source3, int sourcemac, int sourcesep, int macrosep)
{
	if(show>=0)											// what to display
	{
		m_ShowAddress=((show&0x01)!=0);					// break down flag word
		m_ShowCode=((show&0x02)!=0);
		m_ShowSource=((show&0x04)!=0);
		m_ShowFalseif=((show&0x08)!=0);
		m_ShowLinenb=((show&0x10)!=0);
		m_ShowFilename=((show&0x20)!=0);
		m_ShowMacroline=((show&0x40)!=0);
		m_ShowMacrofile=((show&0x80)!=0);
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
	if(sourcesep>=0) m_Sep4=(char)sourcesep;			// separator at end of line number
	if(macrosep>=0) m_SepM=(char)macrosep;				// separator between line number and macro line
}


//--------------------------------------------------------
// Table builder: static function to travel a tree, called for each item --> generates one line in table
//--------------------------------------------------------
void CListfile::OutputItem(CAVLnode* pNode, int i)
{
	if(pNode->payload==NULL) return;

	switch(i)											// i contains the type of table
	{
	case 1:												// symbol table
		g_List.OutputSymbol((CLabel*)(pNode->payload),0);
		break;
	case 2:												// class table
		g_List.OutputClass((CLabel*)(pNode->payload));
		break;
	case 3:												// macro table
		g_List.OutputMacro((CMacro*)(pNode->payload),0);
		break;
	case 4:												// procedure table
		g_List.OutputProc((CLabel*)(pNode->payload),0);
		break;
	case 5:												// segment table
		g_List.OutputSegment((CSegment*)(pNode->payload));
		break;
	case 6:												// data type table
		g_List.OutputType((CType*)(pNode->payload));
		break;
	case 7:												// calling type table
		g_List.OutputCalltype((CCalltype*)(pNode->payload));
		break;
	case 8:												// alias table
		g_List.OutputAlias((STR)(pNode->key),(STR)(pNode->payload));
		break;
	}
}

//--------------------------------------------------------
// Helper for table builder: grab field modifiers. Format: (length,ps) p=padding char, s=separator
//--------------------------------------------------------
CValue CListfile::GetModifier(STR* pLine, int Default)
{
	CValue val;
	char c;

	val.Value=Default;									// set default values
	val.Flags=0x2020;

	if(**pLine!='(') return val;						// no modifier, return default
	(*pLine)++;											// else skip the (

	if(Default)											// 0 means no numeric value
	{
		val=EvalExpression(pLine,4);					// get numeric value
		val.Flags=0x2020;								// restore defaults
		if(**pLine==',') (*pLine)++;					// there is more, skip comma
	}

	if(**pLine!=')')
	{
		val.Flags=(int)**pLine;							// grab padding char
		(*pLine)++;										// skip it
		if(**pLine!=')')
		{
			c=**pLine;									// grab separator
			(*pLine)++;									// skip it
			if(c=='\\')									// escape char
			{
				c=**pLine;								// grab character
				(*pLine)++;								// skip it
				if(c=='t') c='\t';						// \t means tab
				else if(c=='n') c='\n';					// \n means newline
			}
			val.Flags|=((int)c)<<8;						// encode separator
		}
	}

	SkipSeps(pLine,") \t");								// skip end ) and whitespaces
	return val;	
}

//--------------------------------------------------------
// Output symbol table	SYMBOLS or MEMBERS
//--------------------------------------------------------
void CListfile::SymbolTable(STR* pLine, int subtable)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize,start,stop;
	CValue val;
	STR Fields[]={"","Name","Longname","Type","Size","Val","Dim","Class","Segment","Flags","Mb","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={LT_NAME,LT_LONGNAME,LT_TYPE,LT_SIZE,LT_VALUE,LT_DIMS,LT_CLASS,LT_SEGMENT,LT_FLAGS,LT_NMEMBERS,LT_NONE};
	int DefSizes[]={10,20,10,4,4,4,10,10,8,2,0};
	STR	DefHeader="Name      |Longname             Type       Size Val  Dims Class      Segment    Flags    Mb \n";

	m_Demand=0;
	m_Forbid=LF_PROC;									// preset filters to exclude procs
	m_Select=0;
	if(m_Selected) free(m_Selected);

	start=subtable*NFIELDS;								// in case of a subtable
	stop=start+NFIELDS;

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=start;s&&s[0]&&(i<stop);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=LT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"LONGNAME")==0)
		{
			m_Order[i]=LT_LONGNAME;	
			val=GetModifier(pLine,16);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"TYPE")==0)
		{
			m_Order[i]=LT_TYPE;
			val=GetModifier(pLine,8);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"VALUE")==0)
		{
			m_Order[i]=LT_VALUE;
			val=GetModifier(pLine,4);					// get modifiers, only padding and separator chars
			m_Size[i]=val.Value;						// will be 0
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SIZE")==0)
		{
			m_Order[i]=LT_SIZE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"DIMS")==0)
		{
			m_Order[i]=LT_DIMS;
			val=GetModifier(pLine,1);					
			m_Size[i]=(val.Value*5)-1;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"CLASS")==0)
		{
			m_Order[i]=LT_CLASS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SEGMENT")==0)
		{
			m_Order[i]=LT_SEGMENT;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FLAGS")==0)
		{
			m_Order[i]=LT_FLAGS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NMEMBERS")==0)
		{
			m_Order[i]=LT_NMEMBERS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MEMBERS")==0)
		{
			m_Order[i]=LT_MEMBERS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=LT_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)					//  pass number
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"INCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags, no default
			m_Demand|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"EXCLUDE")==0)					// filter: rejected flags
		{
			val=GetModifier(pLine,-1);					// get flags: no default
			m_Forbid|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=LT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<11;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(subtable)										// subtable
	{
		if(m_SubHeader) free(m_SubHeader);			
		if(doheader>0)
			m_SubHeader=strdup(Header);					// save default header
		else if(doheader<0)
			m_SubHeader=_strcata(UserHeader,"\n");		// save user-defined header
		else
			m_SubHeader=NULL;							// no sub header
	}
	else if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Labels.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,1);		// output all symbols in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one label
//--------------------------------------------------------
void CListfile::OutputSymbol(CLabel* pLab, int subtable)
{
	int i,j,size,minsize,domembers=0,start,stop;
	char buf[20];
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters
	CChain* pChain;

	start=subtable*NFIELDS;								// in case of a subtable
	stop=start+NFIELDS;
	if(!subtable)
	{
		if(m_Select&&m_Selected)						// selection by name requested
		{
			if((m_Select==1)&&(strstr(pLab->m_Name,m_Selected)==NULL)) return;	// no partial match
			else if((m_Select==2)&&(strcmp(pLab->m_Name,m_Selected)!=0)) return;	// no complete match
		}
		if(m_Demand&&((m_Demand&pLab->m_Flags)==0)) return;	// check filters
		if(m_Forbid&&((m_Forbid&pLab->m_Flags)!=0)) return;
	}

	for(i=start;i<stop;i++)								// requested fields
	{
		if(m_Order[i]==LT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// negative means no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])								// which field
		{
		case LT_NAME:									// minimal name
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pLab->m_Name));j++)
			{
				if(!strchr(Valid,pLab->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pLab->m_Name[j]);			// output label name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case LT_LONGNAME:								// name including decorations
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pLab->m_Name));j++)
				m_File.put(pLab->m_Name[j]);			// output full label name, including decorations
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case LT_TYPE:									// data type, if any
			if(size==0) break;
			j=0;
			if((pLab->m_pType!=NULL)&&(pLab->m_pType->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pLab->m_pType->m_Name));j++)
				m_File.put(pLab->m_pType->m_Name[j]);	// output type name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case LT_SIZE:									// size
			sprintf(buf,"%04X%c",pLab->m_Size,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case LT_VALUE:									// value
			sprintf(buf,"%04X%c",pLab->m_Value,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case LT_DIMS:									// dimensions
			sprintf(buf,"%04X",pLab->m_Dim[0]);			// always 1
			m_File.write(buf,strlen(buf));
			if(m_Size[i]>=5)							// list others if field size permits it 
			{
				sprintf(buf,"%c%04X",m_Pad[i],pLab->m_Dim[1]);
				m_File.write(buf,strlen(buf));
			}
			if(m_Size[i]>=10)
			{
				sprintf(buf,"%c%04X",m_Pad[i],pLab->m_Dim[2]);
				m_File.write(buf,strlen(buf));
			}
			if(m_Size[i]>=15)
			{
				sprintf(buf,"%c%04X",m_Pad[i],pLab->m_Dim[3]);
				m_File.write(buf,strlen(buf));
			}
			m_File.put(m_Sep[i]);
			break;
		case LT_CLASS:										// class, if member
			if(size==0) break;
			j=0;
			if((pLab->m_pClass!=NULL)&&(pLab->m_pClass->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pLab->m_pClass->m_Name));j++)
				m_File.put(pLab->m_pClass->m_Name[j]);	// output class name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case LT_SEGMENT:								// segment it belongs to
			if(size==0) break;
			j=0;
			if((pLab->m_pSegment!=NULL)&&(pLab->m_pSegment->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pLab->m_pSegment->m_Name));j++)
				m_File.put(pLab->m_pSegment->m_Name[j]); // output segment name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case LT_FLAGS:									// flags
			sprintf(buf,"%08X%c",pLab->m_Flags,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case LT_NMEMBERS:								// number of members (if any)
			if(pLab->m_pMembers) j=pLab->m_pMembers->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case LT_MEMBERS:								// list member subtable
			domembers=1;								// remember for later
			break;
		case LT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line

	if(domembers&&(pChain=pLab->m_pMembers))
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)				// * means default subheader
				m_File.write("Members:\n",9);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(;pChain;pChain=pChain->m_pNext)
		{
			if(pChain->m_pLabel) OutputSymbol(pChain->m_pLabel,1);
		}
	}
}

//--------------------------------------------------------
// Output procedure table
//--------------------------------------------------------
void CListfile::ProcTable(STR* pLine, int subtable)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize,start,stop;
	CValue val;
	STR Fields[]={"","Name","Longname","WR","Size","Val","Address","Offset","Class","Segment","Flags","Uses","Codeseg","NParams","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={PT_NAME,PT_LONGNAME,PT_WR,PT_SIZE,PT_VALUE,PT_ADDR,PT_OFFSET,PT_CLASS,PT_SEGMENT,PT_CODESEG,PT_FLAGS,PT_USES,PT_NPARAMS,PT_NONE};
	int DefSizes[]={10,20,4,4,4,4,4,10,10,10,8,4,2,0};
	STR	DefHeader="Name      |Longname             Wreg Size Val  Addr Offs Class      Segment    Codeseg    Flags    Uses NP \n";

	start=subtable*NFIELDS;								// in case of a subtable
	stop=start+NFIELDS;
	m_Select=0;
	if(m_Selected) free(m_Selected);

	m_Demand=LF_PROC;
	m_Forbid=0;											// preset filters to accept only procs

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=start;s&&s[0]&&(i<stop);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=PT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"LONGNAME")==0)
		{
			m_Order[i]=PT_LONGNAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"WR")==0)
		{
			m_Order[i]=PT_WR;
			val=GetModifier(pLine,4);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"VALUE")==0)
		{
			m_Order[i]=PT_VALUE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;					
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SIZE")==0)
		{
			m_Order[i]=PT_SIZE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"ADDR")==0)
		{
			m_Order[i]=PT_ADDR;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;						
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"OFFSET")==0)
		{
			m_Order[i]=PT_OFFSET;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"CLASS")==0)
		{
			m_Order[i]=PT_CLASS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SEGMENT")==0)
		{
			m_Order[i]=PT_SEGMENT;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"CODESEG")==0)
		{
			m_Order[i]=PT_CODESEG;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FLAGS")==0)
		{
			m_Order[i]=PT_FLAGS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=PT_SPACE;
			val=GetModifier(pLine,1);					
			m_Size[i]=val.Value;						
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"USES")==0)
		{
			m_Order[i]=PT_USES;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NPARAMS")==0)
		{
			m_Order[i]=PT_NPARAMS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PARAMS")==0)
		{
			m_Order[i]=PT_PARAMS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)					// pass number
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"INCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags, no default
			m_Demand|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"EXCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags: no default
			m_Forbid|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=PT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<14;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(subtable)										// subtable 2
	{
		if(m_SubHeader2) free(m_SubHeader2);			
		if(doheader>0)
			m_SubHeader2=strdup(Header);				// save default header
		else if(doheader<0)
			m_SubHeader2=_strcata(UserHeader,"\n");		// save user-defined header
		else
			m_SubHeader2=NULL;							// no subtable header
	}
	else if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Labels.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,4);		// output all symbols in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}

	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one proc
//--------------------------------------------------------
void CListfile::OutputProc(CLabel* pLab, int subtable)
{
	int i,j,size,minsize,start,stop,doparams=0;
	char buf[20];
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters
	CProc* pProc;
	CChain *pChain,*pChain1;

	start=subtable*NFIELDS;								// in case of a subtable
	stop=start+NFIELDS;

	if(!subtable)
	{
		if(m_Select&&m_Selected)						// selection by name requested
		{
			if((m_Select==1)&&(strstr(pLab->m_Name,m_Selected)==NULL)) return;	// no partial match
			else if((m_Select==2)&&(strcmp(pLab->m_Name,m_Selected)!=0)) return;	// no complete match
		}
		if(m_Demand&&((m_Demand&pLab->m_Flags)==0)) return;	// check filters
		if(m_Forbid&&((m_Forbid&pLab->m_Flags)!=0)) return;
	}

	pProc=(CProc*)pLab;

	for(i=start;i<stop;i++)
	{
		if(m_Order[i]==PT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case PT_NAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pLab->m_Name));j++)
			{
				if(!strchr(Valid,pLab->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pLab->m_Name[j]);			// output label name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case PT_LONGNAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pLab->m_Name));j++)
				m_File.put(pLab->m_Name[j]);			// output full label name, including decorations
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;										// workspace for BLWP procs
		case PT_WR: 
			sprintf(buf,"%04X%c",pProc->m_Wregs.Value,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_SIZE:									// size
			sprintf(buf,"%04X%c",pLab->m_Size,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_VALUE:									// location
			sprintf(buf,"%04X%c",pLab->m_Value,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_ADDR:									// for member procs: real address
			sprintf(buf,"%04X%c",pProc->m_Address,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_OFFSET:									// for member procs: offset in v-table
			sprintf(buf,"%04X%c",pProc->m_Offset,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_CLASS:									// for member procs: class it belongs to
			if(size==0) break;
			j=0;
			if((pLab->m_pClass!=NULL)&&(pLab->m_pClass->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pLab->m_pClass->m_Name));j++)
				m_File.put(pLab->m_pClass->m_Name[j]);	// output class name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case PT_SEGMENT:								// segment it belongs to
			if(size==0) break;
			j=0;
			if((pLab->m_pSegment!=NULL)&&(pLab->m_pSegment->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pLab->m_pSegment->m_Name));j++)
				m_File.put(pLab->m_pSegment->m_Name[j]); // output segment name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case PT_CODESEG:								// for member procs: segment where the code it (as v-table is in data segment)
			if(size==0) break;
			j=0;
			if((pProc->m_pCodeSeg!=NULL)&&(pProc->m_pCodeSeg->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pProc->m_pCodeSeg->m_Name));j++)
				m_File.put(pProc->m_pCodeSeg->m_Name[j]); // output segment name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case PT_FLAGS: 
			sprintf(buf,"%08X%c",pLab->m_Flags,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_USES: 
			sprintf(buf,"%04X%c",pProc->m_Uses,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_NPARAMS: 
			if(pProc->m_pParams) j=pProc->m_pParams->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case PT_PARAMS:									// list parameter subtable
			doparams=1;									// remember for later
			break;
		case PT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line

	if(doparams&&(pProc->m_pParams||pProc->m_pRetval))
	{
		for(pChain1=pProc->m_pParams;pChain1;pChain1=pChain1->m_pChain)	// in case there are several chains or parameters
		{
			if(m_SubHeader)
			{
				if(strcmp(m_SubHeader,"*\n")==0)		// * means default subheader
					m_File.write("Params:\n",8);
				else
					m_File.write(m_SubHeader,strlen(m_SubHeader));
			}
			for(pChain=pChain1;pChain;pChain=pChain->m_pNext)	// walk one chain
			{
				if(pChain->m_Name=="(");				// only on pass 1
				else if(pChain->m_pLabel) OutputSymbol(pChain->m_pLabel,1);	// output label
			}
		}
		if(pProc->m_pRetval)							// return value
		{
			if(m_SubHeader)
			{
				if(strcmp(m_SubHeader,"*\n")==0)		// * means default subheader
					m_File.write("Retval:\n",8);
				else
					m_File.write(m_SubHeader,strlen(m_SubHeader));
			}
			OutputSymbol(pProc->m_pRetval,1);
		}
	}
}

//--------------------------------------------------------
// Output class table
//--------------------------------------------------------
void CListfile::ClassTable(STR* pLine)
{

	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize;
	CValue val;
	STR Fields[]={"","Name","Longname","Size","Val","Parent","Segment","Flags","Mb","Procs","Implements","Friends","","","","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={CT_NAME,CT_LONGNAME,CT_SIZE,CT_VALUE,CT_PARENT,CT_SEGMENT,CT_FLAGS,CT_NMEMBERS,CT_NPROCS,CT_NIMPLEMENTS,CT_NFRIENDS,CT_NONE};
	int DefSizes[]={10,20,4,4,10,10,8,2,2,2,2,0};
	STR	DefHeader="Name      |Longname             Size Val  Baseclass  Segment    Flags    Mb Pr Im Fr \n";

	m_Demand=m_Forbid=0;								// reset filters
	m_Select=0;
	if(m_Selected) free(m_Selected);

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=0;s&&s[0]&&(i<NFIELDS);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=CT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"LONGNAME")==0)
		{
			m_Order[i]=CT_LONGNAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"VALUE")==0)					// address (offset in code segment)
		{
			m_Order[i]=CT_VALUE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;						
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SIZE")==0)					// size of data space
		{
			m_Order[i]=CT_SIZE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PARENT")==0)					// baseclass, if any
		{
			m_Order[i]=CT_PARENT;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SEGMENT")==0)					// segment it belongs to
		{
			m_Order[i]=CT_SEGMENT;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FLAGS")==0)					// flags
		{
			m_Order[i]=CT_FLAGS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NMEMBERS")==0)				// member variables
		{
			m_Order[i]=CT_NMEMBERS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NPROCS")==0)					// member procs
		{
			m_Order[i]=CT_NPROCS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NIMPLEMENTS")==0)				// interfaces it implements, if any
		{
			m_Order[i]=CT_NIMPLEMENTS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NFRIENDS")==0)				// friend functions, if any
		{
			m_Order[i]=CT_NFRIENDS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MEMBERS")==0)
		{
			m_Order[i]=CT_MEMBERS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PROCS")==0)
		{
			m_Order[i]=CT_PROCS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FRIENDS")==0)
		{
			m_Order[i]=CT_FRIENDS;
			val=GetModifier(pLine,1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"IMPLEMENTS")==0)
		{
			m_Order[i]=CT_IMPLEMENTS;
			val=GetModifier(pLine,1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=CT_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"INCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags, no default
			m_Demand=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"EXCLUDE")==0)					// filter: rejected flags
		{
			val=GetModifier(pLine,-1);					// get flags: no default
			m_Forbid=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=CT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<12;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Classes.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,2);		// output all classes in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one class
//--------------------------------------------------------
void CListfile::OutputClass(CLabel* pLab)
{
	int i,j,size,minsize;
	int domembers=0,doprocs=0,dofriends=0,doimplements=0;
	CClass* pClass;
	CChain* pChain;
	char buf[20];
	char sepfriends=' ';
	int titlefriends=0;
	char sepimplements=' ';
	int titleimplements=0;

	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters

	if((pLab->m_Flags&LF_CLASS)==0) return;				// not a class
	if(m_Select&&m_Selected)							// selection by name requested
	{
		if((m_Select==1)&&(strstr(pLab->m_Name,m_Selected)==NULL)) return;	// no partial match
		else if((m_Select==2)&&(strcmp(pLab->m_Name,m_Selected)!=0)) return;	// no complete match
	}

	if(m_Demand&&((m_Demand&pLab->m_Flags)==0)) return;	// check filters
	if(m_Forbid&&((m_Forbid&pLab->m_Flags)!=0)) return;
	pClass=(CClass*)pLab;

	for(i=0;i<NFIELDS;i++)
	{
		if(m_Order[i]==CT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case CT_NAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pLab->m_Name));j++)
			{
				if(!strchr(Valid,pLab->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pLab->m_Name[j]);			// output label name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case CT_LONGNAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pLab->m_Name));j++)
				m_File.put(pLab->m_Name[j]);			// output full label name, including decorations
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case CT_SIZE: 
			sprintf(buf,"%04X%c",pLab->m_Size,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_VALUE: 
			sprintf(buf,"%04X%c",pLab->m_Value,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_PARENT:									// parent class
			if(size==0) break;
			j=0;
			if((pClass->m_pBaseClass!=NULL)&&(pClass->m_pBaseClass->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pClass->m_pBaseClass->m_Name));j++)
				m_File.put(pClass->m_pBaseClass->m_Name[j]);	// output baseclass name
			}
			else
			{
				m_File.put('-');						// no base class
				j++;
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case CT_SEGMENT: 
			if(size==0) break;
			j=0;
			if((pLab->m_pSegment!=NULL)&&(pLab->m_pSegment->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pLab->m_pSegment->m_Name));j++)
				m_File.put(pLab->m_pSegment->m_Name[j]); // output segment name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case CT_FLAGS: 
			sprintf(buf,"%08X%c",pLab->m_Flags,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_NMEMBERS:								// number of data members
			if(pLab->m_pMembers) j=pLab->m_pMembers->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_NPROCS:								// number of proc members
			if(pClass->m_pMemberProcs) j=pClass->m_pMemberProcs->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_NIMPLEMENTS:							// number of interfaces implemented
			if(pClass->m_pImplements) j=pClass->m_pImplements->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_NFRIENDS:								// number of friend functions
			if(pClass->m_pFriends) j=pClass->m_pFriends->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case CT_MEMBERS:								// list member subtable
			domembers=1;								
			break;
		case CT_PROCS:									// list member procs subtable
			doprocs=1;								
			break;
		case CT_FRIENDS:								// list friend subtable
			dofriends=1;
			sepfriends=m_Sep[i];						// remember separator
			titlefriends=(m_Size[i]>0);					// negative size means no title
			break;
		case CT_IMPLEMENTS:								// list interfaces
			doimplements=1;								
			sepimplements=m_Sep[i];						// remember separator
			titleimplements=(m_Size[i]>0);				// negative size means no title
			break;
		case CT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line

	if(doimplements&&(pChain=pClass->m_pImplements))	// list interfaced implemented
	{
		if(titleimplements)
		{
			m_File.write("Implements:",11);				// output title
			m_File.put(sepimplements);					// add separator
		}
		for(;pChain;pChain=pChain->m_pNext)				// list names
		{
			if(pChain->m_pLabel&&pChain->m_pLabel->m_Name) m_File.write(pChain->m_pLabel->m_Name,strlen(pChain->m_pLabel->m_Name));
			m_File.put(sepimplements);					// add separator
		}
		if(sepimplements!='\n') m_File.put('\n');		// next line
	}

	if(domembers&&(pChain=pClass->m_pMembers))			// list member variables
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)				// * means default subheader
				m_File.write("Member variables:\n",18);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(;pChain;pChain=pChain->m_pNext)
		{
			if(pChain->m_pLabel) OutputSymbol(pChain->m_pLabel,1);	// subtable 1
		}
	}

	if(doprocs&&(pChain=pClass->m_pMemberProcs))		// list member procs
	{
		if(m_SubHeader2)
		{
			if(strcmp(m_SubHeader2,"*\n")==0)				// * means default subheader
				m_File.write("Member procs:\n",14);
			else
				m_File.write(m_SubHeader2,strlen(m_SubHeader2));
		}
		for(;pChain;pChain=pChain->m_pNext)
		{
			if(pChain->m_pLabel) OutputProc(pChain->m_pLabel,2);	// subtable 2
		}
	}

	if(dofriends&&(pChain=pClass->m_pFriends))			// list friend procs
	{
		if(titlefriends)
		{
			m_File.write("Friends:",8);					// output title
			m_File.put(sepfriends);						// add separator
		}
		for(;pChain;pChain=pChain->m_pNext)				// list names
		{
			if(pChain->m_Name) m_File.write(pChain->m_Name,strlen(pChain->m_Name));
			m_File.put(sepfriends);						// add separator
		}
		if(sepfriends!='\n') m_File.put('\n');			// next line
	}
}

//--------------------------------------------------------
// Output macro table
//--------------------------------------------------------
void CListfile::MacroTable(STR* pLine,int subtable)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize,start,stop;
	CValue val;
	STR Fields[]={"","Name","Longname","Type","Line","Invoked","Min","Max","Nlines","Greedy","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={MT_NAME,MT_LONGNAME,MT_TYPE,MT_LINE,MT_NLINES,MT_INVOKED,MT_MINPAR,MT_MAXPAR,MT_GREEDY,MT_NONE};
	int DefSizes[]={10,20,4,4,4,4,3,3,2,0};
	STR	DefHeader="Name      |Longname             Type Line Nlin Invo Mi Ma Greedy\n";

	start=subtable*NFIELDS;								// in case of a subtable
	stop=start+NFIELDS;
	m_Select=0;
	if(m_Selected) free(m_Selected);
	
	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=start;s&&s[0]&&(i<stop);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=MT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"LONGNAME")==0)
		{
			m_Order[i]=MT_LONGNAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"TYPE")==0)
		{
			m_Order[i]=MT_TYPE;
			val=GetModifier(pLine,5);					// get modifiers, only padding and separator chars
			m_Size[i]=val.Value;						// will be 0
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"LINE")==0)
		{
			m_Order[i]=MT_LINE;
			val=GetModifier(pLine,4);					// get modifiers, only padding and separator chars
			m_Size[i]=val.Value;						// will be 0
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NLINES")==0)
		{
			m_Order[i]=MT_NLINES;
			val=GetModifier(pLine,4);					// get modifiers, only padding and separator chars
			m_Size[i]=val.Value;						// will be 0
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"INVOKED")==0)
		{
			m_Order[i]=MT_INVOKED;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MINPAR")==0)
		{
			m_Order[i]=MT_MINPAR;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MAXPAR")==0)
		{
			m_Order[i]=MT_MAXPAR;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"GREEDY")==0)
		{
			m_Order[i]=MT_GREEDY;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PARAMS")==0)
		{
			m_Order[i]=MT_PARAMS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=MT_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=MT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<10;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(subtable)										// subtable
	{
		if(m_SubHeader) free(m_SubHeader);			
		if(doheader>0)
			m_SubHeader=strdup(Header);					// save default header
		else if(doheader<0)
			m_SubHeader=_strcata(UserHeader,"\n");		// save user-defined header
		else
			m_SubHeader=NULL;							// no sub header
	}
	else if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Macros.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,3);		// output all macros in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
}

//--------------------------------------------------------
// Output one macro 
//--------------------------------------------------------
void CListfile::OutputMacro(CMacro* pMac, int subtable)
{
	int i,j,size,minsize,nb,start,stop,doparams=0,titleparams=0;
	char c,separams=' ';
	char buf[20];
	char* ptr;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters

	if(m_Select&&m_Selected&&(subtable==0))					// selection by name requested
	{
		if((m_Select==1)&&(strstr(pMac->m_Name,m_Selected)==NULL)) return;	// no partial match
		else if((m_Select==2)&&(strcmp(pMac->m_Name,m_Selected)!=0)) return;	// no complete match
	}

	start=subtable*NFIELDS;								// in case of a subtable
	stop=start+NFIELDS;

	for(i=start;i<stop;i++)
	{
		if(m_Order[i]==MT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case MT_NAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pMac->m_Name));j++)
			{
				if(!strchr(Valid,pMac->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pMac->m_Name[j]);			// output macro name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case MT_LONGNAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pMac->m_Name));j++)
				m_File.put(pMac->m_Name[j]);			// output full macro name, including decorations
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case MT_TYPE:									// parameter passing type
			switch(pMac->m_Type)						
			{
			case 0:
				ptr="None";
				break;
			case 1:
				ptr="Num ";
				break;
			case 2:
				ptr="Name";
				break;
			}
			j=0;
			for(;j<min(size,4);j++)
				m_File.put(ptr[j]);						// output type name
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator */
			break;
		case MT_LINE: 
			sprintf(buf,"%04X%c",pMac->m_LineNb,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case MT_NLINES: 
			nb=pMac->GetInfo(-1);						// get number of lines
			sprintf(buf,"%04X%c",nb,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case MT_INVOKED: 
			sprintf(buf,"%04X%c",pMac->m_Invocations,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case MT_MINPAR:									// number of required parameters	
			sprintf(buf,"%02d%c",pMac->m_MinPar,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case MT_MAXPAR:									// total number of parameters
			sprintf(buf,"%02d%c",pMac->m_MaxPar,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case MT_GREEDY:									// greedy parameter
			if(pMac->m_Greedy<10)
				sprintf(buf,"%c",pMac->m_Greedy+0x30,m_Sep[i]);
			else
				sprintf(buf,"%c",pMac->m_Greedy+0x37,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case MT_PARAMS:									// list parameter subtable
			doparams=1;									// remember for later
			separams=m_Sep[i];							// remember separator
			titleparams=(m_Size[i]>0);					// negative size means no title
			break;
		case MT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line
	
	if(doparams&&pMac->m_Type)							// list parameters
	{
		if(titleparams)
		{
			m_File.write("Parameters:",11);				// output title
			m_File.put(separams);						// add separator
		}

		m_File.write("%0 ",3);							// %0 always exists
		ptr=pMac->GetParam('0');						// get number of params
		if(ptr) m_File.write(ptr,strlen(ptr));			// write it
		m_File.put(separams);							// add separator

		for(i=1;i<36;i++)								// list used parameters in order of appearance
		{
			if(c=pMac->GetInfo(i))						// get one param
			{
				sprintf(buf,"%%%c ",c);
				m_File.write(buf,strlen(buf));			// write it as %n
				
				ptr=pMac->GetParam(c,0);				// get param value
				if(ptr) m_File.write(ptr,strlen(ptr));	// write it
						
				ptr=pMac->GetParam(c,1);				// get default value
				if(ptr)
				{
					m_File.write(" <",2);				// written as <default>
					if(*ptr)
						m_File.write(ptr,strlen(ptr));	// write it
					m_File.put('>');
				}
			}
			else break;									// no more
			m_File.put(separams);						// add separator
		}
		if(separams!='\n') m_File.put('\n');			// next line
	}
}

//--------------------------------------------------------
// Output segment table
//--------------------------------------------------------
void CListfile::SegmentTable(STR* pLine)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize;
	CValue val;
	STR Fields[]={"","Name","Type","Size","PC","Flags","Nb","Dseg","NObjects","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={ST_NAME,ST_NB,ST_TYPE,ST_SIZE,ST_PC,ST_FLAGS,ST_DSEG,ST_NOBJECTS,ST_NONE};
	int DefSizes[]={10,2,4,4,4,8,10,4,0};
	STR	DefHeader="Name      |Nb Type Size PC   Flags    Dataseg    Nobj \n";

	m_Demand=m_Forbid=0;								// reset filters
	m_Select=0;
	if(m_Selected) free(m_Selected);

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=0;s&&s[0]&&(i<NFIELDS);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=ST_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"TYPE")==0)
		{
			m_Order[i]=ST_TYPE;
			val=GetModifier(pLine,4);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PC")==0)
		{
			m_Order[i]=ST_PC;
			val=GetModifier(pLine,4);					// get modifiers, only padding and separator chars
			m_Size[i]=val.Value;						// will be 0
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SIZE")==0)
		{
			m_Order[i]=ST_SIZE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"DSEG")==0)
		{
			m_Order[i]=ST_DSEG;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FLAGS")==0)					// flags
		{
			m_Order[i]=ST_FLAGS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NUMBER")==0)					// segment number
		{
			m_Order[i]=ST_NB;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NOBJECTS")==0)				// number of local objects to init
		{
			m_Order[i]=ST_NOBJECTS;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"OBJECTS")==0)					// list objects
		{
			m_Order[i]=ST_OBJECTS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=ST_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)					// pass number
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"INCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags, no default
			m_Demand|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"EXCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags: no default
			m_Forbid|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=ST_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<10;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Segments.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,5);		// output all segments in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one segment
//--------------------------------------------------------
void CListfile::OutputSegment(CSegment* pSeg)
{
	int i,j,size,minsize,dobjects=0;
	char buf[20];
	char* ptr;
	CChain* pChain;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters

	if(m_Select&&m_Selected)							// selection by name requested
	{
		if((m_Select==1)&&(strstr(pSeg->m_Name,m_Selected)==NULL)) return;	// no partial match
		else if((m_Select==2)&&(strcmp(pSeg->m_Name,m_Selected)!=0)) return;	// no complete match
	}

	if(m_Demand&&((m_Demand&pSeg->m_Flags)==0)) return;
	if(m_Forbid&&((m_Forbid&pSeg->m_Flags)!=0)) return;

	for(i=0;i<NFIELDS;i++)
	{
		if(m_Order[i]==ST_NONE) break;					// no more
		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case ST_NAME:									// segment name
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pSeg->m_Name));j++)
			{
				if(!strchr(Valid,pSeg->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pSeg->m_Name[j]);			// output label name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case ST_TYPE:									// segment type
			if(size==0) break;
			switch(pSeg->m_Flags&0x03)					// from flags
			{
			case 0:
				ptr="AORG";
				break;
			case 1:
				ptr="PSEG";
				break;
			case 2:
				ptr="CSEG";
				break;
			case 3:
				ptr="DSEG";
				break;
			}
			j=0;
			for(;j<min(size,4);j++)
				m_File.put(ptr[j]);						// output type name
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator */
			break;
		case ST_SIZE:									// segment size
			sprintf(buf,"%04X%c",pSeg->m_Size,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case ST_PC:										// current offset
			sprintf(buf,"%04X%c",pSeg->m_PC,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case ST_DSEG:									// associated data segment
			if(size==0) break;
			j=0;
			if((pSeg->m_pDataseg!=NULL)&&(pSeg->m_pDataseg->m_Name!=NULL))
			{
				for(;j<min(size,(int)strlen(pSeg->m_pDataseg->m_Name));j++)
				m_File.put(pSeg->m_pDataseg->m_Name[j]); // output segment name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case ST_FLAGS:									// segment flags
			sprintf(buf,"%08X%c",pSeg->m_Flags,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case ST_NB:										// segment number 
			sprintf(buf,"%02X%c",pSeg->m_Number,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case ST_NOBJECTS:								// number of objects to init
			sprintf(buf,"%04X%c",pSeg->m_Objects.Length()-1,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case ST_OBJECTS:								// list objects subtable
			dobjects=1;									// remember for later
			break;
		case ST_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line

	if(dobjects&&pSeg->m_Objects.m_pNext)
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)				// * means default subheader
				m_File.write("Init objects:\n",14);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(pChain=pSeg->m_Objects.m_pNext;pChain;pChain=pChain->m_pNext)	// walk chain
		{
			if(pChain->m_pLabel) OutputSymbol(pChain->m_pLabel,1);	// output label
		}
	}
}

//--------------------------------------------------------
// Output data type table
//--------------------------------------------------------
void CListfile::TypeTable(STR* pLine)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize;
	CValue val;
	STR Fields[]={"","Name","Size","Align","Flags","Demand","Forbid","Allow","Dim","Min","Max","Step","Mb","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={DT_NAME,DT_SIZE,DT_ALIGN,DT_FLAGS,DT_DEMAND,DT_FORBID,DT_ALLOW,DT_DIMS,DT_MIN,DT_MAX,DT_STEP,DT_NMEMBERS,DT_NONE};
	int DefSizes[]={10,4,8,8,8,8,4,4,4,4,2,0};
	STR	DefHeader="Name      |Size Algn Flags    Demand   Forbid   Allow    Dims Min  Max  Step Mb \n";

	m_Demand=m_Forbid=0;								// reset filters
	m_Select=0;
	if(m_Selected) free(m_Selected);

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=0;s&&s[0]&&(i<NFIELDS);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=DT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SIZE")==0)					// data size
		{
			m_Order[i]=DT_SIZE;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"ALIGN")==0)					// alignment
		{
			m_Order[i]=DT_ALIGN;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FLAGS")==0)					// flags
		{
			m_Order[i]=DT_FLAGS;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"DEMAND")==0)					// mandatory flags
		{	
			m_Order[i]=DT_DEMAND;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"FORBID")==0)					// incompatible flags
		{
			m_Order[i]=DT_FORBID;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"ALLOW")==0)					// compatible flags
		{
			m_Order[i]=DT_ALLOW;
			val=GetModifier(pLine,8);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"DIMS")==0)					// dimentions, if any
		{
			m_Order[i]=DT_DIMS;
			val=GetModifier(pLine,1);					
			m_Size[i]=(val.Value*5)-1;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MIN")==0)						// minimal value
		{
			m_Order[i]=DT_MIN;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;					
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MAX")==0)						// maximum value
		{
			m_Order[i]=DT_MAX;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;						
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"STEP")==0)					// step for value validation
		{
			m_Order[i]=DT_STEP;
			val=GetModifier(pLine,4);					
			m_Size[i]=val.Value;						
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NMEMBERS")==0)				// number of members, if any
		{
			m_Order[i]=DT_NMEMBERS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"MEMBERS")==0)					// list members, if any
		{
			m_Order[i]=DT_MEMBERS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=DT_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)					// pass number
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"INCLUDE")==0)					// filter: requested flags
		{
			val=GetModifier(pLine,-1);					// get flags, no default
			m_Demand|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"EXCLUDE")==0)					// filter: rejected flags
		{
			val=GetModifier(pLine,-1);					// get flags: no default
			m_Forbid|=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=DT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<12;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

		// Display results

	size=strlen(Header);
	if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Types.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,6);		// output all types in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one data type
//--------------------------------------------------------
void CListfile::OutputType(CType* pType)
{
	int i,j,size,minsize,domembers=0;
	char buf[20];
	CChain* pChain;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters

	if(m_Demand&&((m_Demand&pType->m_Demand)==0)) return;
	if(m_Forbid&&((m_Forbid&pType->m_Demand)!=0)) return;
	if(m_Select&&m_Selected)						// selection by name requested
	{
		if((m_Select==1)&&(strstr(pType->m_Name,m_Selected)==NULL)) return;	// no partial match
		else if((m_Select==2)&&(strcmp(pType->m_Name,m_Selected)!=0)) return;	// no complete match
	}

	for(i=0;i<NFIELDS;i++)
	{
		if(m_Order[i]==LT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case DT_NAME:									// name
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pType->m_Name));j++)
			{
				if(!strchr(Valid,pType->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pType->m_Name[j]);			// output label name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case DT_SIZE:									// data size
			sprintf(buf,"%04X%c",pType->m_Size,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_ALIGN:									// alignment
			sprintf(buf,"%04X%c",pType->m_Align,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_FLAGS:									// compatibility flags
			sprintf(buf,"%08X%c",pType->m_Compat,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_DEMAND:									// mandatory flags
			sprintf(buf,"%08X%c",pType->m_Demand,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_FORBID:									// rejected flags
			sprintf(buf,"%08X%c",pType->m_Forbid,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_ALLOW:									// compatible flags				
			sprintf(buf,"%08X%c",pType->m_Allow,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_DIMS:									// dimensions, if any
			sprintf(buf,"%04X",pType->m_Dim[0]);
			m_File.write(buf,strlen(buf));
			if(m_Size[i]>=5)
			{
				sprintf(buf,"%c%04X",m_Pad[i],pType->m_Dim[1]);
				m_File.write(buf,strlen(buf));
			}
			if(m_Size[i]>=10)
			{
				sprintf(buf,"%c%04X",m_Pad[i],pType->m_Dim[2]);
				m_File.write(buf,strlen(buf));
			}
			if(m_Size[i]>=15)
			{
				sprintf(buf,"%c%04X",m_Pad[i],pType->m_Dim[3]);
				m_File.write(buf,strlen(buf));
			}
			m_File.put(m_Sep[i]);
			break;
		case DT_MIN:									// minimum value
			sprintf(buf,"%04X%c",pType->m_Min,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_MAX:									// maximum value
			sprintf(buf,"%04X%c",pType->m_Max,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_STEP:									// step for value validation
			sprintf(buf,"%04X%c",pType->m_Step,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_NMEMBERS:								// number of members, if any
			if(pType->m_pMembers) j=pType->m_pMembers->Length();
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case DT_MEMBERS:								// list member subtable
			domembers=1;								// remember for later
			break;
		case DT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line

	if(domembers&&(pChain=pType->m_pMembers))
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)				// * means default subheader
				m_File.write("Members:\n",9);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(;pChain;pChain=pChain->m_pNext)
		{
			if(pChain->m_pLabel) OutputSymbol(pChain->m_pLabel,1);
		}
	}
}

//--------------------------------------------------------
// Output call type table
//--------------------------------------------------------
void CListfile::CalltypeTable(STR* pLine)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize;
	CValue val;
	STR Fields[]={"","Name","nCallers","nPrologs","nEpilogs","","","",""};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={TT_NAME,TT_NCALLERS,TT_NPROLOGS,TT_NEPILOGS,TT_NONE};
	int DefSizes[]={15,2,2,2,0};
	STR	DefHeader="Name           |nC nP nE \n";

	m_Select=0;
	if(m_Selected) free(m_Selected);

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=0;s&&s[0]&&(i<NFIELDS);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)
		{
			m_Order[i]=TT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NCALLERS")==0)				// number of caller macros
		{
			m_Order[i]=TT_NCALLERS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NPROLOGS")==0)				// number of prolog macros (max 1)
		{
			m_Order[i]=TT_NPROLOGS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"NEPILOGS")==0)				// number of epilog macros
		{
			m_Order[i]=TT_NEPILOGS;
			val=GetModifier(pLine,2);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"CALLERS")==0)					// list caller macros, if any
		{
			m_Order[i]=TT_CALLERS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PROLOGS")==0)					// list prolog macro (only 1), if any
		{
			m_Order[i]=TT_PROLOGS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"EPILOGS")==0)					// list epilog macros, if any
		{
			m_Order[i]=TT_EPILOGS;
			val=GetModifier(pLine,-1);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=TT_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)					// pass number
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=TT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<5;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		g_Symbols.Calltypes.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,7);		// output all types in tree
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one call type
//--------------------------------------------------------
void CListfile::OutputCalltype(CCalltype* pType)
{
	int i,j,size,minsize,doprologs=0,doepilogs=0,docallers=0;
	char buf[20];
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters
	CMacro* pMac;
	
	if(m_Select&&m_Selected)							// selection by name requested
	{
		if((m_Select==1)&&(strstr(pType->m_Name,m_Selected)==NULL)) return;	// no partial match
		else if((m_Select==2)&&(strcmp(pType->m_Name,m_Selected)!=0)) return;	// no complete match
	}

	for(i=0;i<NFIELDS;i++)
	{
		if(m_Order[i]==LT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case TT_NAME: 
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(pType->m_Name));j++)
			{
				if(!strchr(Valid,pType->m_Name[j])) break;	// stop at first invalid char
				m_File.put(pType->m_Name[j]);			// output label name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case TT_NCALLERS:								// number of caller macros
			if(pMac=pType->m_pCaller)
			{
				for(j=1;pMac->m_pNext;pMac=pMac->m_pNext) j++;
			}
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case TT_NPROLOGS:								// number of prolog macros (max 1)
			if(pMac=pType->m_pProlog)
			{
				for(j=1;pMac->m_pNext;pMac=pMac->m_pNext) j++;
			}
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case TT_NEPILOGS:								// number of epilog macros
			if(pMac=pType->m_pEpilog)
			{
				for(j=1;pMac->m_pNext;pMac=pMac->m_pNext) j++;
			}
			else j=0;
			sprintf(buf,"%02d%c",j,m_Sep[i]);
			m_File.write(buf,strlen(buf));
			break;
		case TT_CALLERS:								// list caller macros subtable
			docallers=1;								// remember for later
			break;
		case TT_PROLOGS:								// list prolog macro subtable
			doprologs=1;								// remember for later
			break;
		case TT_EPILOGS:								// list epilog macros subtable
			doepilogs=1;								// remember for later
			break;
		case TT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line

	if(docallers&&(pMac=pType->m_pCaller))
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)			// * means default subheader
				m_File.write("Callers:\n",9);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(;pMac;pMac=pMac->m_pNext)
		{
			OutputMacro(pMac,1);						// output subtable
		}
	}
	if(doprologs&&(pMac=pType->m_pProlog))
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)			
				m_File.write("Prolog:\n",8);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(;pMac;pMac=pMac->m_pNext)
		{
			OutputMacro(pMac,1);						// output subtable
		}
	}
	if(doepilogs&&(pMac=pType->m_pEpilog))
	{
		if(m_SubHeader)
		{
			if(strcmp(m_SubHeader,"*\n")==0)			
				m_File.write("Epilogs:\n",9);
			else
				m_File.write(m_SubHeader,strlen(m_SubHeader));
		}
		for(;pMac;pMac=pMac->m_pNext)
		{
			OutputMacro(pMac,1);						// output subtable
		}
	}
}

//--------------------------------------------------------
// Output alias table or string table
//--------------------------------------------------------
void CListfile::AliasTable(STR* pLine, int table)
{
	STR s;
	STR Header=NULL;
	STR UserHeader=NULL;
	int doheader=2;
	char underline=' ';
	char border=' ';
	int i,j,Pass=2,size,minsize;
	CValue val;
	STR Fields[]={"","Name","Value"};
	char Buf[80];
	char* ptr=Buf;
	int DefOrder[]={AT_NAME,AT_VALUE,AT_NONE};
	int DefSizes[]={10,20};
	STR	DefHeader="Name      |Value                 \n";

	m_Select=0;
	if(m_Selected) free(m_Selected);

	// Grab field names and characteristics

	SkipSeps(pLine," \t");
	s=GrabLabel(pLine);									// grab first field name
	for(i=0;s&&s[0]&&(i<NFIELDS);i++)					// field loop
	{
		if(strcmp(s,"NAME")==0)							// alias name (string to be replaced)
		{
			m_Order[i]=AT_NAME;	
			val=GetModifier(pLine,8);					// get modifiers, if any (length,ps) p=paddding char, s=separator
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"VALUE")==0)					// alias value (replacement string)
		{
			m_Order[i]=AT_VALUE;
			val=GetModifier(pLine,30);					
			m_Size[i]=val.Value;							
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"SPACE")==0)
		{
			m_Order[i]=AT_SPACE;
			val=GetModifier(pLine,1);					// get modifiers, if any 
			m_Size[i]=val.Value;						// remember result
			m_Pad[i]=(char)val.Flags&0x7F;
			m_Sep[i]=(char)(val.Flags>>8)&0x7F;
		}
		else if(strcmp(s,"PASS")==0)					// pass number
		{
			val=GetModifier(pLine,0x03);				// get pass number: 3 means both
			Pass=val.Value;
			i--;										// this does not count as a field
			SkipSeps(pLine," \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else if(strcmp(s,"SELECT")==0)					// pass number
		{
			i--;										// this does not count as a field
			if(**pLine=='(') (*pLine)++;				// skip the comma
			if(**pLine=='\'')							// single quotes mean partial match
				m_Select=1;
			else if(**pLine=='"')						// double quotes mean perfect match
				m_Select=2;
			m_Selected=GrabString(pLine,1);				// grab quoted string
			SkipSeps(pLine," \t)");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
		}
		else if(strcmp(s,"HEADER")==0)					// header options
		{
			doheader=1;									// default
			if(**pLine=='(')
			{
				(*pLine)++;								// skip the (
				if(**pLine=='0')
				{
					doheader=0;
					(*pLine)++;
				}
				else if(**pLine=='1')
				{
					doheader=1;
					(*pLine)++;
				}
				else if(strchr("\"'`",**pLine))			// quote mark
				{
					doheader=-1;						// user-proveided header
					UserHeader=GrabString(pLine,1);		// grab quoted string
				}
				if(**pLine==',')						// separators provided
				{
					(*pLine)++;							// skip the comma
					if(**pLine!=')')
					{
						underline=**pLine;				// char to underline header
						(*pLine)++;						// skip it
						if(**pLine!=')')
						{
							border=**pLine;				// char for table upper + lower borders
							(*pLine)++;					// skip it
						}
					}
				}
				else FindSeps(pLine,")");				// skip anything else
			}
			i--;										// this does not count as a field
			SkipSeps(pLine,") \t");
			free(s);
			s=GrabLabel(pLine);							// grab next field name
			continue;									// skip the rest
		}
		else 
		{
			g_Log.Error("Unknown field name in TABLE or SUBTABLE",ERR_BENIGN,1);
			break;
		}

		if(m_Size[i]>80) m_Size[i]=80;					// safety checks
		if(m_Size[i]<-80) m_Size[i]=-80;				
		if(m_Size[i]<0)									// no padding
		{
			minsize=0;									// no minimum size
			size=-m_Size[i];							// size is always positive
		}
		else if(m_Size[i]>0)
			size=minsize=m_Size[i];						// padding requested
		else											// size not provided
			size=minsize=(int)strlen(Fields[m_Order[i]]);	// will be field size

		ptr=Fields[m_Order[i]];
		for(j=0;j<min(size,(int)strlen(Fields[m_Order[i]]));j++,ptr++)
			Buf[j]=*ptr;								// create header name, if room enough
		for(;j<minsize;j++)
			Buf[j]=' ';									// pad with spaces if requested
		if(m_Sep[i])
			Buf[j++]=m_Sep[i];							// add separator if requested
		Buf[j]=0;										// end of string
		Header=_strcata(Header,Buf,1);					// memorize header

		SkipSeps(pLine," \t");
		free(s);
		s=GrabLabel(pLine);								// grab next field name
	}
	Header=_strcata(Header,"\n",1);						// add endmark

	m_Order[i]=AT_NONE;									// append endmark

	if(i==0)											// no field specified
	{
		for(i=0;i<3;i++)								// copy defaults
		{
			m_Order[i]=DefOrder[i];
			m_Size[i]=DefSizes[i];
			m_Pad[i]=' ';
			m_Sep[i]=' ';
		}
		m_Sep[0]='|';
		Header=strdup(DefHeader);						// default header
		if(doheader==2)									// frame it unless header is defined
		{
			border='=';
			underline='-';
		}
	}

	// Display results

	size=strlen(Header);
	if(((g_Symbols.Pass<2)&&(Pass&0x01))||((g_Symbols.Pass>1)&&(Pass&0x02)))	// main table
	{
		if(border>' ')									// upper border requested
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
		if(doheader>0)
		{
			m_File.write(Header,strlen(Header));		// display default header
		}
		else if((doheader<0)&&UserHeader)
		{
			m_File.write(UserHeader,strlen(UserHeader));	// display user-defined header
		}
		if(underline>' ')
		{
			for(i=0;i<size;i++) m_File.put(underline);	// underline header
			m_File.put('\n');
		}
		if(table==0)
			g_Symbols.Aliases.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,8);		// output all aliases in tree
		else
			g_Symbols.Strings.TravelTree(OutputItem,(CAVLnode*)TREE_ROOT,8);		// output all strings, same format
		if(border>' ')									// lower border
		{
			for(i=0;i<size;i++) m_File.put(border);		// output border char repeatedly
			m_File.put('\n');							// next line
		}
	}
	free(Header);
	Header=NULL;
}

//--------------------------------------------------------
// Output one call type
//--------------------------------------------------------
void CListfile::OutputAlias(STR Name, STR Value)
{
	int i,j,size,minsize;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters
	
	if(m_Select&&m_Selected)							// selection by name requested
	{
		if((m_Select==1)&&(strstr(Name,m_Selected)==NULL)) return;	// no partial match
		else if((m_Select==2)&&(strcmp(Name,m_Selected)!=0)) return;	// no complete match
	}

	for(i=0;i<NFIELDS;i++)
	{
		if(m_Order[i]==LT_NONE) break;					// no more

		size=m_Size[i];
		if(size>80) size=80;							// safety checks
		if(size<-80) size=-80;				
		if(size<0)										// no padding
		{
			minsize=0;
			size=-size;
		}
		else minsize=size;

		switch(m_Order[i])
		{
		case AT_NAME:									// initial name
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(Name));j++)
			{
				if(!strchr(Valid,Name[j])) break;		// stop at first invalid char
				m_File.put(Name[j]);					// output alias name
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case AT_VALUE:									// substitution string
			if(size==0) break;
			for(j=0;j<min(size,(int)strlen(Value));j++)
			{
				m_File.put(Value[j]);					// output alias value
			}
			for(;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		case AT_SPACE:									// spacing
			for(j=0;j<minsize;j++)
				m_File.put(m_Pad[i]);					// pad if requested
			if(m_Sep[i])
				m_File.put(m_Sep[i]);					// add separator
			break;
		}
	}
	m_File.put('\n');									// next line
}

