////////////////////////////////////////////////////////////////////////////////////////////
// Implementation file for the CEngine class
// -----------------------------------------
// This class handles assembler commands. It also contains the main parsing routine
//
///////////////////////////////////////////////////////////////////////////////////////////
#include <fstream.h>
#include <malloc.h>
#include <string.h>
#include <stdio.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Class.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "TMS9900.h"
#include "Objectfile.h"
#include "Logfile.h"
#include "Symbols.h"
#include "Engine.h"

extern CTMS9900 g_Assm99;
extern CSymbols g_Symbols;
extern CObjectfile g_Output;
extern CLogfile g_Log;

typedef int (CEngine::*PFCT)(STR,STR,STR*);	

//--------------------------------------------------------
// Constructor
//--------------------------------------------------------
CEngine::CEngine()
{
	STR Commands[]={"ALIAS","ALIGN","ALLOW","AORG","CALLDEF","CALLER","CEND","CLASS","CONST","COPY","CSEG","CTE","DEF","DEMAND","DEND","DSEG","ELSE","ELSEIF","END",
		"ENDIF","ENDM","ENDP","ENDT","ENUM","EPILOG","EVEN","FORBID","IF","INCLUDE","MACRO","OPTIONS","PARAM","PEND","PROC","PROCW","PROLOG","PSEG",
		"REF","RORG","SIZE","SREF","STRUCT","TYPEDEF","UNION","USES","VAR"};
// TODO: commands REPEAT WHILE FOR

	PFCT Values[]={Alias,Align,Allow,Aorg,CallDef,Macro,SegEnd,Class,VarCte,Include,Segment,VarCte,Def,Demand,SegEnd,Segment,EndBlock,EndBlock,EndBlock,EndBlock,0,EndProc,EndType,Enum,Macro,Even,Forbid,Ifs,Include,Macro,0,VarCte,SegEnd,Proc,Proc,Macro,Segment,Ref,Rorg,Size,Ref,Struct,Typdef,Struct,Uses,VarCte}; 

	m_pTypedef=NULL;												// init member variables
	m_pMacrobody=NULL;
	m_pLabel=NULL;
	m_pCalltype=NULL;
	m_TypeType=0;
	m_CurrFlags=0;	
	m_MacroNumber=0;
	m_Recursivity=10;
	m_Depth=0;
	m_InCalldef=0;
	m_InMacro=0;
	
	m_Commands.create_balanced((STR*)&Commands,(PTR*)&Values,0,46);	// preset tree with legal commands  INCREASE THIS NUMBER WHEN ADDING COMMANDS
}

//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CEngine::~CEngine()
{
	CChain* pChain;

	for(pChain=m_pCallerChain;pChain!=NULL;pChain=pChain->m_pNext)	// empty list of caller macro names
	{
		delete pChain->m_pLabel;
	}
}

//--------------------------------------------------------
// Main parsing routine
//--------------------------------------------------------
int CEngine::Parse(CMacro *pMacro, STR filename)
{
	STR label=NULL;
	STR opcode=NULL;
	STR line=NULL;
	STR line2;
	STR old=NULL;
	STR s1;
	CAVLnode* pNode;
	CSourcefile Source;
	CSourcefile* pOldSource;
	CMacro* pOldMacro, *pMac;
	int ret,falseif=0,trueif=0,doneif=0;
	int macronumber=m_MacroNumber;


	if(filename)											// input from file
 	{
		if(!Source.Open(filename))							// open file
			g_Log.Error("Cannot open source file",ERR_FATAL);	// error: could not open file
		pOldSource=g_Symbols.pSource;						// remember current file ptr
		g_Symbols.pSource=&Source;							// register new one
	}
	else if(pMacro)
	{
		macronumber=m_MacroNumber++;						// count number of expansions (to generate unique label names)
		pOldMacro=g_Symbols.pCurMacro;						// remember current macro ptr
		g_Symbols.pCurMacro=pMacro;							// register new one
	}
	else return 0;											// neither file nor macro: nothing to do
	m_Depth++;												// nesting level

	while(1)												// one line at a time
	{
	try
	{
		if(old) free(old);									// discard old versions	
		if(label) free(label);			
		if(opcode) free(opcode);
		old=label=opcode=NULL;

		if(pMacro)
		{
			line=pMacro->NextLine();						// get line from macro
			if(line==NULL) 									// macro done
			{
				g_Symbols.pCurMacro=pOldMacro;				// restore parent macro ptr (if any)
				m_Depth--;									// one less nesting level
				return 0;									// no error
			}
		}
		else
		{
			line=Source.NextLine();							// get line from file
			if(line==NULL)									// file done
			{
				g_Symbols.pSource=pOldSource;				// restore parent file ptr (if any)
				g_Symbols.CurLine=NULL;						// no more current line
				m_Depth--;									// one less nesting level
				return 0;									// no error
			}
		}
		
		g_Symbols.CurLine=old=line;							// remember start point
		if(*line==0) continue;								// empty line, ignore

		if(m_InMacro)										// inside macro declaration
		{
			FindSeps(&line," \t");							// skip label, if any
			SkipSeps(&line," \t\n");						// skip spaces
			opcode=GrabLabel(&line);						// grab opcode (or instruction or macro)
			SkipSeps(&line," \t\n");						// skip spaces
			FindSeps(&line," \t");							// skip operands, if any
			SkipSeps(&line," \t\n");						// skip spaces
			if(line[0]==';') *line=0; 						// do not include ; comments in macro body
			if(strcmp(opcode,"ENDM")==0)
			{
				m_InMacro=0;								// end of macro body, clear flag
				m_pMacrobody=NULL;							// clear ptr
			}
			else if(g_Symbols.Pass<2)						// only on pass 1
				m_pMacrobody->AppendLine(old);				// add line to macro body
			continue;
		}

		if(strchr("*\n\r",*line)) continue;					// end mark or comment line, ignore

		while(1)											// alias processing loop
		{
			label=g_Assm99.GrabLabel(&line);				// grab label, if any
			g_Assm99.SkipSeps(&line," \t\n");				// skip spaces
			opcode=GrabLabel(&line);						// grab opcode (or instruction or macro)

			if((pNode=g_Symbols.Aliases.find(opcode)))				// check if it's an alias
			{
				line2=(char*)malloc(strlen(label)+1+strlen((STR)(*pNode->payload))+strlen(line));	// make room for new version
				if(!line2) ;								// malloc error
				memcpy(line2,label,strlen(label));			// start with label (if any)
				strcat(line2,"");							// obligatory space
				strcat(line2,(STR)(*pNode->payload));		// alias expansion
				strcat(line2,line);							// anything still on the line, after the opcode
				if(line) free(line);						// discard old versions
				if(label) free(label);			
				if(opcode) free(opcode);
				line=label=opcode=NULL;
				line=line2;									// replace with new version
			}												// do it again (for nested aliases)
			else break;										// not an alias								
		}

		g_Assm99.SkipSeps(&line," \t\n");					// skip spaces
		if((*line==0)&&(*label==0)&&(*opcode==0)) continue;	// empty line, ignore

		if(falseif>=1)										// conditional assembly TODO: check this
		{
			if(strcmp(opcode,"IF")==0)
			{
				falseif++;									// one more nested IF
				continue;									// next line
			}
			else if(strcmp(opcode,"ENDIF")==0)
			{
				falseif--;									// one less nested IF
				doneif=0;									// reset flag
				continue;									// next line, will be processed if falseif is now 0		
			}
			else if((falseif>1)||doneif)					// first level ?
				continue;									// no: ignore else and elseif
			else if(strcmp(opcode,"ELSE")==0)
			{
				falseif=trueif=0;							// resume processing
				continue;									// next line
			}
			else if((strcmp(opcode,"ELSEIF")==0)||(strcmp(opcode,"ELIF")==0))
				 falseif=trueif=0;							// resume processing with this line
			else continue;									// otherwise skip line
		}

	if((pNode=g_Assm99.FindOpcode(opcode)))					// check if it's an opcode
		{
			if(m_pTypedef)
			{
				g_Log.Error("No opcodes allowed within TYPEDEF/STRUCT/UNION",ERR_ENDLINE);
				continue;
			}
			if(label&&label[0])								// label included
			{
				s1=g_Symbols.ScopeLabel(label);				// generate decorated name
				CodeLabel(s1,NULL);							// check/create it
				free(s1);
			}	
			g_Assm99.Assemble((int)pNode->payload,&line);	// assemble it
		}

		else if(((strcmp(opcode,"PROC")!=0)||(*line=='*'))&&(pNode=g_Symbols.Types.find(opcode)))		// check if it's a data type (accept PROC* not PROC)
		{
			if((m_pTypedef)&&(m_TypeType>2))
			{
				g_Log.Error("No data allowed within TYPEDEF",ERR_ENDLINE);
				continue;
			}
			DeclareData(label,opcode,pNode->payload,&line);	// process it
		}

		else if((pNode=m_Commands.find(opcode)))			// check if it's an assembler command
		{
		ret=Command(label,opcode,pNode->payload,&line);		// yes: process it
			switch(ret)										// handle some special cases upon return
			{
			case 1: 										// error or eof encountered 
				if(falseif||trueif)	
					g_Log.Error("IF without matching ENDIF",ERR_WARNING); // IF without matching ENDIF
				m_Depth--;									// one less nesting level
				if(filename)
				{
					g_Symbols.pSource=pOldSource;			// restore parent file ptr (if any)
					g_Symbols.CurLine=NULL;					// no more current line
				}
				return 0;									// no error
			case 2:											// true IF encountered
				trueif++;									// count true if
				break;
			case 3:											// ENDIF encountered
				if(trueif>0) 
					trueif--;								// one less 
				break;
			case 4:											// ELSE or ELSEIF false
				doneif=1;
			case 5:											// IF false
				falseif=1;
				trueif=0;
				break;
			}					
		}

		else if((pNode=g_Symbols.Macros.find(opcode)))		// check if it's a macro
		{
			if(m_Depth>=m_Recursivity)						// check nesting level
			{
				g_Log.Error("Too many nested macros",ERR_ENDLINE);		
				continue;
			}
			if(label&&label[0])								// label included
			{
				s1=g_Symbols.ScopeLabel(label);				// generate decorated name
				CodeLabel(s1,NULL);							// check/create it
			}
			else
				s1=NULL;

			if(((CMacro*)pNode->payload)->Invoke(s1,line)>0)	// process the invocation
			{												// an error occured
				free(s1);
				continue;									// next line
			}
			free(s1);

			if(ret=Parse((CMacro*)pNode->payload,NULL))		// recursive call to process the macro body
			{												// an error occured
				if(filename)
				{
					g_Symbols.pSource=pOldSource;			// restore parent file ptr (if any)
					g_Symbols.CurLine=NULL;					// no more current line
				}
				return ret;									// return the error code
			}
		}

		else if(m_pCallerChain&&m_pCallerChain->Find(opcode))	// check if known caller macro
		{
			ParseCall(&line,opcode);
		}

		else if(g_Symbols.pCurProc&&g_Symbols.pCurProc->m_pCalltype&&((CCalltype*)g_Symbols.pCurProc->m_pCalltype)->m_pEpilog)	// we're inside a proc with epilogs
		{
			for(pMac=((CCalltype*)g_Symbols.pCurProc->m_pCalltype)->m_pEpilog;pMac!=NULL;pMac=pMac->m_pNext)	// scan all epilogs by name  TODO: this is never entered
			{
				if(strcmp(opcode,pMac->m_Name)==0)			// found a match
				{
					if(pMac->Invoke(NULL,line)>0)			// process the invocation
					{														// an error occured
						g_Log.Error("PROC epilog invocation error",ERR_ENDLINE);
						return 0;
					}
					return Parse(pMac,NULL);				// recursive call to process the macro body
				}
			}
		}

		else
			g_Log.Error("Illegal opcode or instruction",ERR_WARNING);
	}
	catch(int level)
	{
		if(level<4) continue;
		else return level;
	}
	}

	return 0;												// in principle, never comes here
}

