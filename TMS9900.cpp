	
////////////////////////////////////////////////////////////////////////////////////////////
// Implementation file for CTMS9900
// ------------------------------
// Implements the CTMS9900 assembler object, which handles the 9900 assembly language
// 
///////////////////////////////////////////////////////////////////////////////////////////
#include <string.h>
#include <malloc.h>
#include <stdio.h>
#include <iostream.h>
#include <fstream.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"
#include "Logfile.h"
#include "Objectfile.h"
#include "TMS9900.h"

extern CSymbols g_Symbols;
extern CObjectfile g_Output;
extern CLogfile g_Log;

//--------------------------------------------------------
// Constructor
//--------------------------------------------------------
CTMS9900::CTMS9900()
{
	STR Opcodes[]={
			"A",   "AB",  "ABS", "AI",  "ANDI","B",   "BL",  "BLWP","C",  "CB",  "CI", "CKOF",
			"CKON","CLR", "COC", "CZC", "DEC", "DECT","DIV", "IDLE","INC","INCT","INV", "JEQ",
			"JGT", "JH",  "JHE", "JL",  "JLE", "JLT", "JMP", "JNC", "JNE","JNO", "JOC", "JOP",
			"LDCR","LI",  "LIMI","LREX","LWPI","MOV", "MOVB","MPY", "NEG","ORI", "RSET","RTWP",
			"S",   "SB",  "SBO", "SBZ", "SETO","SLA", "SOC", "SOCB","SRA","SRC", "SRL", "STCR",
			"STST","STWP","SWPB","SZC", "SZCB","TB",  "X",  "XOP", "XOR"};
	int Values[]={
			0x0001A000,0x0001B000,0x00060740,0x00080220,0x00080240,0x000D0440,0x000D0680,0x000D0400,0x00018000,0x00019000,0x00080280,0x000703C0,
			0x000703A0,0x000604C0,0x00032000,0x00032400,0x00060600,0x00060640,0x00093C00,0x00070340,0x00060580,0x000605C0,0x00060540,0x00021300,
			0x00021500,0x00021B00,0x00021400,0x00021A00,0x00021200,0x00021100,0x00021000,0x00021700,0x00021600,0x00021900,0x00021800,0x00021C00,
			0x00043000,0x00080200,0x000A0300,0x000703E0,0x000A02E0,0x0001C000,0x0001D000,0x00093800,0x00060500,0x00080260,0x00070360,0x00070380,
			0x00016000,0x00017000,0x000C1D00,0x000C1E00,0x00060700,0x00050A00,0x0001E000,0x0001F000,0x00050800,0x00050B00,0x00050900,0x00043400,
			0x000B02C0,0x000B02A0,0x000606C0,0x00014000,0x00015000,0x000C1F00,0x00060480,0x00092C00,0x00032800};
	
	m_Opcodes.create_balanced((STR*)&Opcodes,(PTR*)&Values,0,68);	// preset tree with legal opcodes
}

//--------------------------------------------------------
// Check if opcode exists
//--------------------------------------------------------
CAVLnode* CTMS9900::FindOpcode(STR opcode)
{
	return  m_Opcodes.find(opcode);							// done by fct as tree is private
}

