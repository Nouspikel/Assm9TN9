#include <iostream.h>
#include <fstream.h>
#include <string.h>
#include <malloc.h>
#include <stdio.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"
#include "Logfile.h"
#include "Listfile.h"
#include "Objectfile.h"

extern CSymbols g_Symbols;
extern CLogfile g_Log;
extern CListfile g_List;
		
//////////////////////////////////////////////////////////
// CObjectfile class. Handles the output file
//////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CObjectfile::CObjectfile()
{
	m_pSegment=NULL;
	m_OutsegNb=SN_NONE;
	m_RecNb=1;
	m_ModuleName=_strdup("");
	m_NominalLen=80;
	m_RecLen=0;
	m_TagF=1;
	m_PadRec=0;
	m_PadChar=' ';
	m_AddCR=1;
	m_EndLine=_strdup("\n");
	m_Compressed=0;
	m_Numbered=0;
	m_RecMax=77;
}	

//--------------------------------------------------------
// Constructor, with file name
//--------------------------------------------------------
CObjectfile::CObjectfile(char* filename)
{
	m_pSegment=NULL;
	m_ModuleName=_strdup("");
	m_RecLen=0;
	m_OutsegNb=SN_NONE;
	m_RecNb=1;

	if((m_File)&&(m_File.is_open())) m_File.close();
		
	m_File.open(filename,ios::out);
	if(!m_File)
	{
		g_Log.Error("Cannot open output file",ERR_FATAL);
		return;
	}
}


//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CObjectfile::~CObjectfile()
{
}

//--------------------------------------------------------
// Opens the file (if created with default constructor)
//--------------------------------------------------------
int CObjectfile::Open(char* filename)
{
	if((m_File)&&(m_File.is_open())) m_File.close();

	m_pSegment=NULL;
	if(m_ModuleName) free(m_ModuleName);
	m_ModuleName=_strdup("");
	
	m_File.open(filename,ios::out);
	if(!m_File)
	{
		g_Log.Error("Cannot open output file",ERR_FATAL);
		return 1;
	}
	return 0;
}

//--------------------------------------------------------
// Issue header: segment names and sizes
//--------------------------------------------------------
void CObjectfile::Header()
{
	if(g_Symbols.Pass<2) return;									// just in case

	EncodeLabel('0',g_Symbols.pPSEG->m_Size,m_ModuleName,SN_PSEG);	// declare module name and size of PSEG

	TreeInorder(g_Symbols.Segments.m_pRoot,'M');					// declare all non-zero segments
}

//--------------------------------------------------------
// Issue footer: DEF and REF labels, final record (tag :)
//--------------------------------------------------------
void CObjectfile::Footer()
{
	if(g_Symbols.Pass<2) return;									// just in case

	TreeInorder(g_Symbols.Labels.m_pRoot,'5');				// issue DEF labels
	TreeInorder(g_Symbols.Labels.m_pRoot,'3');				// issue REF labels
	EncodeLabel(':',0,"ASM99 v1.0 c)2020 Th.Nouspikel");	// final copyright string
}

//--------------------------------------------------------
// Travel a tree in alphanumerical order  (cannot be a callback since it calls non-static functions)
//--------------------------------------------------------
void CObjectfile::TreeInorder(CAVLnode *t, int tag) 
{
	CLabel* pLabel;
	CSegment* pSegment;
	int segnum;

	if (t == NULL) return;
	TreeInorder(t->l,tag);									// travel previous branch

	switch(tag)
	{
	case 'M':												// segments		
		pSegment=(CSegment*) t->payload;					// get segment ptr			
		if(pSegment->m_Size==0) break;						// not used
		if(strcmp(pSegment->m_Name,"$PSEG")==0) break;		// don't do PSEG
		NextRec(4,6);										// make sure there's room
		OutputTag('M');										// output tag
		OutputWord(pSegment->m_Size);						// output size
		OutputString(pSegment->m_Name);						// output name
		OutputWord(pSegment->m_Number);						// output segment number
		break;
	case '5':												// DEF labels
		pLabel=(CLabel*) t->payload;
		if((pLabel->m_Flags&LF_DEF)==0) break;				// not a def label, skip it
		if(pLabel->m_pSegment==NULL) 						// immediate
		{
			NextRec(2,6);									// make sure there's room
			OutputTag('6');									// output tag
			OutputWord(pLabel->m_Value);					// output value
			OutputString(pLabel->m_Name);					// output name
		}
		else
		{
			switch(pLabel->m_pSegment->m_Number)			// check segment number
			{
			case SN_AORG:									// special case for AORG
			case SN_NONE:									// and no segment
				tag='6';
			case SN_PSEG:									// special case for PSEG (tag 5)
				NextRec(2,6);
				OutputTag(tag);
				OutputWord(pLabel->m_Value);
				OutputString(pLabel->m_Name);
			break;
			default:										// all other segments
				NextRec(4,6);
				OutputTag('W');
				OutputWord(pLabel->m_Value);
				OutputString(pLabel->m_Name);
				OutputWord(pLabel->m_pSegment->m_Number);	// include segment number
				break;
			}
		}
		break;
	case '3':												// REF labels
		pLabel=(CLabel*) t->payload;
		if(pLabel->m_Flags&LF_REF)
			tag='3';										// REF
		else if(pLabel->m_Flags&LF_SREF)
			tag='Y';										// SREF
		else break;											// not a ref label

		segnum=(pLabel->m_Value&VF_SEGMASK)>>16;			// get segment number for last ref in chain
		switch(segnum)										// check segment number
		{
		case SN_AORG:										// special case for AORG
		case SN_NONE:										// and no segment
		if(pLabel->m_Flags&LF_REF)
			tag='4';										// absolute REF tag
		else if(pLabel->m_Flags&LF_SREF)
			tag='V';										// absolute SREF tag
		case SN_PSEG:										// special case for PSEG (tag 3 or Y)
			NextRec(2,6);
			OutputTag(tag);			
			OutputWord(pLabel->m_Value);
			OutputString(pLabel->m_Name);
			break;
		default:											// all other segments
			NextRec(4,6);
			if(pLabel->m_Flags&LF_REF)
				OutputTag('X');								// segment REF tag
			else
				OutputTag('Z');								// segment SREF tag
			OutputWord(pLabel->m_Value);
			OutputString(pLabel->m_Name);
			OutputWord(segnum);								// include segment number
			break;
		}
		break;
	}

	TreeInorder(t->r,tag);									// travel next branch
}