//--------------------------------------------------------
// Handle assembler commands
//--------------------------------------------------------
int CEngine::Command(STR label, STR cmd, PTR value, STR* pLine)
{
	STR old=*pLine;
	STR filechars="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789abcdefghijklmnopqrstuvwxyz_-,.;$@";
	STR delimiter="'";
	PFCT pFct;
	
	if(m_pTypedef)											// inside a type definition
	{
		if(m_TypeType==1)									// basic type definition
		{													// legal commands
			if(strcmp(cmd,"SIZE")==0) return Size(label,cmd,pLine);
			if(strcmp(cmd,"ALIGN")==0) return Align(label,cmd,pLine);
			if(strcmp(cmd,"DEMAND")==0) return Demand(label,cmd,pLine);
			if(strcmp(cmd,"FORBID")==0) return Forbid(label,cmd,pLine);
			if(strcmp(cmd,"ALLOW")==0) return Allow(label,cmd,pLine);
			if(strcmp(cmd,"ENDT")==0) return EndType(label,cmd,pLine);	
						;									// Error: command illegal within TYPEDEF block
		}
		else												// STRUCT or UNION typedef
		{
			if(strcmp(cmd,"ALIGN")==0) return Align(label,cmd,pLine);
//			if(strcmp(cmd,"EVEN")==0) return Even(label,cmd,pLine);	
						;									// Error: command illegal within TYPEDEF block
		}	 
	}
		
	memcpy(&pFct,&value,4);									// no way I can cast value to a PFCT: compilation error	
	return ((this)->*(pFct))(label,cmd,pLine);				// call function
}

//--------------------------------------------------------
// Include a nested file		INCLUDE or COPY
//--------------------------------------------------------
int CEngine::Include(STR label, STR cmd, STR* pLine)
{
	STR delimiter = ".";
	STR old;

	FindSeps(pLine,"\"'");			// find delimiter
	delimiter[0]=**pLine;				// memorize it
	old=++(*pLine);					// skip it
	FindSeps(pLine,delimiter);			// find the next one
	**pLine=0;

	if(m_Depth>=m_Recursivity)						// check nesting level
	{
		g_Log.Error("Too many nested files",ERR_ENDLINE);		
		return 1;
	}

	return Parse(NULL,old);				// parse included file
}

//--------------------------------------------------------
// Macro declaration			MACRO
//--------------------------------------------------------
int CEngine::Macro(STR label, STR cmd, STR* pLine)
{
	if((strcmp(cmd,"MACRO")!=0)&&(m_InCalldef==0))		// PROLOG, EPILOG or CALLER
	{
		g_Log.Error("PROLOG, EPILOG and CALLER only valid within a CALLDEF",ERR_ENDLINE);		
		return 1;
	}
	else if((strcmp(cmd,"MACRO")==0)&&(m_pCalltype!=NULL))	// MACRO
	{
		g_Log.Error("MACRO invalid within a CALLDEF",ERR_ENDLINE);		
		return 1;
	}
	if(m_InMacro)											// error: no macro declaration within a macro
	{
		g_Log.Error("Cannot declare a macro within another",ERR_ENDLINE);		
		return 1;
	}

	m_InMacro=1;											// remember we're in a macro body
	if(g_Symbols.Pass>1) return 0;							// skip it at pass 2

	if(strcmp(cmd,"MACRO")==0)								// MACRO
	{
		if((label==NULL)||(*label==0))						// error: no name provided for macro
		{
			g_Log.Error("MACRO must have a name (missing label)",ERR_ENDLINE);		
			return 1;
		}
										
		m_pMacrobody=new CMacro;							// create new macro
		g_Symbols.Macros.insert(label,(PTR)m_pMacrobody);	// add it to macro tree
		m_pMacrobody->Declare(label,*pLine);				// process argument declaration
	}
	else if(strcmp(cmd,"PROLOG")==0)						// PROLOG
	{
		if(m_pCalltype->m_pProlog!=NULL)
		{
			g_Log.Error("There can only be one PROLOG",ERR_ENDLINE);		
			return 1;
		}
		if((label!=NULL)&&(*label!=0))						// label provided
			g_Log.Error("Label ignored, $PROLOG forced",ERR_WARNING);

		m_pMacrobody=new CMacro;							// create new macro
		m_pCalltype->Add(m_pMacrobody,0);	
		m_pMacrobody->Declare("$PROLOG",*pLine);			// process argument declaration
	}
	else if(strcmp(cmd,"CALLER")==0)						// CALLER
	{
		m_pMacrobody=new CMacro;							// create new macro
		m_pCalltype->Add(m_pMacrobody,1);	
		if((label==NULL)||(*label==0))						// no name provided
			m_pMacrobody->Declare("CALL",*pLine);			// default name, process argument declaration
		else
			m_pMacrobody->Declare(label,*pLine);			// given name, process argument declaration
	}
	else if(strcmp(cmd,"EPILOG")==0)						// EPILOG
	{
		m_pMacrobody=new CMacro;							// create new macro
		m_pCalltype->Add(m_pMacrobody,2);	
		if((label==NULL)||(*label==0))						// no name provided
			m_pMacrobody->Declare("RETURN",*pLine);			// default name, process argument declaration
		else
			m_pMacrobody->Declare(label,*pLine);			// given name, process argument declaration
	}
	return 0;
}

//--------------------------------------------------------
// Text alias				ALIAS
//--------------------------------------------------------
int CEngine::Alias(STR label, STR cmd, STR* pLine)
{
	STR s;

	if((label==NULL)||(*label==0))							// error: no name provided for alias
			;

	s=_strdup(*pLine);										// copy rest of text
	if(!s) ;												// malloc erreur
	g_Symbols.Aliases.insert(label,(PTR)s);					// create alias

	return 0;					
}

//--------------------------------------------------------
// Basic data type definition	TYPEDEF
//--------------------------------------------------------
int CEngine::Typdef(STR label, STR cmd, STR* pLine)
{
	STR clone;
	CAVLnode* pNode;
	CType* pType;

	if(m_pTypedef)
			;												// error: TYPEDEF command illegal within TYPEDEF/STRUCT/UNION block

	if((label==NULL)||(*label==0))							// error: no name provided for typedef
			;
	
	pNode=g_Symbols.Types.find(label);								// see if it already exists
	if(!pNode)												// no: create it
	{
		pType=new CType(label);								// create type object
		pNode=g_Symbols.Types.insert(pType->m_Name,(PTR)pType);		// insert it in tree
	}
	else
		pType=(CType*)pNode->payload;						// redefine old one

	m_pTypedef=pType;										// remeber we're in a typedef
	m_TypeType=1;											// type = basic typedef

	SkipSeps(pLine," \t");
	clone=GrabLabel(pLine);									
	if((clone!=NULL)&&(*clone!=0))						
	{
		if(strcmp(clone,"STRUCT")==0)
			m_TypeType=2;									// type = structure
		else if(strcmp(clone,"UNION")==0)
			m_TypeType=1;									// type = union
		else
		{													// based on previous type

			pNode=g_Symbols.Types.find(clone);						// find previous type
			if(!pNode)	
				;											// error type to be cloned not found
			pType->Create((CType*)pNode->payload);			// clone previous type
		}
	}

	return 0;											
}

//--------------------------------------------------------
// Typedef size				SIZE
//--------------------------------------------------------
int CEngine::Size(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!m_pTypedef)											// are we within a typedef ?
		;													// error: SIZE is only valid within a TYPEDEF

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with SIZE",ERR_ENDLINE);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with SIZE",ERR_ENDLINE);	
	if(val.Value<0) 
		g_Log.Error("Negative size not allowed",ERR_ENDLINE);

	m_pTypedef->m_Size=val.Value;								// assign new size

	return 0;
}

//--------------------------------------------------------
// Alignment command			ALIGN
//--------------------------------------------------------
int CEngine::Align(STR label, STR cmd, STR* pLine)
{
	int value,i;
	CValue val;

	if(m_pTypedef!=NULL)									// are we within a typedef ?
	{														// yes
		value=EvalExpression(pLine,4,1).Value;				// grab numeric value
		if(value<=0) ;										// not allowed
		m_pTypedef->m_Align=value;							// assign new alignment
		return 0;
	}

	if((g_Symbols.pCurSeg==NULL)||((g_Symbols.pCurSeg->m_Flags&0x0F)==0))		// outside a typedef
		;													// warning No current segment, ALIGN ignored

	val=EvalExpression(pLine,4,1);
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_ENDLINE);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_ENDLINE);

	i=val.Value-(g_Symbols.pCurSeg->m_PC%value);			// number of bytes to skip
	for(;i;i--)
	{
		g_Output.EncodeByte(0,0);							// issue >00 bytes
	}
	
	return 0;
}

//--------------------------------------------------------
// Typdef demanded flags		DEMAND
//--------------------------------------------------------
int CEngine::Demand(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!m_pTypedef)											// are we within a typedef ?
		g_Log.Error("DEMAND is only valid within a TYPEDEF",ERR_ENDLINE);

	m_CurrFlags=m_pTypedef->m_Demand;						// save previous value

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_ENDLINE);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_ENDLINE);
	
	m_pTypedef->m_Demand=val.Value;							// assign new flags

	return 0;	
}

//--------------------------------------------------------
// Typdef forbiden flags		FORBID
//--------------------------------------------------------
int CEngine::Forbid(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!m_pTypedef)											// are we within a typedef ?
		g_Log.Error("FORBID is only valid within a TYPEDEF",ERR_ENDLINE);

	m_CurrFlags=m_pTypedef->m_Forbid;						// save previous value 
	
	val=EvalExpression(pLine,4,1);							// grab numeric value

	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_ENDLINE);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_ENDLINE);

	m_pTypedef->m_Forbid=val.Value;							// assign new flags

	return 0;	
}

//--------------------------------------------------------
// Typdef allowed flags		ALLOW
//--------------------------------------------------------
int CEngine::Allow(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!m_pTypedef)											// are we within a typedef ?
		g_Log.Error("ALLOW is only valid within a TYPEDEF",ERR_ENDLINE);

	m_CurrFlags=m_pTypedef->m_Allow;						// save previous value 
	
	val=EvalExpression(pLine,4,1);							// grab numeric value

	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_ENDLINE);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_ENDLINE);

	m_pTypedef->m_Allow=val.Value;							// assign new flags

	return 0;	
}

//--------------------------------------------------------
// End of a typedef			ENDTYP
//--------------------------------------------------------
int CEngine::EndType(STR label, STR cmd, STR* pLine)
{
	if(m_pTypedef)											// within TYPEDEF
	{	
		m_pTypedef=NULL;									// end typedef
		m_TypeType=0;										// forget flag
	}
	else if(m_pLabel)										// within STRUCT or UNION
	{
		m_pLabel=NULL;										// end structure or union
		m_TypeType=0;										// forget flag
	}
	else if(m_InCalldef)
	{
		m_pCalltype=NULL;
	}
	else
		g_Log.Error("Unexpected ENDT",ERR_WARNING);			// warning: ENDTYP without matching TYPEDEF/STRUCT/UNION/CALLDEF

	return 0;	
}