//--------------------------------------------------------
// Assemble opcode			
//--------------------------------------------------------
int CTMS9900::Assemble(int value,STR* pLine)
{
	int op,type,size,cnt,reg,seg;
	CValue val,val2;

	op=(value&0x0000FFFF);
	type=(value&0x000F0000)>>16;

	if(g_Symbols.Pass==1)									// first pass: calculate addresses
	{
		switch(type)
		{

		case 7:												// no operand
		case 12:											// CRU bits (SBO SBZ TB)
		case 2:												// jumps
		case 5:												// register,count (shifts)
		case 11:											// register only (STST STWP)
			g_Symbols.pCurSeg->m_PC+=2;						// update PC
			break;
		case 10:											// immediate only (LIMI LWPI)
		case 8:												// register,immediate
			g_Symbols.pCurSeg->m_PC+=4;						// update PC
			break;
		case 6:												// global
		case 13:											// global branch (B BL BLWP)
		case 3:												// global,register
		case 4:												// global,bits (LDCR STCR)
		case 9:												// special (DIV MPY XOP)
			size=OperandSize(pLine);
			g_Symbols.pCurSeg->m_PC+=size+2;				// update PC
			break;
		case 1:												// 2 global operands
			size=OperandSize(pLine);
			FindSeps(pLine,",");
			SkipSeps(pLine,",");
			size+=OperandSize(pLine);
			g_Symbols.pCurSeg->m_PC+=size+2;				// update PC
			break;
		}
	}
	else													// second pass; generate code
	{
		g_Output.CheckPC(g_Symbols.pCurSeg->m_Number);		// see if need to encode PC
		switch(type)										// opcode encoding format
		{
		case 1:												// 2 global operands
			val=GetGlobal(pLine);							// get source address
			SkipSeps(pLine,",");							// find the comma
			if((op==0x8000)||(op==0x9000))					// C and CB only
				val2=GetGlobal(pLine,0);					// destination address is read-only
			else
				val2=GetGlobal(pLine,1);					// get destination address
			g_Output.EncodeWord(op|((val2.Flags>>2)&0x0FC0)|((val.Flags>>8)&0x003F));
			if((val.Flags&VF_MODEMASK)==VF_SYMBOLIC)		// source is symbolic address
			{
				seg=val.Flags&VF_SEGMASK;					// source segment
				if((g_Symbols.pCurSeg->m_Number!=seg)&&(seg!=SN_NONE)&&(seg!=SN_AORG)&&(seg!=SN_PSEG)&&(seg!=SN_DATA)&&((!g_Symbols.pCurSeg->m_pDataseg)||(seg!=g_Symbols.pCurSeg->m_pDataseg->m_Number)))	// check destination segment
					g_Log.Error("Accessing data in a different segment may not work",ERR_WARNING);
				g_Output.EncodeWord(val.Value,0,seg);		// encode source address
			}
			if((val2.Flags&VF_MODEMASK)==VF_SYMBOLIC)		// destination is symbolic address
			{
				seg=val2.Flags&VF_SEGMASK;					// source segment
				if((g_Symbols.pCurSeg->m_Number!=seg)&&(seg!=SN_NONE)&&(seg!=SN_AORG)&&(seg!=SN_PSEG)&&(seg!=SN_DATA)&&((!g_Symbols.pCurSeg->m_pDataseg)||(seg!=g_Symbols.pCurSeg->m_pDataseg->m_Number)))	// check destination segment
					g_Log.Error("Accessing data in a different segment may not work",ERR_WARNING);
				if((val2.Flags&VF_CONST)&&(op!=0x8000)&&(op!=0x9000))	// C and CB do not modify destination
					g_Log.Error("Modifying a constant",ERR_WARNING);
				g_Output.EncodeWord(val2.Value,0,seg);		// encode source address
			}
			break;
		case 12:											// CRU bits (SBO SBZ TB)
			if(g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Uses&0x1000)==0)
				g_Log.Error("R12 not declared for use in this PROC",ERR_BENIGN);
			val=EvalExpression(pLine,1);					// get bit number
			g_Output.EncodeWord(op|(val.Value&0x00FF));		// encode it
			break;
		case 2:												// jumps 
			val=EvalExpression(pLine,4);
			if(g_Symbols.pCurSeg->m_Number&VF_SEGMASK!=(val.Flags&VF_SEGMASK))	// sanity check
				g_Log.Error("Can't jump to a different segment",ERR_MISCODE);
			if(((val.Value&0xFFFF)-(g_Symbols.pCurSeg->m_PC+2)>254)||((g_Symbols.pCurSeg->m_PC+2)-(val.Value&0xFFFF)>256))
				g_Log.Error("Jump out of range",ERR_MISCODE);
			cnt=((val.Value&0xFFFF)-(g_Symbols.pCurSeg->m_PC+2))>>1;	// calculate displacement in words
			g_Output.EncodeWord(op|(cnt&0x00FF));			// encode it
			break;
		case 9:												// special (DIV MPY XOP)
		case 3:												// global,register (COC CZC XOR)
			val=GetGlobal(pLine);							// get source address
			SkipSeps(pLine,",");
			if((op==0x2800)||(op==0x3800)||(op==0x3C00))	// DIV, MPY and XOR
				reg=GetRegister(pLine,1);					// get destination register
			else
				reg=GetRegister(pLine,0);					// register is read only
			if(g_Symbols.pCurProc&&(op==0x3800)&&((g_Symbols.pCurProc->m_Uses&(0x0001<<(reg+1)))==0))	// MPY only
				g_Log.Error("Adjacent register not declared for use in this PROC",ERR_WARNING);
			if(g_Symbols.pCurProc&&(op==0x3C00)&&((g_Symbols.pCurProc->m_Uses&(0x0001<<(reg+1)))==0))	// DIV only
				g_Log.Error("Adjacent register not declared for use in this PROC",ERR_WARNING);
			g_Output.EncodeWord(op|((reg&0x0F)<<6)|((val.Flags>>8)&0x003F));	// encode opcode + registers + mode + reg
			if((val.Flags&VF_MODEMASK)==VF_SYMBOLIC)		// symbolic address
			{
				seg=(val.Flags&VF_SEGMASK);					// source segment
				if((g_Symbols.pCurSeg->m_Number!=seg)&&(seg!=SN_NONE)&&(seg!=SN_AORG)&&(seg!=SN_PSEG)&&(seg!=SN_DATA)&&((!g_Symbols.pCurSeg->m_pDataseg)||(seg!=g_Symbols.pCurSeg->m_pDataseg->m_Number)))	// check destination segment
					g_Log.Error("Accessing data in a different segment may not work",ERR_WARNING);
				g_Output.EncodeWord(val.Value,0,seg);		// encode source address
			}
			break;
		case 4:												// global,bits (STCR LDCR)
			if(g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Uses&0x1000)==0)
				g_Log.Error("R12 not declared for use in this PROC",ERR_BENIGN);
			val=GetGlobal(pLine);							// get address
			SkipSeps(pLine,",");
			val2=EvalExpression(pLine,4);					// get count
			if(val2.Value>16)
				g_Log.Error("CRU operations cannot handle more than 16 bits",ERR_MISCODE);
			g_Output.EncodeWord(op|((val2.Value&0x0F)<<6)|((val.Flags>>8)&0x003F));	// encode opcode + count + mode + reg
			if((val.Flags&VF_MODEMASK)==VF_SYMBOLIC)		// source is symbolic address
			{
				seg=val.Flags&VF_SEGMASK;					// source/destination segment
				if((g_Symbols.pCurSeg->m_Number!=seg)&&(seg!=SN_NONE)&&(seg!=SN_AORG)&&(seg!=SN_PSEG)&&(seg!=SN_DATA)&&((!g_Symbols.pCurSeg->m_pDataseg)||(seg!=g_Symbols.pCurSeg->m_pDataseg->m_Number)))	// check destination segment
					g_Log.Error("Accessing data in a different segment may not work",ERR_WARNING);
				if((val.Flags&VF_CONST)&&(op!=0x3000))		// LDCR does not modify destination
					g_Log.Error("Modifying a constant",ERR_WARNING);
				g_Output.EncodeWord(val.Value,0,seg);		// encode source address
			}
			break;
		case 5:												// register,count (shifts)
			reg=GetRegister(pLine,1);						// get register (both source and dest)
			SkipSeps(pLine,",");
			val=EvalExpression(pLine,4);					// get count
			if(val.Value>15)
				g_Log.Error("Cannot shift by more than 15 bits",ERR_MISCODE);			
			g_Output.EncodeWord(op|((val.Value<<4)&0x00F0)|(reg&0x000F));	// encode opcode + count + register
			break;
		case 13:											// 1 address operand (B BL BLWP) 
			val=GetGlobal(pLine);
			SkipSeps(pLine,",");
			g_Output.EncodeWord(op|((val.Flags>>8)&0x003F));	// encode opcode + registers + mode + reg
			if((val.Flags&VF_MODEMASK)==VF_SYMBOLIC)		// symbolic address
			{
				seg=val.Flags&VF_SEGMASK;					// destination segment
				if((g_Symbols.pCurSeg->m_Number!=seg)&&(seg!=SN_AORG)&&(seg!=SN_NONE)&&(seg!=SN_PSEG)&&(seg!=SN_BLANK))	// check destination segment
					g_Log.Error("Branching directly to a different segment may not work",ERR_WARNING);
				g_Output.EncodeWord(val.Value,0,seg);		// encode source address
			}
			if(op==0x0680)									// for BL only
			{
				if(g_Symbols.pCurProc&&((g_Symbols.pCurProc->m_Uses&0x0800)==0))	
					g_Log.Error("R11 not declared for use in this PROC",ERR_WARNING);
				if(val.pLabel)								// destination passed as a label
				{
					if((val.pLabel->m_Flags&LF_PROC)&&g_Symbols.pCurProc)	// check register use
					{
						g_Symbols.pCurProc->m_NestedUse|=((CProc*)val.pLabel)->m_NestedUse;	// cumul nested registers
						if(g_Symbols.pCurProc->m_Uses&((CProc*)val.pLabel)->m_NestedUse)
							g_Log.Error("BL call may overwrite registers used by current PROC",ERR_WARNING);
					}
				}
			}
			break;
		case 6:												// 1 global operand
			val=GetGlobal(pLine,(op!=0x0480));				// X does not write 
			SkipSeps(pLine,",");
			g_Output.EncodeWord(op|((val.Flags>>8)&0x003F));	// encode opcode + registers + mode + reg
			if((val.Flags&VF_MODEMASK)==VF_SYMBOLIC)		// symbolic address
			{
				seg=val.Flags&VF_SEGMASK;					// destination segment
				if((g_Symbols.pCurSeg->m_Number!=seg)&&(seg!=SN_NONE)&&(seg!=SN_AORG)&&(seg!=SN_PSEG)&&(seg!=SN_DATA)&&((!g_Symbols.pCurSeg->m_pDataseg)||(seg!=g_Symbols.pCurSeg->m_pDataseg->m_Number)))	// check destination segment
					g_Log.Error("Accessing data in a different segment may not work",ERR_WARNING);
				if(val.Flags&VF_CONST)						// check for constants
					g_Log.Error("Modifying a constant",ERR_WARNING);
				g_Output.EncodeWord(val.Value,0,seg);		// encode source address
			}
			break;
		case 7:												// no operand
			if(g_Symbols.pCurProc&&(op==0x0380)&&(g_Symbols.pCurProc->m_Uses&0xE000)!=0xE000)	// for RTWP only
				g_Log.Error("R13-R15 not declared for use in this PROC",ERR_WARNING);
			g_Output.EncodeWord(op);						// encode opcode
			break;
		case 8:												// register,immediate
			reg=GetRegister(pLine,(op!=0x0280));			// get register (CI does not write)
			SkipSeps(pLine,",");
			val=EvalExpression(pLine,4);					// get immediate value
			g_Output.EncodeWord(op|(reg&0x000F));			// encode register
			g_Output.EncodeWord(val.Value,0,val.Flags&VF_SEGMASK);	// encode immediate value
			break;
		case 10:											// immediate only (LIMI,LWPI)
			val=EvalExpression(pLine,4);					// get immediate value
			g_Output.EncodeWord(op);						// encode opcode
			g_Output.EncodeWord(val.Value,0,val.Flags&VF_SEGMASK); 	// encode immediate value
			break;
		case 11:											// register only (STST, STWP)
			reg=GetRegister(pLine,1);						// get destination register
			g_Output.EncodeWord(op|(reg&0x000F));			// encode register
			break;
		}
	}
	return 0;
}