//--------------------------------------------------------
// Encode a data word
//--------------------------------------------------------
void CObjectfile::EncodeWord(int value, int indata, int segment)
{
	if((indata==0)||(g_Symbols.pCurSeg->m_pDataseg==NULL))
	{
		indata=0;
		if(g_Symbols.pCurSeg->m_PC&0x0001)					// uneven address/offset
			EncodeByte(0,indata,SN_NONE);					// encode last byte plus a zero byte
	}
	else													// we're writing to data segment
	{
		if(g_Symbols.pCurSeg->m_pDataseg->m_PC&0x0001)		// uneven address/offset
			EncodeByte(0,indata,SN_NONE);					// encode last byte plus a zero byte
	}

	if(g_Symbols.Pass>1)									// which segment is it relative to ?
	{
		switch(segment&VF_SEGMASK)
		{
		case SN_NONE&VF_SEGMASK:							// no segment
		case SN_AORG&VF_SEGMASK:							// absolute address
			NextRec(2);
			OutputTag('B');
			OutputWord(value);
			g_List.CodeWord(value,'B',indata);
			break;
		case SN_PSEG&VF_SEGMASK:							// $PSEG-relative	
			NextRec(2);
			OutputTag('C');
			OutputWord(value);
			g_List.CodeWord(value,'C',indata);
			break;
		case SN_DATA:										// $DATA-relative	
			NextRec(2);
			OutputTag('T');
			OutputWord(value);
			g_List.CodeWord(value,'T',indata);
			break;
		default:											// all other segments
			NextRec(4);
			OutputTag('N');
			OutputWord(value);
			OutputWord(segment);
			g_List.CodeWord(value,'N',indata);
			break;
		}
	}

	if(indata==0)
		g_Symbols.pCurSeg->m_PC+=2;							// update counter
	else
		g_Symbols.pCurSeg->m_pDataseg->m_PC+=2;				// ditto in data segment

}

//--------------------------------------------------------
// Encode a data byte
//--------------------------------------------------------
void CObjectfile::EncodeByte(short value, int indata, int segment)
{
	CSegment *pSeg;

	if(!indata)												// where are we writing ?
		pSeg=g_Symbols.pCurSeg;								// code segment
	else						
		pSeg=g_Symbols.pCurSeg->m_pDataseg;					// associated data segment
	
	if(pSeg==NULL) return;

	if(g_Symbols.Pass>1)
	{
		if((pSeg->m_PC&0x0001)==0)							// even address/offset
		{
			pSeg->m_OldByte=value;							// memorize this byte
			pSeg->m_PC++;									// increment PC	by 1
			m_OldSegment=segment;							// remember for later
		}
		else												// second byte
		{
			pSeg->m_PC--;									// for EncodeWord()
			EncodeWord((value&0x00FF)+((pSeg->m_OldByte<<8)&0xFF00),indata,m_OldSegment);	// output 2 bytes as a word
			return;
		}
	}
	else													// first pass
		pSeg->m_PC++;										// increment PC	by 1
}