//--------------------------------------------------------
// Entering segment		CSEG DSEG PSEG
//--------------------------------------------------------
int CEngine::Segment(STR label, STR cmd, STR* pLine)
{
	CAVLnode* pNode;
	CSegment* pSegment, *pDseg;
	STR Name;
	int segnb;

	SkipSeps(pLine," \t");
	if((**pLine!='"')&&(**pLine!='\''))						// no name provided
	{
		if(strcmp(cmd,"CSEG")==0)							// provide default name and number for segment type
		{
			Name="$BLANK";
			segnb=SN_BLANK;
		}
		else if(strcmp(cmd,"DSEG")==0)
		{
			Name="$DATA";
			segnb=SN_DATA;
		}
		else
		{
			Name="$PSEG";
			segnb=SN_PSEG;
		}
	}
	else													// name provided
	{
		segnb=-99;											// trick to remember name was provided
		Name=GrabString(pLine);								// grab quoted string
	}

	pNode=g_Symbols.Segments.find(Name);					// see if segment already exists 
	if(pNode)
	{														// found
		pSegment=(CSegment*)pNode->payload;					// retrieve ptr
		if(segnb==-99) free(Name);							// we don't need this any more

		switch(pSegment->m_Flags&0x0F)						// check that type matches
		{
		case SF_PSEG:
			if(strcmp(cmd,"PSEG")!=0)
				g_Log.Error("Wrong segment type (is PSEG)",ERR_WARNING);
			break;
		case SF_CSEG :
			if(strcmp(cmd,"CSEG")!=0)
				g_Log.Error("Wrong segment type (is CSEG)",ERR_WARNING);
			break;
		case SF_DSEG :
			if(strcmp(cmd,"DSEG")!=0)
				g_Log.Error("Wrong segment type (is DSEG)",ERR_WARNING);
			break;
		default:
				g_Log.Error("Wrong segment type (AORG section)",ERR_WARNING);
			break;
		}
	}
	else													// segment not found
	{	
		pSegment=new CSegment(Name);						// create a new one
		g_Symbols.Segments.insert(Name,(PTR)pSegment);		// register it
		pSegment->m_Number=g_Symbols.SegNb++;				// assign segment number
		if(segnb==-99) free(Name);							// we don't need this any more
		
		if(strcmp(cmd,"CSEG")==0)							// assign segment type
			pSegment->m_Flags|=SF_CSEG;						// in flags lowest nibble
		else if(strcmp(cmd,"DSEG")==0)
			pSegment->m_Flags|=SF_DSEG;
		else 
			pSegment->m_Flags|=SF_PSEG;
	}

	if((g_Symbols.pCurSeg)&&(strcmp(g_Symbols.pCurSeg->m_Name,"$PSEG")))		// are we already in one (that's not PSEG) ?
		g_Log.Error("Segment end assumed",ERR_WARNING);
	g_Symbols.pCurSeg=pSegment;
	
	SkipSeps(pLine,", \t");									// check for additional parameters
	if((**pLine=='"')||(**pLine=='\''))						// associated data segment name provided
	{
		Name=GrabString(pLine);								// grab quoted string	
		if((pSegment->m_Flags&0x0F)==SF_DSEG)				// illegal with DSEG				
		{
			free(Name);										// we won't use this
			g_Log.Error("Associated data segment provided in DSEG, ignored",ERR_WARNING);
		}
		else
		{
			pNode=g_Symbols.Segments.find(Name);			// see if data segment already exists 
			if(!pNode)										// not found
			{
				pDseg=new CSegment(Name);					// make a new one
				g_Symbols.Segments.insert(Name,(PTR)pDseg);	// register it
				pDseg->m_Flags|=SF_DSEG;					// flag it as DSEG
			}
			else											// data segment exists
			{
				pDseg=(CSegment*)pNode->payload;			// retrieve ptr
				free(Name);									// we don't need this after all
				if((pDseg->m_Flags&0x0F)!=SF_DSEG)			// make sure it's a DSEG
				{
					g_Log.Error("Associated data segment is not DSEG, ignored",ERR_WARNING);
					pDseg=NULL;								// cancel it
				}
			}
			pSegment->m_pDataseg=pDseg;						// ok, save it in code segment
		}
		SkipSeps(pLine," \t");								// skip any whitespace
	}

	if(**pLine)												// flags provided in declaration
	{
		pSegment->m_Flags&=0x000F;							// erase old ones, except segment type
		pSegment->m_Flags|=EvalExpression(pLine,4,1).Value&0xFFF0;	// replace with new ones
	}

	return 0;	
}

//--------------------------------------------------------
// Leaving segment		CEND DEND PEND
//--------------------------------------------------------
int CEngine::SegEnd(STR label, STR cmd, STR* pLine)
{
	switch(g_Symbols.pCurSeg->m_Flags&0x0F)					// current segment type
	{
	case SF_PSEG:
		if(strcmp(cmd,"PEND")!=0)
			;												// warning: wrong segment type
		break;
	case SF_CSEG :
		if(strcmp(cmd,"CEND")!=0)
			;												// warning: wrong segment type
		break;
	case SF_DSEG :
		if(strcmp(cmd,"DEND")!=0)
			;												// warning: wrong segment type
		break;
	default:
			;												// warning: wrong segment type
		break;
	}

	g_Symbols.pCurSeg=(CSegment*)g_Symbols.Segments.find("$PSEG")->payload;	// back to PSEG (meaningless for PEND)

	return 0;
}

//--------------------------------------------------------
// End of a conditional block or program END ENDIF ELSE
//--------------------------------------------------------
int CEngine::EndBlock(STR label, STR cmd, STR* pLine)
{
	if(m_pTypedef)
	{
		m_pTypedef=NULL;										// end typedef
		m_pLabel=NULL;											// end structure or union
		m_TypeType=0;											// forget flag
		g_Log.Error("ENDTYP assumed",ERR_WARNING);	
	}
	if(strcmp(cmd,"END")==0) return 1;
	if(strcmp(cmd,"ENDIF")==0) return 3;
	if(strcmp(cmd,"ELSE")==0) return 4;
	if(strcmp(cmd,"ELSEIF")==0) return 4;						// same as ELSE when IF is true

	return 0;													// should never happen
}


//--------------------------------------------------------
// Align on even origin	EVEN
//--------------------------------------------------------
int CEngine::Even(STR label, STR cmd, STR* pLine)
{
	if((g_Symbols.pCurSeg==NULL)||((g_Symbols.pCurSeg->m_Flags&0x0F)==0))
		;													// warning No current segment, EVEN ignored

	if(g_Symbols.pCurSeg->m_PC&0x0001)						// uneven offset
	{
		g_Output.EncodeByte(0,0);							// skip one byte (issue >00)
	}	
	return 0;
}

//--------------------------------------------------------
// Modify reloc origin	RORG
//--------------------------------------------------------
int CEngine::Rorg(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if((g_Symbols.pCurSeg==NULL)||((g_Symbols.pCurSeg->m_Flags&0x0F)==0))		// no current segment
	{
		g_Symbols.pCurSeg=(CSegment*)g_Symbols.Segments.find("$PSEG")->payload;	// back to PSEG (meaningless for PEND)
		g_Log.Error("RORG encountered inside AORG section, entering PSEG",ERR_WARNING);
	}

	val=EvalExpression(pLine,4,1);							// grab offset

	if((val.Flags&VF_SEGMASK)!=g_Symbols.pCurSeg->m_Number)
		g_Log.Error("RORG cannot change segments",ERR_ENDLINE);

	g_Symbols.pCurSeg->m_PC=val.Value&0xFFFF;				// set new offset

	return 0;
}

//--------------------------------------------------------
// Modify absolute origin	AORG
//--------------------------------------------------------
int CEngine::Aorg(STR label, STR cmd, STR* pLine)
{
	CValue val;

	g_Symbols.pCurSeg=(CSegment*)g_Symbols.Segments.find("$AORG")->payload;	// pseudo-segment to hold all AORG sections											

	val=EvalExpression(pLine,4,1);							// grab address
	if(val.Flags&VF_RELOC)
		g_Log.Error("AORG cannot use a relocatable address",ERR_ENDLINE);

	g_Symbols.pCurSeg->m_PC=val.Value&0xFFFF;					// set new address

	return 0;
}

//--------------------------------------------------------
// Procedure declaration	PROC PROCW								TODO remove PROCW
//--------------------------------------------------------
int CEngine::Proc(STR label, STR cmd, STR* pLine)
{
	int mode=0;
	CProc* pProc;
	STR name;
	CAVLnode* pNode;
	CMacro* pMac;

	if(g_Symbols.pCurProc)											// we're already inside a procedure
	{
		g_Log.Error("ENDP assumed",ERR_WARNING);					// warning: ENDP assumed
		g_Symbols.pCurProc=NULL;									// no more current procedure
		m_Flags&=~CF_ALL;											// clear all command flags
	}
	
	pProc=(CProc*)g_Symbols.FindLabel(label);						// see if it already exists 
	if(g_Symbols.Pass==1)											// first pass
	{
		if(pProc)													// label should not exist
		{
			g_Log.Error("Proc declared twice",ERR_CRITICAL);		
			return 1;
		}
		else
		{

			if(strcmp(cmd,"PROCW")==0) mode=LF_BLWP;				// PROCW if called with BLWP, PROC otherwise  TODO: remove this
			else mode=LF_BL;

			pProc=new CProc(label,mode,g_Symbols.pCurSeg->m_PC);	// create it with current address
			g_Symbols.Labels.insert(label,(PTR)pProc);				// register it

			name=GrabLabel(pLine);									// grab name
			pNode=g_Symbols.Calltypes.find(name);					// see if it exists
			if(pNode==NULL)
				g_Log.Error("PROC calling type does not exist",ERR_WARNING);		
			else
				pProc->m_pCalltype=(void*)pNode->payload;			// point to calling type

			if(g_Symbols.pCurClass)									// if we're in a class
			{
				g_Symbols.pCurClass->m_pMembers=new CChain(pProc,g_Symbols.pCurClass->m_pMembers);	// add new member
			}
			
			if((pProc->m_pCalltype!=NULL)&&(((CCalltype*)pProc->m_pCalltype)->m_pCaller!=NULL))	// caller macros
			{
				for(pMac=((CCalltype*)pProc->m_pCalltype)->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)	// go through the list
				{
					m_pCallerChain=CChain::Add(new CLabel(pMac->m_Name,0),m_pCallerChain,0);	// save macro name as a label
				}
			}
			if((pProc->m_pCalltype!=NULL)&&(((CCalltype*)pProc->m_pCalltype)->m_pProlog!=NULL))
			{

				if(((CCalltype*)pProc->m_pCalltype)->m_pProlog->Invoke(NULL,*pLine)>0)	// process the invocation
				{														// an error occured
					g_Log.Error("PROC prolog invocation error",ERR_ENDLINE);
					return 0;
				}
				return Parse(((CCalltype*)pProc->m_pCalltype)->m_pProlog,NULL);		// recursive call to process the macro body
			}
		}
	}
	else															// second pass
	{
		if(!pProc)													// label should exist
			g_Log.Error("Proc not found on pass 2",ERR_WARNING);	// should never happen
	}

	g_Symbols.pCurProc=pProc;										// remember we're in this procedure
	m_CurrFlags&=~CF_ALL;											// clear all typedef flags

	return 0;
}