//--------------------------------------------------------
// Global argument size
//--------------------------------------------------------
int CTMS9900::OperandSize(STR* pLine)
{
	if((**pLine=='@')||(**pLine=='$'))
	{
		FindSeps(pLine,",");
		*(pLine)++;											// skip , separator
		return 2;
	}
	else return 0;
}

//--------------------------------------------------------
// Get register number 
//--------------------------------------------------------
int CTMS9900::GetRegister(STR* pLine, int writing)						
{
	CValue val;

	val=EvalExpression(pLine,0);							// grab register number (0 = trick for *Rn+)
	
	if((val.Value<0)||(val.Value>15)) 						// check it
		g_Log.Error("Illegal register number (valid: 0-15)",ERR_MISCODE,1);
	if(g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Uses&(0x0001<<val.Value))==0)
	{
		if(writing)
			g_Log.Error("Writing to register not declared for use in this PROC",ERR_WARNING,1);
		else
			g_Log.Error("Register not declared for use in this PROC",ERR_BENIGN,1);
	}

	return val.Value;
}

//--------------------------------------------------------
// Get global argument (val.Flags= >0000mRss m=mode, R= register ss= segment 
//--------------------------------------------------------
CValue CTMS9900::GetGlobal(STR* pLine, int writing)				
{
	int value=0,reg=0;
	CValue val;

	if(**pLine=='*')										// *Rx and *Rx+
	{	
		val.Flags=VF_INDIRECT;								// flag for indirect register addressing
		(*pLine)++;											// skip the *
		reg=GetRegister(pLine)&0x0F;						// grab register number
		if(**pLine=='+')									// *Rx+
		{
			val.Flags=VF_INCREMENTED;						// flag for autoincrement
			(*pLine)++;										// skip the +
			if(g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Uses&(0x0001<<reg))==0)
			{
				g_Log.Error("Incremented register not declared for use in this PROC",ERR_WARNING,1);
			}
		}
		val.Flags|=(reg<<8);								// add register number
		val.Flags|=(SN_NONE&VF_SEGMASK);					// add segment number
		return val;						
	}

	if(**pLine!='@')										// Rx
	{
		reg=GetRegister(pLine,writing)&0x0F;				// grab register number
		val.Flags=VF_REGISTER;								// flag for register
		val.Flags|=(reg<<8);								// add register number
		val.Flags|=(SN_NONE&VF_SEGMASK);					// add segment number
		return val;			
	}

	(*pLine)++;												// @nnnn and @nnnn(Rx): skip the @
	val=EvalExpression(pLine,4);							// TODO: mechanism to stop on ( without causing errors
	val.Flags|=VF_SYMBOLIC;									// flag for register indexing
	if(writing&&(val.Flags&VF_CONST))
		g_Log.Error("Modifying a constant",ERR_MISCODE,1);
	if(**pLine=='(')										// @nnnn(Rx)  otherwise, reg=0
	{
		(*pLine)++;											// skip the ( sign
		reg=GetRegister(pLine)&0x0F;						// grab register number
		if(**pLine!=')')
			g_Log.Error("Missing ) in @aaaa(Rn) notation",ERR_MISCODE,1);
		else
			(*pLine)++;										// skip the )
		val.Flags|=(reg<<8)&VF_REGMASK;
	}
	return val;	
}
/*	
//--------------------------------------------------------
// Resolve text when number is expected: alias, label, etc.
//--------------------------------------------------------
CValue CTMS9900::ResolveName(STR* pLine, int digits)	// TODO: harmonize with ResolveName in CEngine
{
	CAVLnode* pNode;
	CLabel* pLabel;
	CLabel Fake;
	CLabel* pMbr;
	CClass* pClass=NULL;
	STR label;
	STR line;
	STR old;
	STR member=NULL;
	CValue val,index;
	int len,i,j;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters

	if(**pLine=='$')										// special $ label
	{
		(*pLine)++;											// skip the $
		if(**pLine=='>')									// $> means next $$ label
			label=g_Symbols.NextAnonym();					// get its name
		else if(**pLine=='<')								// $< means previous $$ label
			label=g_Symbols.PrevAnonym();					// get its name
		else if(strchr(Valid,**pLine))						// next char is a valid label char
		{
			(*pLine)--;										// back to $ char
			label=GrabLabel(pLine,"@:#");					// isolate label name
		}
		else												// $ alone
		{
			if(!g_Symbols.pCurTypedef)	
			{
				val.Value=g_Symbols.pCurSeg->m_PC;			// $ alone means current 
				val.Flags=(g_Symbols.pCurSeg->m_Number&VF_SEGMASK);	// segment it belongs to
			}
			else
				val.Value=g_Symbols.CurFlags;				// but inside Typedef it means current flags
			return val;
		}													// parse other $ names as labels or aliases
	}
	else
	{
		label=GrabLabel(pLine,"@:#");						// isolate label name
		if((!label)||(*label==0)) return val;				// error: end of line (or malloc error)
	}

	// Resolve SUPER keyword

	if(strcmp(label,"SUPER")==0)							// check label in base class
	{
		if(g_Symbols.pCurClass==NULL)
		{
			g_Log.Error("SUPER is only valid within a class",ERR_ENDLINE,1);
			return val;
		}
		if(**pLine=='.')
			(*pLine)++;										// skip the dot
		else
		{
			g_Log.Error("Expected syntax: SUPER.labelname ",ERR_ENDLINE,1);
			return val;
		}
		if(g_Symbols.pCurClass->m_pBaseClass==NULL)
		{
			g_Log.Error("SUPER ignored within a base class",ERR_WARNING,1);
		}
		else
		{
			pClass=g_Symbols.pCurClass->m_pBaseClass;
			label=GrabLabel(pLine,"@:#");					// isolate label name
			if(!label) return val;							// error: end of line (or malloc error)
			if(strchr(label,':'))							// class provided
			{
				g_Log.Error("Cannot specify :class with SUPER",ERR_ENDLINE,1);
				return val;
			}
		}
	}

	pNode=g_Symbols.Aliases.find(label);					// check if matches a text alias
	if(pNode)												// alias found
	{
		line=_strdup((CSTR)pNode->payload);					// make a copy of text alias
		if(!line) ;											// error: malloc
		len=strlen(line);									// remember text size
		old=line=_strcata(line,*pLine);						// add what's left on the line
		if(!line) ;											// error: malloc
		val=EvalExpression(&line,digits,1);					// evaluate this (possibly recursive)
		(*pLine)+=(line)-(old)-len;							// adjust line ptr, how many chars were used up
		free(old);											// housekeeping
		free(label);
		return val;
	}

	pLabel=g_Symbols.FindLabel(label,3,pClass);				// check labels
	free(label);											// housekeeping
	val.pLabel=pLabel;
	if(!pLabel)											
	{
		if(g_Symbols.Pass>1)
		{
			g_Log.Error("Label not found on pass 2",ERR_ENDLINE,2);
			return val;
		}
		pLabel=&Fake;										// point to fake label for rest of routine
	}
	val.Value=pLabel->m_Value;								// get value 

	if(pLabel->m_pSegment)									// unless it's an EQU label
	{
		val.Flags=(pLabel->m_pSegment->m_Number&VF_SEGMASK);	// set segment number
		if((pLabel->m_pSegment->m_Number!=SN_AORG)&&(pLabel->m_pSegment->m_Number!=SN_NONE)&&!(pLabel->m_Flags&LF_MEMBER))
			val.Flags|=VF_RELOC;							// add reloc flag unless it's AORG or EQUate or a proc member
		else
			val.Flags|=(SN_NONE&VF_SEGMASK);				// otherwise set "no segment" flag
		if((pLabel->m_Flags&LF_LOCAL)&&(g_Symbols.pCurSeg)&&(pLabel->m_pSegment!=g_Symbols.pCurSeg)&&(pLabel->m_pSegment!=g_Symbols.pCurSeg->m_pDataseg))
		{
			g_Log.Error("LOCAL label accessed from another segment",ERR_ENDLINE,1);
			return val;
		}
	}
	else val.Flags|=(SN_NONE&VF_SEGMASK);					// otherwise set "no segment" flag

	if(pLabel->m_Flags&(LF_REF|LF_SREF))
		val.Flags|=VF_REF;									// add REF flag
	if(pLabel->m_Flags&(LF_CONST))
		val.Flags|=VF_CONST;								// add read-only flag
	
	for(i=-1;1;)											// array[i] or .member or complex notation: [][] or []. or .[] or .. or even more complex
	{
		if(**pLine=='[')									// array syntax
		{
			val.Flags|=VF_ELEMENT;							// set array-element flag
			if(i>=3)
				g_Log.Error("Too many dimensions (maximum 4)",ERR_ENDLINE,1);
			else
				i++;
			(*pLine)++;										// skip the [
			index=EvalExpression(pLine,4);					// get the index
			if(**pLine==']')
				(*pLine)++;									// skip the ]
			else
				g_Log.Error("Missing ] in array notation",ERR_BENIGN,1);
			if(pLabel->m_Dim[i]==0)							// safety check
			{
				g_Log.Error("Size of array element is undefined",ERR_MISCODE,1);
				continue;									
			}
			for(j=0;j<i;j++) index.Value*=pLabel->m_Dim[j];	// size of previous elements 
			if(pLabel->m_pType)								// structure type
				val.Value+=(index.Value*pLabel->m_pType->m_Size)&0xFFFF;	// get offset of the requested element
			else if(pLabel->m_pClass)						// object
				val.Value+=(index.Value*pLabel->m_pClass->m_Size)&0xFFFF;	// get offset of the requested element
			continue;										// in case it's ar array of arrays, structures or unions
		}

		// name.member syntax

		if((**pLine=='.')||((**pLine=='-')&&((*pLine)[1]=='>'))) // member syntax
		{
			i=-1;											// reset dimension counter
			if(**pLine=='.')
				(*pLine)++;									// skip the dot
			else
				(*pLine)+=2;								// skip the ->
			member=GrabLabel(pLine);
			if(member[0]=='$')								// special syntax
			{
				if(strcmp(member,"$SIZE")==0)				// report label info
					val.Value=pLabel->m_Size;
				else if(strcmp(member,"$FLAGS")==0)
					val.Value=pLabel->m_Flags;
				else if(strcmp(member,"$DIM1")==0)
					val.Value=pLabel->m_Dim[0];
				else if(strcmp(member,"$DIM2")==0)
					val.Value=pLabel->m_Dim[1];
				else if(strcmp(member,"$DIM3")==0)
					val.Value=pLabel->m_Dim[2];
				else if(strcmp(member,"$DIM4")==0)
					val.Value=pLabel->m_Dim[3];
				else if(strcmp(member,"$SEGNB")==0)
				{
					if(pLabel->m_pSegment)
						val.Value=pLabel->m_pSegment->m_Number;
					else 
						val.Value=SN_NONE;
				}					
				else if(strcmp(member,"$SEGFL")==0)
				{
					if(pLabel->m_pSegment)
						val.Value=pLabel->m_pSegment->m_Flags;
					else 
						val.Value=SN_NONE;
				}				
				else if(strcmp(member,"$TYPE")==0)
				{
					if(**pLine!='.')
					{
						g_Log.Error(".$TYPE notation requires type member name (e.g. .$TYPE.$DEMAND)",ERR_WARNING,1);
						return val;
					}
					(*pLine)++;								// skip the second dot
					member=GrabLabel(pLine);				// grabs member name
					if(strcmp(member,"$SIZE")==0)			// report type info
						val.Value=pLabel->m_pType->m_Size;
					else if(strcmp(member,"$ALIGN")==0)
						val.Value=pLabel->m_pType->m_Align;
					else if(strcmp(member,"$DEMAND")==0)
						val.Value=pLabel->m_pType->m_Demand;
					else if(strcmp(member,"$FORBID")==0)
						val.Value=pLabel->m_pType->m_Forbid;
					else if(strcmp(member,"$ALLOW")==0)
						val.Value=pLabel->m_pType->m_Allow;
					else if(strcmp(member,"$DIM1")==0)
						val.Value=pLabel->m_pType->m_Dim[0];
					else if(strcmp(member,"$DIM2")==0)
						val.Value=pLabel->m_pType->m_Dim[1];
					else if(strcmp(member,"$DIM3")==0)
						val.Value=pLabel->m_pType->m_Dim[2];
					else if(strcmp(member,"$DIM4")==0)
						val.Value=pLabel->m_pType->m_Dim[3];
				}
				else
					g_Log.Error("Illegal use of $name",ERR_ENDLINE,1);		// fall through for all other $xxxx notation
				val.Flags&=~(VF_RELOC|VF_SEGMASK);			// remove reloc flag and segment number: we're returning an immediate value
				val.Flags|=(SN_NONE&VF_SEGMASK);			// not in a segment
				return val;
			} // .$xxx metadata

			// name.subname notation

			if(pLabel->m_pClass&&(pLabel->m_pClass->m_pMembers))	// object
			{
				pMbr=pLabel->m_pClass->FindMember(member);	// find member data, including in baseclasses
				if(!pMbr)									// not found
				{
					g_Log.Error("Class member unknown",ERR_MISCODE,1);
					break;
				}
			} 			
			else if(pLabel->m_pType&&(pLabel->m_pType->m_pMembers))	// structure type
				pMbr=pLabel->m_pType->m_pMembers->Find(member);			// search member list in type
			else
				pMbr=pLabel->m_pMembers->Find(member);		// search member list in structure/union

			if(!pMbr)										// not found
			{
				g_Log.Error("Structure/union member unknown",ERR_MISCODE,1);
				break;										// exit complex name loop
			}
			if(pMbr->m_Flags&LF_STATIC)						// static class member
				val.Value=pMbr->m_Value;					// restart from its address/offset
			else
				val.Value+=pMbr->m_Value;					// non_static: add its offset
			val.pLabel=pMbr;								// remember last label
			pLabel=pMbr;									// in case member is itself an array, structure etc.
			continue;							
		} // .member
		break;												// done with complex notation
	} // for (complex)
	return val;
}*/