//--------------------------------------------------------
// Check whether PC must be re-issued
//--------------------------------------------------------
void CObjectfile::CheckPC(int segnum)
{
	if(g_Symbols.Pass<=1) return;							// not on first pass (we're not really writing)

	if(m_OutsegNb!=segnum)									// are we already writing to this segment ?
		EncodePC(segnum);									// no: we need to issue new PC value
}

//--------------------------------------------------------
// Write current address to file
//--------------------------------------------------------
void CObjectfile::EncodePC(int segnum)
{
	if(g_Symbols.pCurSeg->m_PC&0x0001)						// uneven address/offset
		EncodeByte(0,SN_NONE);								// encode last byte plus a zero byte	

	if(segnum==SN_NONE) segnum=g_Symbols.pCurSeg->m_Number;	// no segment number passed: used current one

	switch(segnum)
	{
	case SN_NONE:											// no segment
	case SN_AORG:											// absolute address
		NextRec(2);
		OutputTag('9');
		OutputWord(g_Symbols.pCurSeg->m_PC);
		break;
	case SN_PSEG:											// $PSEG-relative	
		NextRec(2);
		OutputTag('A');
		OutputWord(g_Symbols.pCurSeg->m_PC);
		break;
	case SN_DATA:											// $DATA-relative	
		NextRec(2);
		OutputTag('S');
		if(g_Symbols.pCurSeg->m_pDataseg)					// in associated data segment (VAR)
			OutputWord(g_Symbols.pCurSeg->m_pDataseg->m_PC);
		else												// in data segment itself
			OutputWord(g_Symbols.pCurSeg->m_PC);
		break;
	default:												// all other segments
		NextRec(4);
		OutputTag('P');
		OutputWord(g_Symbols.pCurSeg->m_PC);
		OutputWord(g_Symbols.pCurSeg->m_Number);
		break;
	}

	m_OutsegNb=segnum;										// remember where we're writing
}

//--------------------------------------------------------
// Encode a tagged value (tag 1 2 7 8 D)
//--------------------------------------------------------
void CObjectfile::EncodeValue(char tag, int value)
{
	if(g_Symbols.pCurSeg->m_PC&0x0001)						// uneven address/offset
		EncodeByte(0,SN_NONE);								// encode last byte plus a zero byte
	
	NextRec(2);
	OutputTag(tag);
	OutputWord(value);
}

//--------------------------------------------------------
// Encode two tagged values (tag E Q R)
//--------------------------------------------------------
void CObjectfile::Encode2Values(char tag, int value1, int value2)
{
	if(g_Symbols.pCurSeg->m_PC&0x0001)						// uneven address/offset
		EncodeByte(0,SN_NONE);								// encode last byte plus a zero byte
	
	NextRec(4);
	OutputTag(tag);
	OutputWord(value1);
	OutputWord(value2);
}

//--------------------------------------------------------
// Encode a label entry (DEF, REF or SREF), a segment (tag M), header or footer
//--------------------------------------------------------
void CObjectfile::EncodeLabel(char tag, int value, STR name, int segnum)
{
	int i;

	if(g_Symbols.pCurSeg->m_PC&0x0001)						// uneven address/offset
		EncodeByte(0,SN_NONE);								// encode last byte plus a zero byte	

	switch(tag)
	{
	case '0':												// header
		if(m_Compressed)
			OutputTag(0);
		else
			OutputTag('0');
		OutputWord(value);									// size of PSEG
		OutputString(name,8);								// module name (8 characters)
		break;	
	case 'M':												// segment declaration
		NextRec(4,6);										// make room if needed
		OutputTag(tag);				
		OutputWord(value);									// segment size
		OutputString(name);									// segment name
		OutputWord(segnum);									// segment number
		break;
	case '3':												// PSEG ref
	case '4':												// AORG ref
	case '5':												// PSEG def
	case '6':												// AORG def
	case 'V':												// PSEG sref
	case 'Y':												// AORG sref
		NextRec(2,6);
		OutputTag(tag);
		OutputWord(value);
		OutputString(name);
		break;
	case 'W':												// other segment def
	case 'X':												// other segment ref
	case 'Z':												// other segment sref
		NextRec(4,6);
		OutputTag(tag);
		OutputWord(value);
		OutputString(name);
		OutputWord(segnum);
		break;
	case 'I':												// module ID
		NextRec(0,8);
		OutputTag(tag);
		OutputString(name,8);
		break;
	case 'U':												// weird LOAD command
	case 'G':												// symbol table dump PSEG
	case 'H':												// symbol table dump AORG
	case 'J':												// symbol table dump other segments
	case 'K':												// external macro ref (?)
		NextRec(2,6);
		OutputTag(tag);
		OutputWord(0);
		OutputString(name);
		break;
	case ':':												// end of file 
		NextRec(0,80);
		OutputTag(tag);
		if(m_Numbered&&!m_Compressed)
			OutputString(name,m_RecMax+4);					// this line is not numbered, so 4 more chars to pad
		else
			OutputString(name,m_RecMax);					// 80 chars minus tag and end-of-line
		if(m_AddCR)											// add endline sequence
		{
			if(m_EndLine[0]==0)								// in case we want to add 0x00
				m_File.put('\0');							// put char 0 and skip the for loop
			for(i=0;m_EndLine[i];i++)
				m_File.put(m_EndLine[i]);					// add endline sequence
		}
		break;		
	}
}