//--------------------------------------------------------
// End of a procedure		ENDP
//--------------------------------------------------------
int CEngine::EndProc(STR label, STR cmd, STR* pLine)
{
	g_Symbols.pCurProc=NULL;										// no more current procedure
	m_CurrFlags&=~CF_ALL;											// clear all flags

	return 0;
}

//--------------------------------------------------------
// Define labels for export	DEF
//--------------------------------------------------------
int CEngine::Def(STR label, STR cmd, STR* pLine)
{
	STR name;
	CAVLnode* pNode;
	CLabel* pLabel;

	if(g_Symbols.Pass<2) return 0;									// ignored at pass 1

	SkipSeps(pLine," \t");
	while(**pLine)											// process comma-separated list
	{
		name=GrabLabel(pLine);								// grab name
		SkipSeps(pLine,", \t");								// skip ,
		if(name==NULL) continue;

		pNode=g_Symbols.Labels.find(name);					// find the label
		free(name);
		if(pNode==NULL)
			g_Log.Error("Label not found for DEF",ERR_WARNING);
		else
		{
			pLabel=(CLabel*)pNode->payload;
			pLabel->m_Flags|=LF_DEF;						// set DEF flag
		}
	}
	return 0;	
}

//--------------------------------------------------------
// Import external labels 	REF
//--------------------------------------------------------
int CEngine::Ref(STR label, STR cmd, STR* pLine)	
{
	STR name;
	CLabel* pLabel;

	if(g_Symbols.Pass>1) return 0;									// ignored at pass 2

	SkipSeps(pLine," \t");
	while(**pLine)											// process comma-separated list
	{
		name=GrabLabel(pLine);								// grab name
		SkipSeps(pLine,", \t");								// skip , and whitespaces
		if(name==NULL) continue;

		pLabel=g_Symbols.FindLabel(name);					// find the label
		if(pLabel)											// found
		{
			free(name);
				g_Log.Error("Label already exists for REF",ERR_BENIGN);
		}
		else
		{
			pLabel=new CLabel(name,(int)VF_REF);			// create label object with value=0 and ref flag
			g_Symbols.Labels.insert(name,(PTR)pLabel);		// register it

			if(strcmp(cmd,"REF")==0)	
				pLabel->m_Flags|=LF_REF;					// set REF flag
			else
				pLabel->m_Flags|=LF_SREF;					// set SREF flag (non-mandatory, secondary ref)
		}
	}	
	return 0;	
}

//--------------------------------------------------------
// Structure declaration	STRUCT
//--------------------------------------------------------
int CEngine::Struct(STR label, STR cmd, STR* pLine)
{
	CLabel* pLab;
	STR s1;

	if(m_pTypedef)
	{
		g_Log.Error("STRUCT/UNION command illegal within TYPEDEF/STRUCT/UNION block",ERR_CRITICAL);
		return 1;
	}
	if(m_pLabel)
	{
		g_Log.Error("Nested STRUCT/UNION not supported (use TYPEDEF)",ERR_CRITICAL);
		return 1;
	}
	if((label==NULL)||(*label==0))							// error: 
	{
		g_Log.Error("No label provided for STRUCT",ERR_CRITICAL);
		return 1;
	}
	
	pLab=g_Symbols.FindLabel(label,1);						// see if it already exists
	if(g_Symbols.Pass==1)									// first pass
	{
		if(pLab)											// label should not exist
			g_Log.Error("Label declared twice",ERR_MISCODE);
		else
		{
			s1=g_Symbols.ScopeLabel(label);					// generate decorated name
			pLab=DataLabel(s1,NULL);						// check/create it
			pLab->m_Flags|=LF_STRUCT;						// set flag
			free(s1);
		}
	}
	else													// second pass
	{
		if(!pLab)											// label should not exist
			g_Log.Error("Label not found on pass 2",ERR_WARNING);	// should never happen
		else
			pLab->m_Size=0;									// reset size for pass 2
	}
	 
	if(strcmp(cmd,"STRUCT")==0)	
		m_TypeType=2;										// type = structure
	else
		m_TypeType=3;										// type = union

	m_pLabel=pLab;											// from now on, add members

	return 0;											
}

//--------------------------------------------------------
// Define writable registers USES
//--------------------------------------------------------
int CEngine::Uses(STR label, STR keyword, STR* pLine)
{	
	int	regs=0;
	CValue val;

	if(!g_Symbols.pCurProc)									// only valid inside procedure
	{
		g_Log.Error("USES is only valid inside a PROC",ERR_WARNING);
		return 0;											// ignore
	}

	if(**pLine=='=')										// short syntax: =hex_value
	{
		SkipSeps(pLine,"= \t");								// skip the = and whitespaces
		val=EvalExpression(pLine,4);
		g_Symbols.pCurProc->m_Uses=val.Value;
		return 0;		
	}
	
	while(**pLine)											// long syntax, enumerate registers
	{
		val=EvalExpression(pLine,1);						// get register number
		regs|=0x01<<(val.Value&0x0F);						// set flags
		SkipSeps(pLine," \t");
		if(**pLine!=',') break;								// no more
		SkipSeps(pLine,", \t\n");							// skip comma and whitespace		
	}
	g_Symbols.pCurProc->m_Uses=regs;						// save result

	return 0;											
}

//--------------------------------------------------------
// Handle data modifiers	VAR CTE CONST PARAM
//--------------------------------------------------------
int CEngine::VarCte(STR label, STR keyword, STR* pLine)
{	
	CAVLnode* pNode;
	STR cmd=_strdup(keyword);								// so it can be freed

	if((m_pTypedef)&&(m_TypeType>2))
				;											// error: No data allowed within TYPEDEF

	while(1)
	{
		if(strcmp(cmd,"VAR")==0)							// place data in associated data segment
		{
			if(**pLine==':')
			{
				m_Flags=(m_Flags&~CF_CTE)|CF_VAR;			// set flag
				return 0;
			}
			else
				m_Flags=(m_Flags&~CF_CTE1)|CF_VAR1;			// set temporary flag
				
		}
		else if(strcmp(cmd,"CTE")==0)						// place data in current code segment
		{	
			if(**pLine==':')
			{
				m_Flags=(m_Flags&~CF_VAR)|CF_CTE;			// set flag
				return 0;
			}
			else
				m_Flags=(m_Flags&~CF_VAR1)|CF_CTE1;			// set temporary flag
		}
		else if(strcmp(cmd,"PARAM")==0)						// use global scope for label name
		{	
			if(**pLine==':')
			{
				m_Flags|=CF_PARAM;							// set param flag
				return 0;
			}
			else
				m_Flags|=CF_PARAM1;							// set temporary param flag
		}
		else if(strcmp(cmd,"CONST")==0)						// data is read-only
		{	
			if(**pLine==':')
			{
				m_Flags=m_Flags&~(CF_CONST|CF_FINAL|CF_ABSTRACT)|CF_CONST;	
				return 0;
			}
			else
				m_Flags=m_Flags&~(CF_CONST1|CF_FINAL1|CF_ABSTRACT1)|CF_CONST1;	
		}		
		else if(strcmp(cmd,"FINAL")==0)						// proc is final (synonymous to CONST for data)
		{	
			if(**pLine==':')
			{
				m_Flags=m_Flags&~(CF_CONST|CF_FINAL|CF_ABSTRACT)|CF_FINAL;	
				return 0;
			}
			else
				m_Flags=m_Flags&~(CF_CONST1|CF_FINAL1|CF_ABSTRACT1)|CF_FINAL1;
		}		
		else if(strcmp(cmd,"ABSTRACT")==0)						// proc is abstract
		{	
			if(**pLine==':')
			{
				m_Flags=m_Flags&~(CF_CONST|CF_FINAL|CF_ABSTRACT)|CF_ABSTRACT;	
				return 0;
			}
			else
				m_Flags=m_Flags&~(CF_CONST1|CF_FINAL1|CF_ABSTRACT1)|CF_ABSTRACT1;	
		}
		else if(strcmp(cmd,"PUBLIC")==0)					// data is public
		{	
			if(**pLine==':')
			{
				m_Flags=m_Flags&~(CF_PUBLIC|CF_PRIVATE|CF_PROTECTED)|CF_PUBLIC;	
				return 0;
			}
			else
				m_Flags=m_Flags&~(CF_PUBLIC1|CF_PRIVATE1|CF_PROTECTED1)|CF_PUBLIC1;
		}		
		else if(strcmp(cmd,"PROTECTED")==0)					// data is protected
		{	
			if(**pLine==':')
			{
				m_Flags=m_Flags&~(CF_PUBLIC|CF_PRIVATE|CF_PROTECTED)|CF_PROTECTED;						
				return 0;
			}
			else
				m_Flags=m_Flags&~(CF_PUBLIC1|CF_PRIVATE1|CF_PROTECTED1)|CF_PROTECTED1;	
		}
		else if(strcmp(cmd,"PRIVATE")==0)					// data is private
		{	
			if(**pLine==':')
			{
				m_Flags=m_Flags&~(CF_PUBLIC|CF_PRIVATE|CF_PROTECTED)|CF_PRIVATE;					
				return 0;
			}
			else
				m_Flags=m_Flags&~(CF_PUBLIC1|CF_PRIVATE1|CF_PROTECTED1)|CF_PRIVATE1;
		}
		else if(strcmp(cmd,"STATIC")==0)					// data is static
		{	
			if(**pLine==':')
			{
				m_Flags|=CF_STATIC;						
				return 0;
			}
			else
				m_Flags|=CF_STATIC1;						
		}		
		else break;											// other command (presumably data type)

		SkipSeps(pLine,": \t");								// skip separators, including : 
		if(cmd) free(cmd);
		cmd=GrabLabel(pLine);								// grab next keyword
		if(!cmd) return 0;									// no more ( : syntax)
	}

	if(pNode=g_Symbols.Types.find(cmd))								// check if it's a data type
	{
		if((m_pTypedef)&&(m_TypeType>2))
			;												// error: No data allowed within TYPEDEF
		DeclareData(label,cmd,pNode->payload,pLine);		// handle data declaration
		free(cmd);
	}
	m_Flags&=~(CF_VAR1|CF_CTE1|CF_PARAM1|CF_CONST1);		// clear temporary flags

	return 0;
}

//--------------------------------------------------------
// Conditional assembly		IF ELSEIF ELIF
//--------------------------------------------------------
int CEngine::Ifs(STR label, STR cmd, STR* pLine)
{
	if(EvalCondition(pLine,1))								// evaluate logical condition
		return 2;											// report true
	else 
		return 5;											// report false
}