//--------------------------------------------------------
// See if end of record reached, issue tag F and start next record with address
//--------------------------------------------------------
void CObjectfile::NextRec(int bytes, int chars)
{
	int i;
	char buf[18];

	if(m_Compressed)
	{
		if(m_RecLen+bytes+chars<m_RecMax) return;			// room enough
	}
	else
	{
		if(m_RecLen+(2*bytes)+chars<m_RecMax) return;		// room enough
	}

	if(m_TagF) 
		m_File.put('F');									// write F tag (end-of-record mark)  

	if(m_PadRec)
	{
		for(i=m_RecLen;i<m_RecMax;i++)						// pad the rest of the record
			m_File.put(m_PadChar);							// using padding char (normally space)
	}

	if(m_Numbered&&!m_Compressed)							// add record number at end of line (uncompressed only)
	{
		sprintf(buf, "%04d",m_RecNb);						// encode as a decimal number
		OutputString(buf,4);								// output a 4-digit decimal number
	}

	if(m_AddCR)												// add endline sequence
	{
		if(m_EndLine[0]==0)									// in case we want to add 0x00
			m_File.put('\0');								// put char 0 and skip the for loop
		for(i=0;m_EndLine[i];i++)
			m_File.put(m_EndLine[i]);						// add endline sequence
	}

	m_RecLen=0;												// start new record
	m_RecNb++;												// count it

	if(chars==0)											// not a label, we're isuing code
		EncodePC(m_OutsegNb);								// start next record with address in current segment
}

//--------------------------------------------------------
// Write tag to file
//--------------------------------------------------------
void CObjectfile::OutputTag(char tag)
{
	m_File.put(tag);										// write the tag
	m_RecLen++;												// count it
}

//--------------------------------------------------------
// Write data word to file
//--------------------------------------------------------
void CObjectfile::OutputWord(int value)
{
	char hexa[]="0123456789ABCDEF";
	int i;

	if(m_Compressed)
	{
		m_File.put((char)((value>>8)&0xFF));				// write number as 2 bytes
		m_File.put((char)(value&0xFF));
		m_RecLen+=2;										// count them
	}
	else
	{
		for(i=0;i<4;i++,value=value<<4)						// write number as 4 characters
			m_File.put(hexa[(value&0xF000)>>12]);
		m_RecLen+=4;										// count them
	}
}

//--------------------------------------------------------
// Output string to file
//--------------------------------------------------------
void CObjectfile::OutputString(STR str, int size)
{
	int i;

	for(i=0;(i<size)&&(str[i]);i++)							// copy name, upto size or endmark
		m_File.put(str[i]);

	for(;i<size;i++)
		m_File.put(' ');									// pad with spaces, if needed

	m_RecLen+=size;											// remaining space
}


//--------------------------------------------------------
// Close output file
//--------------------------------------------------------
void CObjectfile::Close()
{
	m_File.close();
	if(m_ModuleName) free(m_ModuleName);
}

//--------------------------------------------------------
// Set record format and end-of-line sequence
//--------------------------------------------------------
void CObjectfile::SetFormat(int reclen, int compressed, int tagF, int padrec, int padchar, int numbered, int addcr, STR endline)
{
	if(reclen>0) m_NominalLen=reclen;						// modify parameters to modify (-1 means no change)
	if(compressed>0) m_Compressed=(compressed!=0);
	if(tagF>0) m_TagF=(tagF!=0);
	if(padrec>0) m_PadRec=(padrec!=0);
	if(padchar>0) m_PadChar=(char)(padchar&0xFF);
	if(numbered>0) m_Numbered=(numbered!=0);
	if(addcr>0) m_AddCR=(addcr!=0);
	if(endline!=NULL)										// NULL means no change
	{
		free(m_EndLine);
		m_EndLine=_strdup(endline);
	}

	m_RecMax=m_NominalLen;									// calculate available space in record
	if(m_TagF) m_RecMax--;									// count 1 byte for tag F
	if(m_Numbered&&!m_Compressed) m_RecMax-=4;				// room for 4-digit record number (only in uncompressed mode)
	if(m_AddCR)												// end-of-line mark
	{
		if(m_EndLine[0]) m_RecMax--;						// 1 byte for 0x00 char
		m_RecMax-strlen(m_EndLine);							// otherwise, length of endline string
	}
}