//--------------------------------------------------------
// Handle data declaration
//--------------------------------------------------------
int CEngine::DeclareData(STR label, STR opcode, PTR payload, STR* pLine)
{	
	CType* pType=(CType*)payload;
	int	size,isptr=0;
	char quote[]=".";
	CLabel* pLabel;
	STR s1;

	if(!m_pLabel)											// inside structure/union ?
	{														// no							
		if((label==NULL)||(*label==0))						// no label provided
		{
			if(g_Symbols.Pass==1)							// only complain on pass 1
				g_Log.Error("No label provided in data declaration",ERR_WARNING);
			pLabel=new CLabel("",pType);					// create dummy label
		}
		else												// label provided
		{
			pLabel=g_Symbols.FindLabel(label,1);			// see if it already exists
			if(g_Symbols.Pass==1)							// first pass
			{
				if(pLabel)									// label should not exist
					g_Log.Error("Label declared twice",ERR_MISCODE);
				else
				{
					s1=g_Symbols.ScopeLabel(label);			// generate decorated name
					pLabel=DataLabel(s1,pType);				// check/create it
					free(s1);
				}
			}
			else											// second pass
			{
				if(!pLabel)									// label should exist
					g_Log.Error("Label not found on pass 2",ERR_WARNING);	// should never happen
			}
/*
			if((g_Symbols.pCurProc)&&((m_Flags&CF_PARAM)==0)&&((m_Flags&CF_PARAM1)==0))	// we're in a proc and this is not a param
			{												// use scope
				pLabel=g_Symbols.FindLabel(label,1);		// see if label already exists (with default scope)
				if(g_Symbols.Pass==1)						// first pass
				{
					if(pLabel)										
						g_Log.Error("Label declared twice",ERR_MISCODE);
					else
						pLabel=MakeLabel(label,pType,g_Symbols.pCurProc->m_Name);	// create label object with scope
				}
				else if(!pLabel)
					g_Log.Error("Local label not found on second pass",ERR_ENDLINE);	// should never happen
			}
			else											// global label
			{
				pLabel=g_Symbols.FindLabel(label,0);		// see if label already exists (without scope)
				if(g_Symbols.Pass==1)						// first pass
				{
					if(pLabel)										
						g_Log.Error("Label declared twice",ERR_MISCODE);
					else
						pLabel=MakeLabel(label,pType,NULL);	// create label object without scope
				}
				else if(!pLabel)
					g_Log.Error("Global label not found on second pass",ERR_ENDLINE);	// should never happen
			} */
		}
		
		if((**pLine=='[')||((**pLine=='*')&&((*pLine)[1]=='[')))	// array declaration ( DATA*[] is an array of pointers)
		{
			DeclareArray(pLabel,pType,pType->m_Size,pLine);
		}
		else												// non-array data
		{
			if(**pLine=='*')								// pointer
			{
				pLabel->m_Flags|=LF_PTR;					// set flag
				pLabel->m_Size=2;							// data word
				isptr=1;									// set flag
				(*pLine)++;									// skip the * sign
			}
			SkipSeps(pLine," \t");							// skip separators
			while(**pLine)									// use up all initialization
			{
				InitData(pType,pType->m_Size,pLine,0,isptr);	// init one of this type (inarray=0, isptr=1)
			}
		}
	}
	else													// inside structure/union   TODO: pointers, initialize
	{
		if((label==NULL)||(*label==0))						// no label provided
		{
			if(g_Symbols.Pass==1)							// only complain on pass 1
				g_Log.Error("No name provided for stucture/union member",ERR_ENDLINE);
			return 1;										// but always abort
		}
		if(g_Symbols.Pass==1)
		{
			if((m_pLabel->m_pMembers)&&(m_pLabel->m_pMembers->Find(label)))
			{												// check if already exists among members
				g_Log.Error("Member already exists within structure/union",ERR_ENDLINE);
				return 1;										
			}
			else											// does not exist yet
			{
				pLabel=new CLabel(label,pType,g_Symbols.pCurSeg);	// create label object
				m_pLabel->m_pMembers=CChain::Add(pLabel,m_pLabel->m_pMembers,-1);  // add at end of chain
			}
		}
		else if((m_pLabel->m_pMembers==NULL)||((pLabel=m_pLabel->m_pMembers->Find(label))==NULL))	// pass 2: get ptr
		{												
			g_Log.Error("Member of structure/union not found on pass 2",ERR_ENDLINE);
			return 1;										// abort if not found (should never happen)										
		}

		if((**pLine=='[')||((**pLine=='*')&&((*pLine)[1]=='[')))	// array declaration ( DATA*[] is an array of pointers)
		{
			size=DeclareArray(pLabel,pType,pType->m_Size,pLine);	
		}
		else												// not an array
		{
			if(**pLine=='*')								// pointer
			{
				pLabel->m_Flags|=LF_PTR;					// set flag
				pLabel->m_Size=2;							// data word
				isptr=1;									// set flag
				(*pLine)++;									// skip the * sign
			}
			SkipSeps(pLine," \t");							// skip separators
			for(size=0;**pLine;)							// use up all initialization
			{
				size+=InitData(pType,pType->m_Size,pLine,0,isptr);	// init one of this type (inarray=0)
			} 
		}

		if(m_TypeType==2)									// structure
		{
			pLabel->m_Value=m_pLabel->m_Size;				// value = current offset in structure
			m_pLabel->m_Size+=size;							// add size of member to total size
		}
		else if(m_TypeType==3)								// union
		{
			pLabel->m_Value=0;								// offset is always zero
			if(m_pLabel->m_Size>0)
				g_Log.Error("Only one member of an UNION should be initialized",ERR_WARNING);
			m_pLabel->m_Size=max(m_pLabel->m_Size,size);	// keep size of the largest member
		}
	}

	return 0;     
}

//--------------------------------------------------------
// Handle data initialization
//--------------------------------------------------------
int CEngine::InitData(CType* pType, int grain, STR* pLine, int inarray, int isptr)
{
	int i,j,n,count;
	CValue val;
	char quote[]=".";
	STR old;
	CLabel* pLabel;
	CChain* pLink;
	int Dseg;
	int indata=0;
	
	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_Flags&CF_VAR1)||((m_Flags&CF_VAR)&&((m_Flags&CF_CTE1)==0))))			// are we in VAR ?
	{
		Dseg=g_Symbols.pCurSeg->m_pDataseg->m_Number;		// data segment to use
		indata=1;											// flag to remember it
	}
	else
		Dseg=g_Symbols.pCurSeg->m_Number;					// otherwise, use current code segment
	g_Output.CheckPC(Dseg);									// in case we just changed segment or VAR state

	if(isptr)												// pointer
	{
		if(g_Symbols.Pass==1)								// second pass
		{
			if(!indata)
				g_Symbols.pCurSeg->m_PC+=2;					// update PC for a data word
			else
				g_Symbols.pCurSeg->m_pDataseg->m_PC+=2;		// ditto in data segment
			FindSeps(pLine,", \t}");						// skip init value
			SkipSeps(pLine,", \t");							// skip separators
		}
		else												// second pass
		{
			val=ResolveName(pLine,4);						// try to resolve it as an alias or a label
			if(val.Flags&VF_REF)							// TODO: check it type matches
			{
				g_Log.Error("Cannot take a pointer to a REF",ERR_ENDLINE);
			}
			g_Output.EncodeWord(val.Value&0xFFFF,val.Flags&VF_SEGMASK);	// encode pointer as a data word
			SkipSeps(pLine,", \t");							// skip separators
		}
		return 2;											// and we're done
	}

	if(pType->m_Size==0)									// variable type size
	{
		for(pLink=pType->m_pMembers;pLink;pLink=pLink->m_pNext)	// iterate all members
		{
			pLabel=pLink->m_pLabel;							// get ptr to member
			count=InitData(pLabel->m_pType,pLabel->m_pType->m_Size,pLine);	// init one member, return size
			if(pLabel->m_Size==0) pLabel->m_Size=count;		// if that one had variable size, fix it
		}
	}

	SkipSeps(pLine," \t");									// skip whitespaces
	for(i=pType->m_Size,count=0;(i>0);)						// fill type size with data
	{
		switch(**pLine)
		{
/*		case '{':											// new clump
			SkipSeps(pLine,"{ \t");							// skip { and any whitespace
			break;*/
		case '}':											// end of array initialization
			if(inarray) return count;
			(**pLine)++;									// skip the }
			g_Log.Error("Data initialization: Unexpected } sign",ERR_WARNING); // should not happen outside arrays
			break;			
		case '"':											// quoted string
		case '\'':
		case '`':
			quote[0]=**pLine;								// remember delimiter			
			(*pLine)++;										// skip it
			old=*pLine;										// remember start point
			FindSeps(pLine,quote);							// find matching delimiter
			n=*pLine-old;									// calculate # of chars
			(*pLine)++;										// skip delimiter
			if(n>i)	
				;											// warning: Excess characters in initialization string, ignored
			n=max(n,i);
			if(quote[0]!='`')
			{
				for(j=0;j<n;j++,i--,old++,count++)			// for all characters in string
					g_Output.EncodeByte(*old,indata,Dseg);	// init them
			}
			else											// basic bias
			{
				for(j=0;j<n;j++,i--,old++,count++)			
					g_Output.EncodeByte((*old)+0x60,indata,Dseg);	// add basic bias
			}
			SkipSeps(pLine," \t");							// skip whitespaces
			if(inarray) return count;						// force stop if we're in a text array
			break;
		case ',':											// numeric separator (comma)
			SkipSeps(pLine,", \t");							// skip whitespaces, default: will catch numeric value
			break;
		case '\n':											// no more initialization
			if(inarray)
				g_Log.Error("Array initialization: missing } sign",ERR_WARNING); 
			(*pLine)++;										// skip linebreak
		case 0:												// pad rest of variable with zeros
			count+=i;
			if(grain==1)					
			{
				for(;i>0;i--)								// bytewise
					g_Output.EncodeByte(0,indata);
			}
			else
			{
				for(;i>0;i-=2)								// wordwise
					g_Output.EncodeWord(0,indata);
			}
			return count;									// and done
		default:
			if(grain==1)
			{
				val=EvalExpression(pLine,2,2);				// grab byte
				if(val.Flags&VF_REF)	
					g_Symbols.FixRef();						// in case it's a REF
				g_Output.EncodeByte(val.Value&0xFF,val.Flags&VF_SEGMASK);	// encode it
				i--;										// decount it
				count++;
			}
			else
			{
				val=EvalExpression(pLine,4,4);				// grab word
				if(val.Flags&VF_REF)	
					g_Symbols.FixRef();						// in case it's a REF
				g_Output.EncodeWord(val.Value&0xFFFF,val.Flags&VF_SEGMASK);	// encode it
				i-=2;										// decount 2 bytes
				count+=2;
			}
			SkipSeps(pLine," \t");							// skip whitespaces
			break;
		}
	}														// next i
	return count;											// how many bytes we encoded
}

//--------------------------------------------------------
// Handle array declaration
//
// Syntax: DATA[w][x][y][z]  max 4 dimensions, only the last can be empty (calculated from initialisation)
//--------------------------------------------------------
int CEngine::DeclareArray(CLabel* pLabel, CType* pType, int grain, STR* pLine)
{

	int elements,dim,ofptrs=0,size;

	if(**pLine=='*')										// array of pointers e.g. DATA*[2][]
	{
		(*pLine)++;											// skip the *
		ofptrs=1;
	}

	for (dim=0;dim<4;dim++)									// init all dimensions as 0
		pLabel->m_Dim[dim]=0;

	for(dim=0;(dim<4)&&(**pLine);dim++)						// in case of multidimensional array
	{
		if(**pLine=='[')									// new dimension
		{
			(*pLine)++;										// skip [
			SkipSeps(pLine," \t");							// skip whitespaces

			if(**pLine==']')								// number of elements not provided []
			{
				pLabel->m_Dim[dim]=-1;						// flag for "not declared"
				(*pLine)++;									// skip ]
				SkipSeps(pLine," \t");						// and whitespace
				if(**pLine=='[')							// make sure no more [
					g_Log.Error("Array declaration: only last dimension can be empty",ERR_ENDLINE);

				break;
			}
			
			elements=GetNumber(pLine,4).Value;				// get # of elements
			pLabel->m_Dim[dim]=elements;					// memorize it
			if(**pLine!=']')
				g_Log.Error("Missing ] in array declaration",ERR_WARNING);
			else
			{
				(*pLine)++;									// skip ]
				SkipSeps(pLine," \t");						// and whitespace
			}

		}
		else break;											// initialisation string reached
	}

	if(**pLine=='[')
		g_Log.Error("Maximum number of dimensions is 4",ERR_ENDLINE);

	if(**pLine=='*')										// pointer to an array e.g. DATA[][]*
	{
			pLabel->m_Flags|=LF_PTR;						// set flag
			pLabel->m_Size=2;								// pointer is a data word
			(*pLine)++;										// skip the * sign
			SkipSeps(pLine," \t");							// and whitespace
			if(m_pLabel) return 0;							// inside structure/union: no init

			for(size=0;**pLine;)							// use up all initialization (in case there are several pointers)
			{
				InitData(pType,pType->m_Size,pLine,0,1);	// init as data word (inarray=0, isptr=1)
			}
			return size;									// return total size
	}
/*
	if(m_pLabel)											// inside structure/union
	{
		for(elements=1,dim=0;dim<4;dim++)					// calculate total number of elements
		{
			if(pLabel->m_Dim[dim]==0) break;				// no more dimensions
			if(pLabel->m_Dim[dim]>0) 							
				elements*=pLabel->m_Dim[dim];				// number of elements so far 
			else											// undefined number of elements
			{
				if(g_Symbols.Pass==1)						// only complain on pass 1
					g_Log.Error("Arrays in structures/unions must have a fixed size",ERR_ENDLINE);
				return 1;									// but always abort
			}
		}
		if(ofptrs)											// array of pointers ?
			pLabel->m_Size=elements*2;						// update total array size
		else
			pLabel->m_Size=elements*pType->m_Size;			// update total array size
		return pLabel->m_Size;								// don't initialize members
	}
*/
	for(size=0;**pLine;)									// use up all initialization (in case more arrays on same line)
	{
		size+=InitArray(pLine,pLabel,ofptrs);				// initialize one array
		if(**pLine==',')									// check if more arrays to init
		{
			(*pLine)++;										// skip the ,
			SkipSeps(pLine," \t");							// and whitespace
			if(**pLine!='{')								// make sure next one starts with {
				g_Log.Error("Array initialisation: missing { after , ",ERR_WARNING);
		}
	}
	return size;
}


//--------------------------------------------------------
// Handle array initialisation 
//
// Syntax: DATA[w][x][y][z]  {value,value,value}  Possibly {values},{values}...
//--------------------------------------------------------
int CEngine::InitArray(STR* pLine, CLabel* pLabel, int ofptrs)
{
	int count=0,grain,elements,dim,Dseg,indata=0;

	if(**pLine!='{')										// make sure it starts with {
		g_Log.Error("Array initialisation: missing { sign",ERR_ENDLINE);
	else
		(*pLine)++;											// skip the {
	SkipSeps(pLine," \t");									// skip whitespaces

	if(!ofptrs)
	{
		grain=pLabel->m_pType->m_Size;						// get size of one element
		while(**pLine&&((**pLine)!='}'))					// use up initialization upto }
		{
			count+=InitData(pLabel->m_pType,grain,pLine,1);		// calculate array size (inarray=1)
		}
	}
	else													// array of pointers
	{
		grain=2;											// pointers are data words
		while(**pLine&&((**pLine)!='}'))					// use up initialization upto }
		{
			count+=InitData(pLabel->m_pType,grain,pLine,1,1);		// calculate array size (inarray=1 ofptrs=1)
		}
	}

	if(**pLine!='}')										// make sure it ends with }
		g_Log.Error("Array initialisation: missing } sign",ERR_WARNING);
	else
		(*pLine)++;											// skip the }
	SkipSeps(pLine," \t");									// skip whitespaces

	if(pLabel->m_Size==0)									// calculate total array size in bytes
	{
		for(elements=1,dim=0;dim<4;dim++)					// calculate total number of elements
		{
			if(pLabel->m_Dim[dim]==0) break;				// no more dimensions
			if(pLabel->m_Dim[dim]>0) 							
				elements*=pLabel->m_Dim[dim];				// number of elements so far 
			else											// number of elements undefined in last dimension
			{
				pLabel->m_Dim[dim]=((count/grain)+elements-1)/elements;	// number of elements in last dimension (rounded up if needed)
				elements*=pLabel->m_Dim[dim];				// update total
				break;
			}
		}

		pLabel->m_Size=elements*grain;						// update total array size
	}

	if(count>pLabel->m_Size)								// check if not too big
	{
		g_Log.Error("Array initialisation too big for array size",ERR_WARNING);
	}
	else if(count<pLabel->m_Size)							// pad with zeros if needed
	{
		if((g_Symbols.pCurSeg->m_pDataseg)&&((m_Flags&0x0002)||((m_Flags&0x0001)&&((m_Flags&0x0004)==0))))			// are we in VAR ?
		{
			Dseg=g_Symbols.pCurSeg->m_pDataseg->m_Number;	// data segment to use
			indata=1;										// flag to remember it
		}
		else
			Dseg=g_Symbols.pCurSeg->m_Number;				// otherwise, use current code segment
		g_Output.CheckPC(Dseg);								// in case we just changed segment or VAR state
	
		if(grain==1)											
		{
			for(;count<pLabel->m_Size;count++)				// bytewise
				g_Output.EncodeByte(0,indata);
		}
		else
		{
			for(;count<pLabel->m_Size;count+=2)				// wordwise
				g_Output.EncodeWord(0,indata);
		}
	}

	return count;
}


//--------------------------------------------------------
// Create a label with a given scope
//--------------------------------------------------------
CLabel* CEngine::MakeLabel(STR Name, CType* pType, STR scope)
{
	CLabel* pLabel;
	STR temp;
	STR temp1;
	STR temp2;

	if((scope)&&(g_Symbols.pCurClass)&&((m_Flags&(CF_STATIC|CF_STATIC1))==0))	// class member, not static
	{
		temp=_strcata(Name,":");								// modify label as name:class
		temp1=_strcata(temp,g_Symbols.pCurClass->m_Name);
		free(temp);
	}	
	else
		temp1=_strdup(Name);									// so it can be freed

	if((scope)&&((m_Flags&(CF_PARAM|CF_PARAM1))==0))			// scope provided, not a parameter
	{
		if((scope[0]==0)&&(g_Symbols.pCurProc))					// empty scope, use default
			scope=g_Symbols.pCurProc->m_Name;					// which is procedure name
		if(scope[0])											// we have a scope
		{
			temp=_strcata(temp1,"@");							// modify label as name@scope
			temp2=_strcata(temp,scope);
			free(temp);
		}
		else
			temp2=_strdup(Name);								// so it can be freed										
	}
	else
		temp2=_strdup(Name);									// global label										

	pLabel=new CLabel(temp2,pType,g_Symbols.pCurSeg);			// create label object
	g_Symbols.Labels.insert(temp2,(PTR)pLabel);					// register it
	free(temp2);												// housekeeping

	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_Flags&CF_VAR)||((m_Flags&CF_VAR)&&!(m_Flags&CF_CTE1))))	// if VAR: or VAR inline
		pLabel->m_pSegment=g_Symbols.pCurSeg->m_pDataseg;		// put data in associated DSEG 
	else
		pLabel->m_pSegment=g_Symbols.pCurSeg;					// otherwise in current segment

	if(m_Flags&(CF_CTE1|CF_CONST|CF_CONST1))					// constant
		pLabel->m_Flags|=LF_CONST;								// set read-only flag
	if((m_Flags&CF_CTE)&&(!(m_Flags&CF_VAR1)))					// cte not modified as var
		pLabel->m_Flags|=LF_CONST;								// set read-only flag

	return pLabel;
}

/*/--------------------------------------------------------
// Modify label name with scope (proc name / macro number)
//--------------------------------------------------------
STR CEngine::ScopeLabel(STR name, int macronumber)
{
	STR s1;
	STR s2;
	char buf[6];

	if(strcmp(name,"$$")==0)								// anonymous label
	{
		sprintf(buf,"%04X",g_Symbols.m_LastAnon++);			// append unique number
		s2=_strcata(name,buf);								// format: $$01CA
		return s2;
	}

	if(g_Symbols.pCurProc)									// decorate with procedure name
	{
		s1=_strcata(name,"@");
		s2=_strcata(s1,g_Symbols.pCurProc->m_Name);			// label@procedure
		free(s1);
	}
	else
		s2=_strdup(name);									// for later

	if((m_pMacrobody)&&(name[0]!='_'))						// decorate with macro name (unless it starts with _ )
	{
		sprintf(buf,"%04X",macronumber);
		s1=_strcata(s2,"%");					
		free(s2);
		s2=_strcata(s1,buf);								// label%macronumber or label@proc%macronumber
		free(s1);
	}
	return s2;
}*/

//--------------------------------------------------------
// Resolve text when number is expected: alias, label, etc.
//--------------------------------------------------------
CValue CEngine::ResolveName(STR* pLine, int digits)
{
	CAVLnode* pNode;
	CLabel* pLabel;
	STR label;
	STR line;
	STR old;
	CValue val,index;
	int len;

	if(**pLine=='$')										// special $ label
	{
		(*pLine)++;											// skip the $
		if(**pLine=='>')									// $> means next $$ label
			label=g_Symbols.NextAnonym();	
		else if(**pLine=='<')								// $< means previous $$ label
			label=g_Symbols.PrevAnonym();	
		else if(strchr(" \t\n,;",**pLine))
		{
			if(!m_pTypedef)	
				val.Value=g_Symbols.pCurSeg->m_PC;			// $ alone means current counter
			else
				val.Value=m_CurrFlags;						// but inside Typedef it means current flags
			return val;
		}													// parse other $ names as labels or aliases
	}

	label=GrabLabel(pLine);									// isolate label name
	if(!label) return val;									// error: end of line (or malloc error)

	pNode=g_Symbols.Aliases.find(label);					// check if matches a text alias
	if(pNode)												// alias found
	{
		line=_strdup((CSTR)pNode->payload);					// make a copy of text alias
		if(!line) ;											// error: malloc
		len=strlen(line);									// remember text size
		old=line=_strcata(line,*pLine);						// add what's left on the line
		if(!line) ;											// error: malloc
		val=EvalExpression(&line,4,1);						// evaluate this (possibly recursive)
		(*pLine)+=(line)-(old)-len;							// adjust line ptr, how many chars were used up
		free(old);
		free(label);
		return val;
	}

	pLabel=g_Symbols.FindLabel(label,1);					// check labels
	if(!pLabel)												// error label not found
	{
		g_Log.Error("Label not found",ERR_ENDLINE);
		return val;
	}
	free(label);
	SkipSeps(pLine," \t");									// skip spaces
	val.Value=pLabel->m_Value;								// get value  

	while(1)												// array[i] or .member or complex notation: [][] or []. or .[] or .. or even more complex
	{
		if(**pLine=='[')									// array syntax
		{
			(*pLine)++;										// skip the [
			index=EvalExpression(pLine,4,1);				// get the index
			if(**pLine!=']')								// error: missing ] in array notation
				;
			val.Value+=index.Value;							// TODO: multiply index by data size (from label object)
			continue;										// in case it's complex
		}
		if(**pLine=='.')									// member syntax
		{
			(*pLine)++;										// skip the dot
			// TODO: check if structure or union (or object) add offset to value, check data type
			continue;										// in case it's complex
		}
		break;												// done with complex notation
	}
	
	return val;

}


//--------------------------------------------------------
// Class declaration	CLASS
//--------------------------------------------------------
int CEngine::Class(STR label, STR cmd, STR* pLine)
{
	// Syntax: Label CLASS PUBLIC/PRIVATE/PROTECTED Baseclass ABSTRACT FINAL IMPLEMENTS interface_list
	// or Label INTERFACE
	// Valid on next lines: IMPLEMENTS interface_list

	CLabel* pLabel;
	int mode=0;
	CClass* pClass;
	STR keyword=NULL;
	STR baseclass=NULL;
	STR name=NULL;

	if((m_pTypedef)||(m_pLabel))
	{
		g_Log.Error("CLASS/INTERFACE command illegal within TYPEDEF/STRUCT/UNION block",ERR_CRITICAL);
		return 1;
	}
	if((label==NULL)||(*label==0))							// error: 
	{
		g_Log.Error("No label provided for CLASS/INTERFACE",ERR_CRITICAL);
		return 1;
	}												
	
	if(g_Symbols.pCurProc)									// we're inside a procedure
	{
		g_Log.Error("ENDP assumed",ERR_WARNING);			// warning: ENDP assumed
		g_Symbols.pCurProc=NULL;							// exit current procedure
		m_Flags&=~CF_ALL;									// clear all flags
	}

	pClass=(CClass*)g_Symbols.FindLabel(label);				// see if it already exists 
	if(g_Symbols.Pass==1)									// first pass
	{
		if(pClass)											// label should not exist
		{
			g_Log.Error("Class declared twice",ERR_CRITICAL);		
			return 1;
		}
		else
		{
			pClass=new CClass(label);						// create label
			g_Symbols.Labels.insert(label,(PTR)pClass);		// register it
		}
	}
	else													// second pass
	{
		if(!pLabel)											// class should exist
			g_Log.Error("Class not found on pass 2",ERR_WARNING);	// should never happen
	}

	g_Symbols.pCurClass=pClass;								// remember we're in this class declaration: TODO:inner classes ?

	pClass->m_Flags|=LF_CLASS;								// set class flag
	if(strcmp(cmd,"INTERFACE")==0) 							// shortcut for CLASS INTERFACE
	{
		pClass->m_Flags|=LF_INTERFACE;						// set interface flag
		return 0;
	}

	while(g_Symbols.Pass==1)								// only on pass 1
	{
		SkipSeps(pLine," \t");								// skip spaces
		if(keyword) free(keyword);
		keyword=GrabLabel(pLine);							// grab next keyword					
		if((keyword==NULL)||(*keyword==0)) break;			// no more
		if(keyword[0]=='P')									// all inheritance keywords begin with P
		{
			if(strcmp(keyword,"PUBLIC")==0)
				pClass->m_Flags|=LF_PUBLIC;
			else if(strcmp(keyword,"PRIVATE")==0)
				pClass->m_Flags|=LF_PRIVATE;
			else if(strcmp(keyword,"PROTECTED")==0)
				pClass->m_Flags|=LF_PROTECTED;
			else
				g_Log.Error("Illegal keyword for CLASS",ERR_WARNING); 

			SkipSeps(pLine," \t");							// skip spaces
			baseclass=GrabLabel(pLine);						// grab baseclass name		
			if((baseclass==NULL)||(*baseclass==0))			// no base class name
			{
				g_Log.Error("Base class name missing",ERR_WARNING); 
				if(baseclass) free(baseclass);
			}
			else
			{
				pLabel=g_Symbols.FindLabel(baseclass);		// see if it already exists and check it
				free(baseclass);
				if(!pLabel)											
					g_Log.Error("Base class not found",ERR_WARNING); // does not exist
				else if((pLabel->m_Flags&LF_CLASS)==0)
					g_Log.Error("Base class is not a class",ERR_WARNING); 
				else if((pLabel->m_Flags&LF_INTERFACE)==1)
					g_Log.Error("Base class should not be an interface",ERR_WARNING); 
				else
					pClass->m_pBaseClass=(CClass*)pLabel;		// use it
			}
		}
		else if(strcmp(keyword,"ABSTRACT")==0)
		{
			if(m_Flags&LF_FINAL)
				g_Log.Error("Cannot be abstract and final",ERR_WARNING);	// warning: can't be final and abstract
			else
				m_Flags|=LF_ABSTRACT;
		}
		else if(strcmp(keyword,"FINAL")==0)
		{
			if(m_Flags&LF_ABSTRACT)
				g_Log.Error("Cannot be abstract and final",ERR_WARNING);	// warning: can't be final and abstract
			else
				m_Flags|=LF_FINAL;
		}
		else if(strcmp(keyword,"IMPLEMENTS")==0)
		{
			while(1)										// get list of interfaces implemented
			{
				SkipSeps(pLine," \t");						// skip spaces
				FindSeps(pLine,",");
				SkipSeps(pLine," \t");
				if(name) free(name);
				name=GrabLabel(pLine);						// grab interface name
				if((name==NULL)||(name[0]==0)) break;		// no more
				pLabel=g_Symbols.FindLabel(name);			// see if it already exists 
				free(name);
				if(pLabel)									// yes 
				{
					if((pLabel->m_Flags&LF_INTERFACE)==0)	// make sure it's an interface
						g_Log.Error("Not an interface, ignored by IMPLEMENTS",ERR_WARNING);	
					else
						pClass->m_Implements=new CChain(pLabel,pClass->m_Implements);	// add it to chain
				}
			}
		}
		else if(strcmp(keyword,"INTERFACE")==0)				// CLASS INTERFACE syntax
		{
			pClass->m_Flags=LF_INTERFACE|LF_ABSTRACT;		// interface and nothing else
			pClass->m_pBaseClass=NULL;
			pClass->m_Implements=NULL;
			break;
		}
	}
	if(keyword) free(keyword);

	return 0;
}

//--------------------------------------------------------
// Enumaration declaration	ENUM
//--------------------------------------------------------
int CEngine::Enum(STR label, STR cmd, STR* pLine)
{
	int start=0,step=1,stop[100];							// parameters for incrementation
	int v;													// current enum value
	int n;													// number of labels created so far
	int i;
	STR name=NULL;
	STR name2=NULL;
	CValue val;
	CLabel* pLabel;
	char* ptr1, *ptr2;
	char* pBuf;
	char Buf[100];
	int wildcard;

	if(g_Symbols.Pass>1) return 0;							// first pass only

	for(i=1;i<100;i++) stop[i]=0;							// init stop values

	if(**pLine=='(')										// parameters provided
	{
		(*pLine)++;
		start=GetNumber(pLine).Value;						// start value
		FindSeps(pLine,",)");
		if(**pLine==',')									// there is more
		{
			SkipSeps(pLine,", \t");
			step=GetNumber(pLine).Value;					// step value
			if(step==0) step=1;
			FindSeps(pLine,",)");
			for(i=0;**pLine==',';i++)						// as long as there are more end values
			{
				(*pLine)++;
				stop[i]=GetNumber(pLine).Value;				// grab a stop value
				FindSeps(pLine,",)");
			}
		}
		if(**pLine==')') (*pLine)++;						// skip final )
		SkipSeps(pLine," \t");								// and any spaces	
	}

	for(i=0,wildcard=0,n=1,v=start;i<100;)					// parse label list
	{
		if(wildcard==0)										// previous label had no wildcards or stop reached
		{
			if(n>1)											// except for first label
			{
				FindSeps(pLine,",");						// find next ,
				if(**pLine!=',') break;						// no more labels: done
				(*pLine)++;									// skip the ,
				SkipSeps(pLine," \t");						// and any space
			}
			if(name) free(name);
			name=GrabLabel(pLine,"#%");						// get new label, accept # and %
			if(name==NULL) break;							// no more: done
		}
		else if((step>0)&&(v>stop[i]))						// wildcard end value reached
		{
			i++;											// next end value
			wildcard=0;										// reset flag
			continue;										// next label
		}
		else if((step<0)&&(v<stop[i]))						// wildcard end value reached counting down
		{
			i++;
			wildcard=0;
			continue;
		}

		if(name2) free(name2);
		name2=_strdup(name);								// temporary copy
	
		if(strchr(name,'#'))								// wildcard # present
		{
			for(ptr1=name,pBuf=Buf,Buf[0]=0;(ptr2=strchr(ptr1,'#'))!=NULL;ptr1=ptr2+1)	// replace # with label number
			{
				pBuf=strncat(pBuf,ptr1,ptr2-ptr1);			// get first part
				pBuf+=ptr2-ptr1;							// adjust ptr
				pBuf+=sprintf(pBuf,"%d",n);					// insert number
				wildcard=1;									// set flags: don't grab new label
			}
			if(name2) free(name2);
			name2=_strdup(Buf);								// temporary copy
		}

		if(strchr(name,'%'))								// wildcard % present
		{
			for(ptr1=name2,pBuf=Buf;(ptr2=strchr(ptr1,'%'))!=NULL;ptr1=ptr2+1) // replace % with label value
			{
				pBuf=strncat(pBuf,ptr1,ptr2-ptr1);			// get first part
				pBuf+=ptr2-ptr1;							// adjust ptr
				pBuf+=sprintf(pBuf,"%d",v);					// insert number
				wildcard=1;									// set flags: don't grab new label
			}
			if(name2) free(name2);
			name2=_strdup(Buf);								// temporary copy
		}

		pLabel=new CLabel(name2,v);							// create label object
		g_Symbols.Labels.insert(name2,(PTR)pLabel);			// register it
		v+=step;											// next enum value
		n++;												// next label
	}	

	if(name) free(name);									// housekeeping
	if(name2) free(name2);

	return 0;
}

//--------------------------------------------------------
// Start defining a calling type	CALLDEF
//--------------------------------------------------------
int CEngine::CallDef(STR label, STR cmd, STR* pLine)
{
	m_InCalldef=1;
	if(g_Symbols.Pass>1) return 0;							// ignored at pass 2

	if((label==NULL)||(*label==0))							// error: no name provided for calling type
	{
		g_Log.Error("CALLDEF must have a name (missing label)",ERR_ENDLINE);		
		return 1;
	}
	if(m_pMacrobody)										// error: no macro declaration within a macro
	{
		g_Log.Error("Cannot use CALLDEF within a macro",ERR_ENDLINE);		
		return 1;
	}
	if(m_pCalltype)											// error: no call def within another
	{
		g_Log.Error("Nested CALLDEF are not allowed",ERR_ENDLINE);		
		return 1;
	}
										
	m_pCalltype=new CCalltype(label);						// create new call type
	g_Symbols.Calltypes.insert(label,(PTR)m_pCalltype);		// add it to calling types tree

	return 0;
}

//--------------------------------------------------------
// Parse the CALL macro
// --------------------
// Possible syntax:
//	CALL @PROC			symbolic
//  CALL *PTR			indirect
//  CALL @OBJECT.PROC	object
//  CALL *PTR->PROC		pointer
//  CALL(type) *Rx		register indirect (must indicate proc type)
//	CALL(class) *Rx->PROC register pointer (must indicate object class)
//--------------------------------------------------------
int CEngine::ParseCall(STR* pLine, STR macroname)
{
	STR obj=NULL;
	STR ptr=NULL;
	STR proc=NULL;
	CProc* pProc=NULL;
	int Flags=0;
	int Type=0;

	CLabel* pLabel1;
	CLabel* pLabel2;
	CValue val;
	STR* old;
	STR name1;
	STR name2;
	STR params;
	CMacro* pMac;
	STR cast=NULL;
	CClass* pClass=NULL;
	CAVLnode* pNode=NULL;

	params=*pLine;											// remeber current position (to pass to macro)

	if(**pLine=='(')										// CALL(cast) syntax
	{
		(*pLine)++;											// skip the ( sign
		cast=GrabLabel(pLine);								// grab type name
		if(**pLine==')')									// endmark
			(*pLine)++;										// skip the ) sign
		else
			g_Log.Error("Parentheses ) not closed",ERR_WARNING);
	}

	if(**pLine=='@')					
	{
		(*pLine)++;											// skip the @ sign
		name1=GrabLabel(pLine);
		pLabel1=g_Symbols.FindLabel(name1,1);				// check labels  TODO ajust scope parameter
		if(!pLabel1)										// error label not found
		{
			g_Log.Error("Label not found",ERR_ENDLINE);
			return 1;
		}
		if(pLabel1->m_Flags&0)				// TODO: check if it's an object
		{
			if(**pLine!='.')								// check syntax
			{
				g_Log.Error("Member proc should be called with @OBJ.PROC syntax",ERR_ENDLINE);
				return 1;
			}
			(*pLine)++;										// skip the dot
			name2=GrabLabel(pLine);
			pLabel2=g_Symbols.FindLabel(name2,1);			// check labels   TODO ajust scope parameter to look for member proc
			if(!pLabel2)											// error label not found
			{
				g_Log.Error("Label not found",ERR_ENDLINE);
				return 1;
			}
			Type=CT_OBJECT;
			pProc=(CProc*)pLabel2;
			proc=name2;
			obj=name1;
		}
		else												// not an object
		{
			Type=CT_SYMBOLIC;
			pProc=(CProc*)pLabel1;
			proc=name1;
		}
	}

	else if(**pLine=='*')
	{
		(*pLine)++;											// skip the * sign
		old=pLine;
		if((**pLine=='R')||((**pLine>='0')&&(**pLine<='9')))	// possible register
		{
			val=EvalExpression(pLine,0);					// grab register number (0 = trick for *Rn+)
			if((val.Value>=0)&&(val.Value<15)) 				// valid register number
			{
				if(cast==NULL)								// make sure there was a cast
				{
					g_Log.Error("CALL(cast) syntax required with a register pointer",ERR_ENDLINE);
					return 1;
				}
				if((**pLine=='-')&&((*pLine)[1]=='>'))		// register pointer to object
				{
					(*pLine)+=2;							// skip the arrow
					name2=GrabLabel(pLine);
					pLabel2=g_Symbols.FindLabel(name2,1);	// check labels   TODO ajust scope parameter to look for member proc
					if(!pLabel2)							// label not found
					{
						g_Log.Error("Label not found",ERR_ENDLINE);
						return 1;
					}
					pClass=(CClass*)g_Symbols.FindLabel(cast);	// see if it already exists 
					if(pClass==NULL)						// check if label is indeed a class
					{
						g_Log.Error("Invalid class name",ERR_ENDLINE);
						return 1;
					}
					Type=CT_REGPTR;
					pProc=(CProc*)pLabel2;
					proc=name2;
					ptr=cast;
				}
				else										// register pointer to fct
				{
					pNode=g_Symbols.Calltypes.find(cast);	// see if it exists
					if(pNode==NULL)
					{
						g_Log.Error("Invalid calling type",ERR_ENDLINE);
						return 1;
					}
					Type=CT_REGISTER;
				}
			}
			pLine=old;										// not a register, restore old pointer
		}

		if(old==pLine)										// not a register, check if pointer
		{
			name1=GrabLabel(pLine);
			pLabel1=g_Symbols.FindLabel(name1,1);			// check labels  TODO ajust scope parameter
			if(!pLabel1)									// label not found
			{
				g_Log.Error("Label not found",ERR_ENDLINE);
				return 1;
			}
			if(**pLine=='.')								// check syntax
			{
				g_Log.Error("Member proc should be called with *PTR->PROC syntax",ERR_ENDLINE);
				return 1;
			}
			else if((**pLine=='-')&&((*pLine)[1]=='>'))		// pointer to object
			{
				(*pLine)+=2;								// skip the arrow
				name2=GrabLabel(pLine);
				pLabel2=g_Symbols.FindLabel(name2,1);		// check labels   TODO ajust scope parameter to look for member proc
				if(!pLabel2)								// label not found
				{
					g_Log.Error("Label not found",ERR_ENDLINE);
					return 1;
				}
				Type=CT_PTR;
				pProc=(CProc*)pLabel2;
				proc=name2;
				ptr=name1;
			}
			else												// ptr to a regular proc
			{
				Type=CT_INDIRECT;
				pProc=(CProc*)pLabel1;
				proc=name1;
			}
		}
	}
	else
	{
			g_Log.Error("Illegal call syntax",ERR_ENDLINE);
			return 1;
	}

	// TODO: what if label is not a proc but a ptr to a proc (no calltype set) ?
	if((pProc==NULL)||(pProc->m_pCalltype==NULL)||(((CCalltype*)pProc->m_pCalltype)->m_pCaller==NULL))	// check if calling macro defined
	{
			g_Log.Error("No such CALL for this PROC",ERR_ENDLINE);
			return 1;
	}
	for(pMac=((CCalltype*)pProc->m_pCalltype)->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)	// find the right one
	{
		if(strcmp(pMac->m_Name,macroname)==0) break;			// found
	}
	if(pMac==NULL)												// not found
	{
			g_Log.Error("No such CALL for this PROC",ERR_ENDLINE);
			return 1;
	}
	
	*pLine=params;												// restore initial ptr
	if(pMac->Invoke(NULL,*pLine)>0)								// invoke macro
	{															// an error occured
		g_Log.Error("CALL macro invocation error",ERR_ENDLINE);
		return 0;
	}


	pLabel1=g_Symbols.FindLabel("$P_FLAGS",0);					// see if label already exists
	if(pLabel1==NULL)											// not yet
	{
		pLabel1=new CLabel("$P_FLAGS",NULL,NULL);				// create label object
		g_Symbols.Labels.insert("$P_FLAGS",(PTR)pLabel1);		// register it
	}
	pLabel1->m_Value=Flags;

	pLabel1=g_Symbols.FindLabel("$C_TYPE",0);					// see if label already exists
	if(pLabel1==NULL)											// not yet
	{
		pLabel1=new CLabel("$C_TYPE",NULL,NULL);				// create label object
		g_Symbols.Labels.insert("$C_TYPE",(PTR)pLabel1);		// register it
	}
	pLabel1->m_Value=Type;


	pMac->SetParam('N',proc);									// assing macro parameters (overwrite if needed)
	if(ptr) pMac->SetParam('P',ptr);
	if(obj) pMac->SetParam('O',obj);

	return Parse(pMac,NULL);									// recursive call to process the macro body
}

// TODO: for all labels, store type in m_pType 


// TODO: PROC* store calling type in m_pType (casted) set LF_PROC flag

// TODO: provide assembly-time flag with proc type
// TODO: labels shared by all macros within CALLDEF
// TODO: parameter passing PARAM PAR1,PAR2   CALL PROC1(LAB1,LAB2),RET1 (expand temporary macro)
// TODO: return value(s)  RETVAL RET1		RETURN VAL1
// TODO: check USES upon procedure call, issue warning if BL

/*  TODO: commands for classes
CLASS
INTERFACE
ABSTRACT
FINAL
PRIVATE
PUBLIC 
PROTECTED
NEW
DELETE
IMPLEMENTS
STATIC
SUPER
FORWARD
VIRTUAL
FRIEND

Other commands
NAMESPACE ?
CONST
MUTABLE
ENUM (first,step,end1,end2...) Label1,label%,labelz,label%b
EQU

CALL
CALLTYPE
Subcommands: PROLOG, EPILOG, CALLER  Label ok, if none use none/RETURN/CALL
  Flags: NEAR/FAR, GLOBAL/MEMBER/STATIC, VIRTUAL/FINAL, ADDRESS/REG/REGINC/INDEXED/OFFSET/INDIRECT/OBJECT/PTR, # of arguments?
  Expand require macro. Flags to be used in conditionnal assembly, if needed.Will need loops to pass parameters (issue MOV instructions)

CClass members

  m_Name string
  m_BaseClass class ptr
  m_Inherit: public, protected, private
  m_Flags abstract, final, interface 
  m_Implements list of class ptr
  m_Friends list of names (friend procs)
  m_pMembers list of labels (variables and -procs)

CProc members
flags: public/private/protected, virtual, final, abstract, static, forward/defined 
prolog, epilog, caller list of macro ptr with corresponding flags
*/



//--------------------------------------------------------
// Create/verify a label for a line of code
//--------------------------------------------------------
CLabel* CEngine::CodeLabel(STR Name, CType* pType)
{
	CLabel* pLabel;
	
	if(!g_Symbols.pCurSeg)
	{
		g_Log.Error("Internal error: no current segment",ERR_WARNING);
		return NULL;
	}

	pLabel=g_Symbols.FindLabel(Name,0);						// see if label exists (scope already provided)

	if(g_Symbols.Pass==1)									// pass 1
	{
		if(pLabel)											// label aready exists
			g_Log.Error("Label declared twice",ERR_BENIGN);

		pLabel=new CLabel(Name,g_Symbols.pCurSeg->m_PC,g_Symbols.pCurSeg,pType);	// create a new label with PC value
		g_Symbols.Labels.insert(Name,(PTR)pLabel);			// register it
	}
	else													// pass 2
	{
		if(!pLabel)											// label not found
		{
			g_Log.Error("Code label not found on pass 2",ERR_WARNING);
			return NULL;
		}
		if(pLabel->m_Value!=g_Symbols.pCurSeg->m_PC)		// value doesn't match pass 1
			g_Log.Error("Code label has different value on pass 2",ERR_WARNING);
	}
	return pLabel;
}

//--------------------------------------------------------
// Create/verify a label for data declaration
//--------------------------------------------------------
CLabel* CEngine::DataLabel(STR Name, CType* pType)
{
	CLabel* pLabel;

	pLabel=g_Symbols.FindLabel(Name,0);						// see if label exists (scope already provided)

	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_Flags&0x0002)||((m_Flags&0x0001)&&((m_Flags&0x0004)==0))))			// are we in VAR ?
	{
		if(g_Symbols.Pass==1)								// pass 1
		{
			if(pLabel)										// label aready exists
				g_Log.Error("Label declared twice",ERR_BENIGN);

			pLabel=new CLabel(Name,g_Symbols.pCurSeg->m_pDataseg->m_PC,g_Symbols.pCurSeg->m_pDataseg,pType);	// create a new label with current offset
			g_Symbols.Labels.insert(Name,(PTR)pLabel);		// register it
		}
		else												// pass 2
		{
			if(!pLabel)										// label not found
			{
				g_Log.Error("Data label not found on pass 2",ERR_WARNING);
				return NULL;
			}
			if(pLabel->m_Value!=g_Symbols.pCurSeg->m_pDataseg->m_PC)		// value doesn't match pass 1
				g_Log.Error("Data label has different value on pass 2",ERR_WARNING);
		}
		return pLabel;
	}
	else return CodeLabel(Name,pType);							// not in VAR, use current code segment
}
