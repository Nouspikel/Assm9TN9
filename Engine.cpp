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
#include <stdlib.h>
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
#include "Listfile.h"
#include "Symbols.h"
#include "Engine.h"

extern CTMS9900 g_Assm99;
extern CSymbols g_Symbols;
extern CObjectfile g_Output;
extern CLogfile g_Log;
extern CListfile g_List;
extern CEngine g_Engine;

typedef int (CEngine::*PFCT)(STR,STR,STR*);	
//--------------------------------------------------------
// Constructor
//--------------------------------------------------------
CEngine::CEngine()
{
	STR Commands[]={"ALIAS","ALIGN","ALLOW","AORG","CALLDEF","CALLER","CEND","CLASS","CLONE","CONST","COPY","CSEG","CTE","DEF","DELETE","DEMAND","DEND","DSEG",
		"ELIF","ELSE","ELSEIF","END","ENDC","ENDIF","ENDM","ENDN","ENDP","ENDT","ENUM","EPILOG","EQU","EVEN","FINAL","FLAGS","FOR","FORBID","FORWARD","FRIEND","GLOBAL","IF","IMPLEMENTS",
		"INCLUDE","INTERFACE","LOCAL","LOOP","MACRO","MOVE","MUTABLE","NAMESPACE","NEW","NEXT","OPTIONS","PARAMS","PEND","PRAGMA","PRIVATE","PROC","PROCW","PROLOG","PROTECTED","PSEG","PUBLIC","PUTRETVAL",
		"REF","REPEAT","REQU","RETVAL","RORG","ROTATE","SETPAR","SIZE","SREF","STATIC","STRUCT","TYPEDEF","UNION","UNTIL","USES","USING","VALID","VAR","WHILE"};

	PFCT Values[]={Alias,Align,Allow,Aorg,CallDef,Macro,SegEnd,Class,Clone,VarCte,Include,Segment,VarCte,Def,DeleteObject,Demand,SegEnd,Segment,
		EndBlock,EndBlock,EndBlock,EndBlock,EndClass,EndBlock,EndBlock,EndNamespace,EndProc,EndType,Enum,Macro,Equate,Even,VarCte,Enum,Ifs,Forbid,Forward,Friend,VarCte,Ifs,Implements,
		Include,Class,VarCte,EndBlock,Macro,Move,VarCte,Namespace,NewObject,EndBlock,0,Params,SegEnd,Pragma,VarCte,Proc,Proc,Macro,VarCte,Segment,VarCte,PutRetval,
		Ref,Macro,Equate,Retval,Rorg,Rotate,SetPar,Size,Ref,VarCte,Struct,Typdef,Struct,Ifs,Uses,Using,Valid,VarCte,Ifs}; // !!! Increase number below !!!

	m_pMacrobody=NULL;												// init member variables
	m_pLabel=NULL;
	m_pCalltype=NULL;
	m_TypeType=0;
	m_MacroNumber=0;
	m_Depth=0;
	m_InCalldef=0;
	m_InMacro=0;
	m_CmdFlags=0;
	m_InLoop=0;
	m_Recursivity=10;
	m_MaxLoops=100;

	m_Commands.create_balanced((STR*)&Commands,(PTR*)&Values,0,81);	// preset tree with legal commands  !!! INCREASE THIS NUMBER WHEN ADDING COMMANDS !!!

	STR Macnames[]={"GETRETVAL","IMMEDATA","PASSPARAMS","PUTRETVAL"};
	CMacro* Macptrs[]={&m_GetRetval,&m_ImmedData,&m_PassParams,&m_PutRetval};

	m_PassParams.Declare("PASSPARAMS",NULL);				// create special macro for calling
	m_GetRetval.Declare("GETRETVAL",NULL);
	m_PutRetval.Declare("PUTRETVAL",NULL);
	m_ImmedData.Declare("IMMEDATA",NULL);
	g_Symbols.Macros.create_balanced((STR*)&Macnames,(PTR*)&Macptrs,0,3);	// add it to macro tree
	m_NewDel.Declare("MOVE",NULL);							// this one is not in the tree
}

//--------------------------------------------------------
// Finish initialization in case g_Symbols resets all tables
//--------------------------------------------------------
void CEngine::Init()
{	
	CCalltype* pCalltype;
	CMacro* pMacro;

	m_pTypeEquate=new CType("EQUATE",2,2);					// create default type objects
	g_Symbols.Types.insert(m_pTypeEquate->m_Name,(PTR)m_pTypeEquate);		// insert it into tree
	m_pTypeCodelabel=new CType("CODELABEL",2,2,TF_CODE,TF_TEXT,TF_NUM);	
	g_Symbols.Types.insert(m_pTypeCodelabel->m_Name,(PTR)m_pTypeCodelabel);	
	
	pCalltype=new CCalltype("CT_NONE_BL");					// create new call type
	g_Symbols.Calltypes.insert("CT_NONE_BL",(PTR)pCalltype);		// add it to calling types tree
	pMacro = new CMacro;									// create new macro
	pCalltype->Add(pMacro,1,"CALL");						// add it to list
	pMacro->AppendLine(" PASSPARAMS");
	pMacro->AppendLine(" BL @%N");							// add line to macro body
	pMacro->AppendLine(" GETRETVAL");
	pMacro->Declare("CALL","");								// give name, process argument declaration

	
	pMacro=new CMacro;										// create new macro
	pCalltype->Add(pMacro,2,"RETURN");						// add it to list
	pMacro->AppendLine(" PUTRETVAL %1");
	pMacro->AppendLine(" B *11");							// add line to macro body
	pMacro->Declare("RETURN","");							// give name, process argument declaration
	
	pCalltype=new CCalltype("CT_NONE_BLWP");				// create new call type
	g_Symbols.Calltypes.insert("CT_NONE_BLWP",(PTR)pCalltype);		// add it to calling types tree
	pMacro=new CMacro;										// create new macro
	pCalltype->Add(pMacro,1,"CALL");						// add it to list	
	pMacro->AppendLine(" PASSPARAMS");
	pMacro->AppendLine(" BLWP @%N");						// add line to macro body
	pMacro->AppendLine(" GETRETVAL");
	pMacro->Declare("CALL","");								// give name, process argument declaration

	pMacro = new CMacro;									// create new macro
	pCalltype->Add(pMacro,2,"RETURN");						// add it to list	
	pMacro->AppendLine(" PUTRETVAL %1");
	pMacro->AppendLine(" RTWP");							// add line to macro body
	pMacro->Declare("RETURN","");							// give name, process argument declaration

	Reset();
}

//--------------------------------------------------------
// Enter next pass
//--------------------------------------------------------
void CEngine::Reset()
{
	m_PassParams.m_Invocations=0;							// reset invocation counters for special macros (not in tree)
	m_GetRetval.m_Invocations=0;						
	m_PutRetval.m_Invocations=0;						
	m_ImmedData.m_Invocations=0;
	m_NewDel.m_Invocations=0;
	m_CmdFlags=0;
	g_Symbols.pCurTypedef=NULL;				
	g_Symbols.CurFlags=0;	
	m_pMacrobody=NULL;
	m_pLabel=NULL;
	m_pCalltype=NULL;
	m_TypeType=0;
	m_MacroNumber=0;
	m_Depth=0;
	m_InCalldef=0;
	m_InMacro=0;
	m_NbLoops=0;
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
	CClass* pClass;
	int ret,falseif=0,trueif=0,doneif=0;
	int macronumber=m_MacroNumber;
	char* buf="      ";

	// Initialize
	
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
	else 
		return 0;											// neither file nor macro: nothing to do
	m_Depth++;												// nesting level

	while(1)												// one line at a time
	{
	try
	{
		// Aquire next line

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
			g_List.SourceLine(line,g_Symbols.Pass,pMacro->m_Name);		// list line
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
			g_List.SourceLine(line,g_Symbols.Pass,NULL);	// list line
		}
		if(g_Symbols.pCurSeg)								// list current address
		{
			g_List.Address(g_Symbols.pCurSeg->m_PC,g_Symbols.pCurSeg->m_Number,0);	// code segment
			if(g_Symbols.pCurSeg->m_pDataseg)
				g_List.Address(g_Symbols.pCurSeg->m_pDataseg->m_PC,g_Symbols.pCurSeg->m_pDataseg->m_Number,1);	// data segment
		}


		g_Symbols.CurLine=old=line;							// remember start point
		if(*line==0) continue;								// empty line, ignore

		// Macro declarations

		if(m_InMacro)										// inside macro declaration
		{
			FindSeps(&line," \t");							// skip label, if any
			SkipSeps(&line," \t\n");						// skip spaces
			opcode=GrabLabel(&line);						// grab opcode (or instruction or macro)
			SkipSeps(&line," \t\n");						// skip spaces
			FindSeps(&line," \t");							// skip operands, if any
			SkipSeps(&line," \t\n");						// skip spaces
			if(line[0]==';') *line=0; 						// do not include ; comments in macro body
			if((m_InMacro==1)&&(strcmp(opcode,"ENDM")==0))	// regular macro or calltype
			{
				m_InMacro=0;								// end of macro body, clear flag
				m_pMacrobody=NULL;							// clear ptr
			}
			else if(((m_InMacro==2)&&(strcmp(opcode,"ENDP")==0))||((m_InMacro==3)&&(strcmp(opcode,"ENDC")==0)))	//  cloning a PROC or a CLASS
			{
				if(g_Symbols.Pass<2) m_pMacrobody->AppendLine(old);				// add last line to macro body
				pMac=m_pMacrobody;							// remember for later
				m_InMacro=0;								// end of macro body, clear flag
				m_pMacrobody=NULL;							// clear ptr
				pMac->Invoke(NULL,NULL);					// invoke it right away
				if(ret=Parse(pMac,NULL))					// recursive call to process the macro body
				{											// an error occured
					if(filename)
					{
						g_Symbols.pSource=pOldSource;		// restore parent file ptr (if any)
						g_Symbols.CurLine=NULL;				// no more current line
					}
					return ret;								// return the error code
				}
			}
			else if(m_InLoop==1)							// REPEAT-UNTIL loop
			{
				m_pMacrobody->AppendLine(old);				// add line to macro body
				if(strcmp(opcode,"UNTIL")==0)
				{
					if(m_NestedLoops)						// we're in a nested loop
					{
						m_NestedLoops--;					// decrease nesting level
					}
					else
					{
						pMac=m_pMacrobody;					// remember for later
						m_InMacro=m_InLoop=0;				// end of macro body, clear flag
						m_pMacrobody=NULL;					// clear ptr
						pMac->Invoke(NULL,NULL);			// invoke it right away
						if(ret=Parse(pMac,NULL))			// recursive call to process the macro body
						{									// an error occured
							if(filename)
							{
								g_Symbols.pSource=pOldSource;	// restore parent file ptr (if any)
								g_Symbols.CurLine=NULL;		// no more current line
							}
							return ret;						// return the error code
						}
					}
				}
				else if(strcmp(opcode,"REPEAT")==0)			// nested loop
				{
					m_NestedLoops++;						// increase nesting level
				}
			}
			else if(m_InLoop==2)							// WHILE-LOOP loop
			{
				m_pMacrobody->AppendLine(old);				// add line to macro body
				if(strcmp(opcode,"LOOP")==0)
				{
					if(m_NestedLoops)						// we're in a nested loop
					{
						m_NestedLoops--;					// decrease nesting level
					}
					else
					{
						pMac=m_pMacrobody;					// remember for later
						m_InMacro=m_InLoop=0;				// end of macro body, clear flag
						m_pMacrobody=NULL;					// clear ptr
						pMac->Invoke(NULL,NULL);			// invoke it right away
						pMac->SetParam('Z',"1");			// set flag for WHILE
						if(ret=Parse(pMac,NULL))			// recursive call to process the macro body
						{									// an error occured
							if(filename)
							{
								g_Symbols.pSource=pOldSource;	// restore parent file ptr (if any)
								g_Symbols.CurLine=NULL;		// no more current line
							}
							return ret;						// return the error code
						}
					}
				}
				else if(strcmp(opcode,"WHILE")==0)			// nested loop
				{
					m_NestedLoops++;						// increase nesting level
				}
			}
			else if(m_InLoop==3)							// FOR-NEXT loop
			{
				m_pMacrobody->AppendLine(old);				// add line to macro body
				if(strcmp(opcode,"NEXT")==0)
				{
					if(m_NestedLoops)						// we're in a nested loop
					{
						m_NestedLoops--;					// decrease nesting level
					}
					else
					{
						pMac=m_pMacrobody;					// remember for later
						m_InMacro=m_InLoop=0;				// end of macro body, clear flag
						m_pMacrobody=NULL;					// clear ptr
						pMac->Invoke(NULL,NULL);			// invoke it right away
						pMac->SetParam('Z',"1");			// set flag for FOR
						if(ret=Parse(pMac,NULL))			// recursive call to process the macro body
						{									// an error occured
							if(filename)
							{
								g_Symbols.pSource=pOldSource;	// restore parent file ptr (if any)
								g_Symbols.CurLine=NULL;		// no more current line
							}
							return ret;						// return the error code
						}
					}
				}
				else if(strcmp(opcode,"FOR")==0)			// nested loop
				{
					m_NestedLoops++;						// increase nesting level
				}
			}
			else if(g_Symbols.Pass<2)						// only on pass 1
				m_pMacrobody->AppendLine(old);				// add line to macro body
			continue;										// next line
		} // macro declaration

		if(strchr("*;\n\r",*line)) continue;				// end mark or comment line, ignore

		// Alias resolution

		while(1)											// alias processing loop
		{
			label=g_Assm99.GrabLabel(&line);				// grab label, if any
			g_Assm99.SkipSeps(&line," \t\n");				// skip spaces
			opcode=GrabLabel(&line);						// grab opcode (or instruction or macro)

			if((pNode=g_Symbols.Aliases.find(opcode)))		// check if it's an alias
			{
				line2=(char*)malloc(strlen(label)+1+strlen((STR)&(*pNode->payload))+strlen(line));	// make room for new version
				if(!line2) return 0;						// malloc error
				*line2=0x00;								// init as empty string
				memcpy(line2,label,strlen(label));			// start with label (if any)
				strcat(line2," ");							// obligatory space
				strcat(line2,(STR)&(*pNode->payload));		// alias expansion
				strcat(line2,line);							// anything still on the line, after the opcode
				if(label) free(label);			
				if(opcode) free(opcode);
				line=label=opcode=NULL;
				line=line2;									// replace with new version
			}												// do it again (for nested aliases)
			else break;										// not an alias								
		} // alias

		g_Assm99.SkipSeps(&line," \t\n");					// skip spaces
		if((strchr(";\n\r",*line))&&(*label==0)&&(*opcode==0)) continue;	// empty line, ignore

		// Conditional assembly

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
			{
				if(!EvalCondition(&line,1))	continue;		// new logical condition is false, nothing changed			
				falseif=0;									// new condition is true: resume processing with this line
				trueif=1;
				continue;
			}
			else continue;									// otherwise skip line
		} // condition skipped

		// Label-only line

		if((*label!=0)&&(*opcode==0))						// label-only line
		{
			s1=g_Symbols.ScopeLabel(label);					// generate decorated name
			CodeLabel(s1);									// check/create it
			free(s1);
		}

		// Opcodes

		else if((pNode=g_Assm99.FindOpcode(opcode)))					// check if it's an opcode
		{
			if(g_Symbols.pCurTypedef)
			{
				g_Log.Error("No opcodes allowed within TYPEDEF/STRUCT/UNION",ERR_ENDLINE,1);
				continue;
			}
			if((g_Symbols.pCurProc)&&(g_Symbols.pCurProc->m_Flags&LF_ABSTRACT))
			{
				g_Log.Error("No opcodes allowed within an ABSTRACT proc",ERR_ENDLINE,1);
				continue;
			}
			if(label&&label[0])								// label included
			{
				s1=g_Symbols.ScopeLabel(label);				// generate decorated name
				CodeLabel(s1);								// check/create it
				free(s1);
			}
			g_Symbols.IsInit();								// init symbols, if needed
			g_Assm99.Assemble((int)pNode->payload,&line);	// assemble it
		} // opcodes

		// Assembler command

		else if((pNode=m_Commands.find(opcode)))			// check if it's an assembler command
		{
			if(strcmp(opcode,"PRAGMA")!=0)	g_Symbols.IsInit();	// init symbols, if needed
			ret=Command(label,opcode,pNode->payload,&line);	// process command
			switch(ret)										// handle some special cases upon return
			{
			case -1: 										// fatal error encountered 
				if(falseif||trueif)	
					g_Log.Error("IF without matching ENDIF",ERR_WARNING); // IF without matching ENDIF
				m_Depth--;									// one less nesting level
				if(filename)
				{
					g_Symbols.pSource=pOldSource;			// restore parent file ptr (if any)
					g_Symbols.CurLine=NULL;					// no more current line
				}
				return 0;									// do not propagate error
			case 1:											// benign error
				continue;									// next line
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
		} // command

		// Data declaration

		else if(((strcmp(opcode,"PROC")!=0)||(*line=='*'))&&(pNode=g_Symbols.Types.find(opcode)))		// check if it's a data type (accept PROC* not PROC)
		{
			g_Symbols.IsInit();								// init symbols, if needed
			DeclareData(label,opcode,pNode->payload,&line);	// process it
		}

		// Object declaration

		else if((pClass=g_Symbols.FindClass(opcode)))		// check if it's a class name	
		{
			g_Symbols.IsInit();								// init symbols, if needed
			DeclareObject(label,pClass,&line);				// declare an object
		}

		// Macro invocation

		else if((pNode=g_Symbols.Macros.find(opcode)))		// check if it's a macro
		{
			if(m_Depth>=m_Recursivity)						// check nesting level
			{
				g_Log.Error("Too many nested macros",ERR_CRITICAL);		
				continue;
			}
			if(label&&label[0])								// label included
			{
				s1=g_Symbols.ScopeLabel(label);				// generate decorated name
				CodeLabel(s1);								// check/create it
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
		} // macro

		// Caller macro

		else if(m_pCallerChain&&m_pCallerChain->Find(opcode))	// check if known caller macro
		{
			if((g_Symbols.pCurProc)&&(g_Symbols.pCurProc->m_Flags&LF_ABSTRACT))
			{
				g_Log.Error("No code allowed within an ABSTRACT proc",ERR_ENDLINE,1);
				continue;
			}
			ParseCall(&line,opcode);
		} // caller

		// Epilog macro

		else if(g_Symbols.pCurProc&&g_Symbols.pCurProc->m_pCalltype&&g_Symbols.pCurProc->m_pCalltype->m_pEpilog)	// we're inside a proc with epilogs
		{
			for(pMac=g_Symbols.pCurProc->m_pCalltype->m_pEpilog;pMac!=NULL;pMac=pMac->m_pNext)	// scan all epilogs by name
			{
				if(strcmp(opcode,pMac->m_Name)==0)			// found a match
				{
					if(pMac->Invoke(NULL,line)>0)			// process the invocation
					{														// an error occured
						g_Log.Error("PROC epilog invocation error",ERR_ENDLINE);
						if(filename)
						{
							g_Symbols.pSource=pOldSource;	// restore parent file ptr (if any)
							g_Symbols.CurLine=NULL;			// no more current line
						}
						return 0;
					}
					if(g_Symbols.pCurProc->m_Name) pMac->SetParam('N',g_Symbols.pCurProc->m_Name);	// pass proc name as a macro param
					if(g_Symbols.pCurProc->m_pClass) pMac->SetParam('C',g_Symbols.pCurProc->m_pClass->m_Name); // %C will be class name
					_itoa(g_Symbols.pCurProc->m_Size&0xFFFF,buf,10);			
					pMac->SetParam('S',buf);				// %S will be proc size  
					ret=Parse(pMac,NULL);					// recursive call to process the macro body
					if(ret>0) 
					{
						if(filename)
						{
							g_Symbols.pSource=pOldSource;			// restore parent file ptr (if any)
							g_Symbols.CurLine=NULL;					// no more current line
						}
						return ret;
					} // if ret
				} // if match
			} // for loop
		} // epilog

		else
			g_Log.Error("Illegal opcode or instruction",ERR_MISCODE,1);
	} // while line

	catch(int level)
	{
		if(level<4) continue;
		else 
		{
			if(filename)
			{		
				g_Symbols.pSource=pOldSource;				// restore parent file ptr (if any)
				g_Symbols.CurLine=NULL;						// no more current line
			}
			return level;
		}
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
	
	if(g_Symbols.pCurTypedef)								// inside a type definition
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

	FindSeps(pLine,"\"'");									// find delimiter
	delimiter[0]=**pLine;									// memorize it
	old=++(*pLine);											// skip it
	FindSeps(pLine,delimiter);								// find the next one
	**pLine=0;

	if(m_Depth>=m_Recursivity)								// check nesting level
	{
		g_Log.Error("Too many nested files",ERR_CRITICAL,1);		
		return 1;
	}

	return Parse(NULL,old);									// parse included file
}

//--------------------------------------------------------
// Macro declaration			MACRO PROLOG EPILOG CALLER REPEAT WHILE FOR
//--------------------------------------------------------
int CEngine::Macro(STR label, STR cmd, STR* pLine)
{
	char Buf[20];
	char* pBuf=Buf;
	STR s;
	STR s2;
	CAVLnode* pNode;
	STR caller="CALL";
	STR epilog="RETURN";

	if((m_InCalldef==0)&&((strcmp(cmd,"PROLOG")==0)||(strcmp(cmd,"EPILOG")==0)||(strcmp(cmd,"CALLER")==0)))		// PROLOG, EPILOG or CALLER
	{
		g_Log.Error("PROLOG, EPILOG and CALLER only valid within a CALLDEF",ERR_CRITICAL,1);		
		return 1;
	}
	else if((strcmp(cmd,"MACRO")==0)&&(m_pCalltype!=NULL))	// MACRO
	{
		g_Log.Error("MACRO invalid within a CALLDEF",ERR_CRITICAL,1);		
		return 1;
	}
	if(m_InMacro)											// error: no macro declaration within a macro
	{
		g_Log.Error("Cannot declare a macro within another",ERR_CRITICAL,1);		
		return 1;
	}

	m_InMacro=1;											// remember we're in a macro body

	if(strcmp(cmd,"MACRO")==0)								// MACRO
	{
		if(g_Symbols.Pass>1) return 0;						// skip it at pass 2
		if((label==NULL)||(*label==0))						// error: no name provided for macro
		{
			g_Log.Error("MACRO must have a name (missing label)",ERR_CRITICAL,1);		
			return 1;
		}
										
		m_pMacrobody=new CMacro;							// create new macro
		g_Symbols.Macros.insert(label,(PTR)m_pMacrobody);	// add it to macro tree
		m_pMacrobody->Declare(label,*pLine);				// process argument declaration
	}
	else if(strcmp(cmd,"PROLOG")==0)						// PROLOG
	{
		if(g_Symbols.Pass>1) return 0;						// skip it at pass 2
		if(m_pCalltype->m_pProlog!=NULL)
		{
			g_Log.Error("Overwriting existing $PROLOG macro",ERR_BENIGN,1);	
			m_pMacrobody=m_pCalltype->m_pProlog;			// reuse old prolog
		}
		else
		{
			m_pMacrobody=new CMacro;						// create new macro
			m_pCalltype->Add(m_pMacrobody,0);				// add it as prolog
		}
		if((label!=NULL)&&(*label!=0))						// label provided
			g_Log.Error("Label ignored, $PROLOG forced",ERR_BENIGN,1);

		m_pMacrobody->Declare("$PROLOG",*pLine);			// process argument declaration
	}
	else if(strcmp(cmd,"CALLER")==0)						// CALLER
	{
		if(g_Symbols.Pass>1) return 0;						// skip it at pass 2
		if((label!=NULL)&&(*label!=0))						// name provided
			caller=label;									// use it

		m_pMacrobody=m_pCalltype->Add(m_pMacrobody,1,caller);	// see if name exists
		if(m_pMacrobody==NULL)								// not yet
		{
			m_pMacrobody = new CMacro;						// create new macro
			m_pCalltype->Add(m_pMacrobody,1,caller);		// add it to list	
		}
		else
		{
			g_Log.Error("Overwriting existing CALLER macro",ERR_BENIGN,1);
			m_pMacrobody->Reset(0x03);						// forget contents and params	
		}
		m_pMacrobody->Declare(caller,*pLine);				// give name, process argument declaration
	}
	else if(strcmp(cmd,"EPILOG")==0)						// EPILOG
	{
		if(g_Symbols.Pass>1) return 0;						// skip it at pass 2
		if((label!=NULL)&&(*label!=0))						// name provided
			epilog=label;									// use it

		m_pMacrobody=m_pCalltype->Add(m_pMacrobody,2,epilog);	// see if name exists
		if(m_pMacrobody==NULL)								// not yet
		{
			m_pMacrobody = new CMacro;						// create new macro
			m_pCalltype->Add(m_pMacrobody,2,epilog);		// add it to list	
		}
		else
		{
			g_Log.Error("Overwriting existing EPILOG macro",ERR_BENIGN,1);
			m_pMacrobody->Reset(0x03);						// forget contents and params	
		}
		m_pMacrobody->Declare(epilog,*pLine);				// give name, process argument declaration
	}
	else if((strcmp(cmd,"REPEAT")==0)||(strcmp(cmd,"WHILE")==0)||(strcmp(cmd,"FOR")==0))	// create new loop
	{
		if(strcmp(cmd,"REPEAT")==0)
			m_InLoop=1;										// remember loop type
		else if(strcmp(cmd,"WHILE")==0)
			m_InLoop=2;										
		else if(strcmp(cmd,"FOR")==0)
			m_InLoop=3;										
		if((label!=NULL)&&(*label!=0)&&(m_InLoop!=3))		// label provided
			g_Log.Error("Label ignored before REPEAT or WHILE",ERR_BENIGN,1);
		m_NestedLoops=0;
		m_NbLoops++;										// unique loop number
		sprintf(pBuf,"$LOOP$%d",m_NbLoops);					// coin macro name

		if(g_Symbols.Pass<2)								// pass 1
		{								
			m_pMacrobody=new CMacro;						// create new macro   
			g_Symbols.Macros.insert(Buf,(PTR)m_pMacrobody);	// add it to macro tree
			m_pMacrobody->Declare(Buf,NULL);				// no argument declaration
		}
		else												// pass 2
		{
			pNode=g_Symbols.Macros.find(Buf);				// find previous macro
			m_pMacrobody=(CMacro*)pNode->payload;
			m_pMacrobody->Reset(0x07);						// empty it
		}
		if(m_InLoop==2)										// WHILE loop
		{
			s=_strcata(" WHILE ",*pLine);					// reconstiture the WHILE statement
			m_pMacrobody->AppendLine(s);					// save it at top of macro body
			free(s);
		}
		else if(m_InLoop==3)								// FOR loop
		{
			s=GrabString(pLine,1);							// grab quoted string: initialization
			s=_strcata(" ",s,2);							// add leading space
			if(label)
				s=_strcata(label,s,2);						// add leading label, if any
		
			if(**pLine!=',')								// skip mandatory comma
			{
				g_Log.Error("Expected syntax: FOR quoted_string,quoted_string,quoted_string",ERR_ENDLINE);
				return 0;
			}
			else (*pLine)++;

			s2=GrabString(pLine,1);							// grab quoted string: condition
			if((s2==NULL)||(s2==""))						// thre must be one
			{
				g_Log.Error("FOR condition is mandatory",ERR_MISCODE,1);
				if(s2) free(s2);
				s2=_strdup(" 0");							// always false
			}	
			
			m_pMacrobody->AppendLine(" IF %Z==1");
			m_pMacrobody->AppendLine(s);					// initialization line
			free(s);
			
			m_pMacrobody->AppendLine(" ELSE");
			while(**pLine==',')
			{
				(*pLine)++;									// skip the comma
				s=GrabString(pLine,1);						// grab quoted string: incrementation
				s=_strcata(" ",s,2);						// add leading space
				m_pMacrobody->AppendLine(s);	
				free(s);
			}
			m_pMacrobody->AppendLine(" ENDIF");
			
			s=_strcata(" FOR ",s2,2);						// isolated condition
			m_pMacrobody->AppendLine(s);
			free(s);
		}
	}
	return 0;
}

//--------------------------------------------------------
// Set macro parameter		SETPAR	
//						
// Syntax: SETPAR c,"value" set %c as "value" (which could be "%n" to copy another param)
// or	   SETPAR c			set %c as NULL
// or	   SETPAR c,*d		set %c to the value of param indicated inside %d (i.e. %d first char should be 0-9 A-Z)
//--------------------------------------------------------
int CEngine::SetPar(STR label, STR cmd, STR* pLine)
{
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";		// valid macro names
	char c,c2;
	STR s;
	
	if(g_Symbols.pCurMacro==NULL)							// sanity checks
	{
		g_Log.Error("SETPAR is only valid within a macro",1);
		return 1;
	}

	if(strchr(Valid,**pLine)==NULL)
	{
		g_Log.Error("Invalid macro parameter name (valid: 0-9, A-Z)",ERR_MISCODE,1);
		return 1;
	}
	
	c=**pLine;												// memorize parameter name
	(*pLine)++;												// skip it
	if(**pLine!=',')										// is there a second argument ?
	{
		g_Symbols.pCurMacro->SetParam(c,NULL);				// no: remove parameter
		return 0;
	}
	(*pLine)++;												// skip the comma

	if(**pLine=='*')										// indirection:  *x means parameter name is inside parameter x
	{
		(*pLine)++;											// skip the *
		if(strchr(Valid,**pLine)==NULL)
		{
			g_Log.Error("Invalid macro parameter name (valid: 0-9, A-Z)",ERR_MISCODE,1);
			return 1;
		}
		s=g_Symbols.pCurMacro->GetParam(**pLine);			// get pointer parameter
		(*pLine)++;											// skip it
		if((s==NULL)||(strchr(Valid,s[0])==NULL))			// make sure first char is a valid parameter name
		{
			g_Log.Error("Invalid indirect macro parameter name",ERR_MISCODE,1);
			return 1;
		}
		else
		{
			c2=s[0];										// memorize it
			free(s);
			s=g_Symbols.pCurMacro->GetParam(c2);			// get indicated parameter
		}
	}
	else
		s=GrabString(pLine,1);								// grab quoted string

	g_Symbols.pCurMacro->SetParam(c,s);						// set parameter
	free(s);
	return 0;
}

//--------------------------------------------------------
// Rotate macro parameters		ROTATE
//--------------------------------------------------------
int CEngine::Rotate(STR label, STR cmd, STR* pLine)
{
	CValue val;
	STR sep=NULL;

	if(g_Symbols.pCurMacro==NULL)
	{
		g_Log.Error("ROTATE is only valid within a macro",ERR_MISCODE,1);
		return 1;
	}
	
	val=EvalExpression(pLine,4);							// grab shift value (0=pop greedy parameter)

	if(**pLine==',')										// there's more
	{
		(*pLine)++;											// skip the comma
		sep=GrabString(pLine,1);							// grab quoted string
	}

	g_Symbols.pCurMacro->Rotate(val.Value,sep);				// rotate parameters, extract value from greedy param, if any.
	return 0;					
}

//--------------------------------------------------------
// Text alias				ALIAS
//--------------------------------------------------------
int CEngine::Alias(STR label, STR cmd, STR* pLine)
{
	STR s;

	if((label==NULL)||(*label==0))							// error: no name provided for alias
	{
		g_Log.Error("No label provided for ALIAS",ERR_MISCODE,1);
		return 1;
	}

	s=_strdup(*pLine);										// copy rest of text
	if(s) g_Symbols.Aliases.insert(label,(PTR)s);			// create alias

	return 0;					
}

//--------------------------------------------------------
// Basic data type definition	TYPEDEF
//
// Syntax TYPEDEF STRUCT/UNION/typetoclone
// Short syntax: TYPEDEF {size,align,demand,forbid,allow}
//--------------------------------------------------------
int CEngine::Typdef(STR label, STR cmd, STR* pLine)
{
	STR clone;
	CAVLnode* pNode;
	CType* pType;
	CValue val;

	if(g_Symbols.Pass>1)
	{
		g_Symbols.pCurTypedef=(CType*)0x0001;				// trick to remember we're in a typedef
		return 0;
	}
	if(g_Symbols.pCurTypedef)
	{
		g_Log.Error("TYPEDEF command illegal within TYPEDEF/STRUCT/UNION block",ERR_CRITICAL,1);
		return 1;
	}

	if((label==NULL)||(*label==0))							// error: no name provided for typedef
	{
		g_Log.Error("No label provided for TYPEDEF",ERR_CRITICAL,1);
		return 1;
	}
	
	pNode=g_Symbols.Types.find(label);						// see if it already exists
	if(!pNode)												// no: create it
	{
		pType=new CType(label);								// create type object
		pNode=g_Symbols.Types.insert(pType->m_Name,(PTR)pType);		// insert it in tree
	}
	else
		pType=(CType*)pNode->payload;						// redefine old one

	SkipSeps(pLine," \t\n");
	if(**pLine=='{')										// short syntax
	{
		(*pLine)++;											// skip the {
		val=EvalExpression(pLine,4);						// grab size (mandatory)
		pType->m_Size=val.Value;
		if(**pLine!=',') return 0;							// done

		(*pLine)++;											// skip the comma
		val=EvalExpression(pLine,4);						// grab alignment
		pType->m_Align=val.Value;
		if(**pLine!=',') return 0;							// done

		(*pLine)++;											// skip the comma
		val=EvalExpression(pLine,4);						// grab demanded flags
		pType->m_Demand=val.Value;
		if(**pLine!=',') return 0;							// done

		(*pLine)++;											// skip the comma
		val=EvalExpression(pLine,4);						// grab forbidden flags
		pType->m_Forbid=val.Value;
		if(**pLine!=',') return 0;							// done

		(*pLine)++;											// skip the comma
		val=EvalExpression(pLine,4);						// grab allowed flags
		pType->m_Allow=val.Value;
		return 0;											// done
	}

	g_Symbols.pCurTypedef=pType;							// remeber we're in a typedef
	m_TypeType=1;											// type = basic typedef

	clone=GrabLabel(pLine);									// grab keyword
	if((clone!=NULL)&&(*clone!=0))						
	{
		if(strcmp(clone,"STRUCT")==0)
			m_TypeType=2;									// type = structure
		else if(strcmp(clone,"UNION")==0)
			m_TypeType=3;									// type = union
		else
		{													// based on previous type

			pNode=g_Symbols.Types.find(clone);				// find previous type
			if(!pNode)	
			{
				g_Log.Error("Type to clone not found",ERR_ENDLINE,1);
				return 1;
			}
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

	if(!g_Symbols.pCurTypedef)								// are we within a typedef ?
	{
		g_Log.Error("SIZE is only valid within a TYPEDEF block",ERR_MISCODE,1);
		return 1;
	}

	if(g_Symbols.Pass>1) return 0;							// ignored on pass 2

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with SIZE",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with SIZE",ERR_MISCODE,1);	
	if(val.Value<0) 
		g_Log.Error("Negative size not allowed",ERR_MISCODE,1);

	g_Symbols.pCurTypedef->m_Size=val.Value;				// assign new size

	return 0;
}

//--------------------------------------------------------
// Alignment command			ALIGN
//--------------------------------------------------------
int CEngine::Align(STR label, STR cmd, STR* pLine)
{
	int value,i;
	CValue val;

	if(g_Symbols.pCurTypedef!=NULL)							// are we within a typedef ?
	{														// yes
		if(g_Symbols.Pass>1) return 0;						// ignored on pass 2
		value=EvalExpression(pLine,4,1).Value;				// grab numeric value
		if(value<=0) ;										// not allowed
		g_Symbols.pCurTypedef->m_Align=value;				// assign new alignment
		return 0;
	}

	if((g_Symbols.pCurSeg==NULL)||((g_Symbols.pCurSeg->m_Flags&0x0F)==0))		// outside a typedef
	{
		g_Log.Error("No current segment, ALIGN ignored",ERR_WARNING,1);
		return 1;
	}

	val=EvalExpression(pLine,4,1);
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_MISCODE,1);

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

	if(!g_Symbols.pCurTypedef)								// are we within a typedef ?
		g_Log.Error("DEMAND is only valid within a TYPEDEF",ERR_WARNING,1);
	if(g_Symbols.Pass>1) return 0;							// ignored on pass 2

	g_Symbols.CurFlags=g_Symbols.pCurTypedef->m_Demand;		// save previous value

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_MISCODE,1);
	
	g_Symbols.pCurTypedef->m_Demand=val.Value;				// assign new flags

	return 0;	
}

//--------------------------------------------------------
// Typdef forbiden flags		FORBID
//--------------------------------------------------------
int CEngine::Forbid(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!g_Symbols.pCurTypedef)								// are we within a typedef ?
		g_Log.Error("FORBID is only valid within a TYPEDEF",ERR_WARNING,1);
	if(g_Symbols.Pass>1) return 0;							// ignored on pass 2

	g_Symbols.CurFlags=g_Symbols.pCurTypedef->m_Forbid;		// save previous value 
	
	val=EvalExpression(pLine,4,1);							// grab numeric value

	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_MISCODE,1);

	g_Symbols.pCurTypedef->m_Forbid=val.Value;				// assign new flags

	return 0;	
}

//--------------------------------------------------------
// Typdef allowed flags		ALLOW
//--------------------------------------------------------
int CEngine::Allow(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!g_Symbols.pCurTypedef)								// are we within a typedef ?
		g_Log.Error("ALLOW is only valid within a TYPEDEF",ERR_WARNING,1);
	if(g_Symbols.Pass>1) return 0;							// ignored on pass 2

	g_Symbols.CurFlags=g_Symbols.pCurTypedef->m_Allow;		// save previous value 
	
	val=EvalExpression(pLine,4,1);							// grab numeric value

	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with ALIGN",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with ALIGN",ERR_MISCODE,1);

	g_Symbols.pCurTypedef->m_Allow=val.Value;				// assign new flags

	return 0;	
}

//--------------------------------------------------------
// Typdef valid values		VALID
//--------------------------------------------------------
int CEngine::Valid(STR label, STR cmd, STR* pLine)
{
	CValue val;

	if(!g_Symbols.pCurTypedef)								// are we within a typedef ?
		g_Log.Error("VALID is only valid within a TYPEDEF",ERR_WARNING,1);
	if(g_Symbols.Pass>1) return 0;							// ignored on pass 2

	g_Symbols.pCurTypedef->m_Min=0;							// set default values
	g_Symbols.pCurTypedef->m_Max=0xFFFF;
	g_Symbols.pCurTypedef->m_Step=1;							

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with VALID",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with VALID",ERR_MISCODE,1);
	g_Symbols.pCurTypedef->m_Min=val.Value;					// assign new start value

	if(**pLine!=',') return 0;								// no more
	(*pLine)++;												// skip the , comma

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with VALID",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with VALID",ERR_MISCODE,1);
	g_Symbols.pCurTypedef->m_Max=val.Value;					// assign new end value

	if(**pLine!=',') return 0;								// no more
	(*pLine)++;												// skip the , comma

	val=EvalExpression(pLine,4,1);							// grab numeric value
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with VALID",ERR_MISCODE,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with VALID",ERR_MISCODE,1);
	g_Symbols.pCurTypedef->m_Step=val.Value;				// assign new step value

	return 0;	
}

//--------------------------------------------------------
// End of a typedef			ENDT
//--------------------------------------------------------
int CEngine::EndType(STR label, STR cmd, STR* pLine)
{
	if(g_Symbols.pCurTypedef)								// within TYPEDEF
	{	
		g_Symbols.pCurTypedef=NULL;							// end typedef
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
		g_Log.Error("Unexpected ENDT",ERR_WARNING,1);		// warning: ENDT without matching TYPEDEF/STRUCT/UNION/CALLDEF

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
	STR old;
	int segnb,flags;

	SkipSeps(pLine," \t\n");
	if((**pLine!='"')&&(**pLine!='\''))						// no name provided
	{
		if(strcmp(cmd,"CSEG")==0)							// provide default name and number for segment type
		{
			Name="$BLANK";
			segnb=SN_BLANK;
			g_Log.Error("No quoted segment name provided. Defaulting to $BLANK common",ERR_BENIGN,1);
		}
		else if(strcmp(cmd,"DSEG")==0)
		{
			Name="$DATA";
			segnb=SN_DATA;
			g_Log.Error("No quoted segment name provided. Defaulting to $DATA",ERR_BENIGN,1);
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
				g_Log.Error("Wrong segment type (is PSEG)",ERR_WARNING,1);
			break;
		case SF_CSEG :
			if(strcmp(cmd,"CSEG")!=0)
				g_Log.Error("Wrong segment type (is CSEG)",ERR_WARNING,1);
			break;
		case SF_DSEG :
			if(strcmp(cmd,"DSEG")!=0)
				g_Log.Error("Wrong segment type (is DSEG)",ERR_WARNING,1);
			break;
		default:
				g_Log.Error("Wrong segment type (AORG section)",ERR_WARNING,1);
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
		g_Log.Error("Segment end assumed",ERR_BENIGN,1);
	g_Symbols.pCurSeg=pSegment;
	
	if(**pLine!=',')										// no more
	{
		if((pSegment->m_Flags&0x0F)!=SF_DSEG)				// not a DSEG
		{
			pNode=g_Symbols.Segments.find("$DATA");			// default data segment is $DATA 
			if(pNode&&pNode->payload)
				pSegment->m_pDataseg=(CSegment*)pNode->payload;	// save it in code segment
			g_Log.Error("No associated data segment provided. Defaulting to $DATA",ERR_BENIGN,1);
		}
		return 0;											// and done
	}
	
	(*pLine)++;												// skip the comma
	if((**pLine=='"')||(**pLine=='\''))						// associated data segment name provided as quoted string
	{
		Name=GrabString(pLine);								// grab quoted string	
		if((pSegment->m_Flags&0x0F)==SF_DSEG)				// illegal with DSEG				
		{
			free(Name);										// we won't use this
			g_Log.Error("No associated data segment allowed for a DSEG, ignored",ERR_WARNING,1);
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
					g_Log.Error("Associated data segment is not DSEG, ignored",ERR_WARNING,1);
					pDseg=NULL;								// cancel it
				}
			}
			pSegment->m_pDataseg=pDseg;						// ok, save it in code segment
		}
	}
	else if(**pLine=='0')									// 0 means no data segment
	{
		(*pLine)++;											// skip the 0
	}
	else if((pSegment->m_Flags&0x0F)!=SF_DSEG)				// no data segment provided, not a DSEG
	{
		pNode=g_Symbols.Segments.find("$DATA");				// default data segment is $DATA 
		if(pNode&&pNode->payload)
			pSegment->m_pDataseg=(CSegment*)pNode->payload;	// save it in code segment
		g_Log.Error("No associated data segment provided. Defaulting to $DATA",ERR_BENIGN,1);
		(*pLine)--;											// back on the comma
	}
	else (*pLine)--;

	while(**pLine==',')										// flags provided in declaration
	{
		(*pLine)++;											// skip the comma
		old=*pLine;											// remember this point
		Name=GrabLabel(pLine);								// grab flag name as string
		if(strcmp(Name,"LOCAL")==0) 
			flags=SF_LOCAL;
		else if(strcmp(Name,"GLOBAL")==0) 
			flags=SF_GLOBAL;
		else
		{
			*pLine=old;										// back to start of expression
			flags=EvalExpression(pLine,4,1).Value&0xFFF0;	// grab flags as value
		}
		if(flags&0x8000)									// global
			pSegment->m_Flags&=0x800F;						// erase old flags, except segment type and global
		else if(flags&0x4000)								// local
			pSegment->m_Flags&=0x400F;						// erase old flags, except segment type and local
		else
			pSegment->m_Flags&=0xC00F;						// erase old flags, except segment type and local/global
		pSegment->m_Flags|=flags;							// set new flags
		free(Name);
	}

	g_Symbols.isLocal=(((pSegment->m_Flags&0x0F)==SF_CSEG)&&(pSegment->m_Flags&SF_LOCAL));	// set local flag for CSEG only

	return 0;	
}

//--------------------------------------------------------
// Leaving segment		CEND DEND PEND
//--------------------------------------------------------
int CEngine::SegEnd(STR label, STR cmd, STR* pLine)
{
	m_CmdFlags&=~(CF_GLOBAL|CF_GLOBAL1|CF_LOCAL|CF_LOCAL1);	// clear global and local flags

	switch(g_Symbols.pCurSeg->m_Flags&0x0F)					// current segment type
	{
	case SF_PSEG:
		if(strcmp(cmd,"PEND")!=0)
			g_Log.Error("Wrong segment type with PEND",ERR_BENIGN,1);// warning: wrong segment type
		break;
	case SF_CSEG :
		if(strcmp(cmd,"CEND")!=0)
			g_Log.Error("Wrong segment type with CEND",ERR_BENIGN,1);// warning: wrong segment type
		break;
	case SF_DSEG :
		if(strcmp(cmd,"DEND")!=0)
			g_Log.Error("Wrong segment type with DEND",ERR_BENIGN,1);// warning: wrong segment type
		break;
	default:
			g_Log.Error("Wrong segment type",ERR_BENIGN,1);	// should never happen
		break;
	}

	g_Symbols.pCurSeg=g_Symbols.pPSEG;						// back to PSEG (meaningless for PEND)

	return 0;
}

//--------------------------------------------------------
// End of a conditional block or program END ENDIF ELSE
//--------------------------------------------------------
int CEngine::EndBlock(STR label, STR cmd, STR* pLine)
{
	if(g_Symbols.pCurTypedef)
	{
		g_Symbols.pCurTypedef=NULL;								// end typedef
		m_pLabel=NULL;											// end structure or union
		m_TypeType=0;											// forget flag
		g_Log.Error("ENDT assumed",ERR_BENIGN,1);	
	}
	if(strcmp(cmd,"END")==0)									// end program
	{	
		g_Symbols.Segments.TravelTree(ListObjects);				// generate object initialization list
		if((g_Symbols.CurNamespace)&&(g_Symbols.CurNamespace[0]))	// namespace not finished
		{
			g_Log.Error("ENDN assumed",ERR_BENIGN,1);
			free(g_Symbols.CurNamespace);
			g_Symbols.CurNamespace=NULL;
		}
		if(g_Symbols.pCurProc)
		{
			g_Log.Error("ENDP assumed",ERR_BENIGN,1);
			EndProc(NULL,NULL,pLine);
		}
		if(g_Symbols.pCurClass)
		{
			g_Log.Error("ENDC assumed",ERR_BENIGN,1);
			EndClass(NULL,NULL,pLine);
		}
		if(g_Symbols.pCurMacro)
		{
			g_Log.Error("ENDM assumed",ERR_BENIGN,1);
		}
		g_List.Output();										// flush last line from list file
		return 1;
	}

	if(strcmp(cmd,"ENDIF")==0) return 3;
	if(strcmp(cmd,"ELSE")==0) return 4;
	if(strcmp(cmd,"ELSEIF")==0) return 4;						// same as ELSE when IF is true
	if(strcmp(cmd,"ELIF")==0) return 4;							// synonym

	if((g_Symbols.pCurMacro!=NULL)&&((strcmp(cmd,"LOOP")==0)||(strcmp(cmd,"NEXT")==0)))	// end of loop (except UNTIL, which is a condition)
	{
		if(g_Symbols.pCurMacro->m_Invocations>m_MaxLoops)
		{
			g_Symbols.pCurMacro->Reset(0x07);					// exit macro
			g_Log.Error("Too many repeats in FOR or WHILE loop",ERR_MISCODE);
			return 1;
		}
		g_Symbols.pCurMacro->Reset(0x04);						// rewind to first line
		g_Symbols.pCurMacro->m_Invocations++;					// so labels won't have same name
		g_Symbols.pCurMacro->SetParam('Z',"2");
		return 0;												// keep processing the same macro
	}

	return 0;													// should never happen													
}

//--------------------------------------------------------
// Generate object initialization list, called for each segment
//
//	$INIOBJ_SEGNAME
//		DATA	object ptr
//		DATA	init_table ptr
//		DATA	constr_data ptr (end of object)
//		...
//		DATA	0
//
//--------------------------------------------------------
void CEngine::ListObjects(CAVLnode* pNode, int i)
{
	CSegment* pSeg, *pOldSeg;
	CChain* pChain;
	CLabel* pLab;
	int	seg=SN_NONE,addr,initdata;
	STR name;

	pSeg=(CSegment*)pNode->payload;							// get current segment

	if((!pSeg)||(pSeg->m_Flags&(SF_PSEG|SF_CSEG|SF_AORG)==0)) return;	// not a code segment
	if(!pSeg->m_Objects.m_pNext) return;					// no objects declared
			
	pOldSeg=g_Symbols.pCurSeg;								// just in case
	g_Symbols.pCurSeg=pSeg;									// put code into this segment
	g_Output.CheckPC(pSeg->m_Number);						// generate address

	name=g_Engine._strcata("$INIOBJ_",pSeg->m_Name);		// create label pointing here with name $INIOBJ_segmentname
	if(g_Symbols.Pass<2) g_Engine.CodeLabel(name);										
	free(name);

	for(pChain=pSeg->m_Objects.m_pNext;pChain;pChain=pChain->m_pNext)	// walk object chain
	{
		pLab=pChain->m_pLabel;								
		if(pLab->m_pSegment) seg=pLab->m_pSegment->m_Number;	// get segment number

		if(pChain->m_Option)								// is it part of an array ?
		{													// yes
			addr=(pChain->m_Option>>16)&0xFFFF;				// address of this element
			initdata=pChain->m_Option&0xFFFF;				// address of init string
		}
		else												// not an array
		{
			addr=pLab->m_Value&0xFFFF;						// address of object
			initdata=addr+pLab->m_pClass->m_Size;			// size of object
		}

		g_Output.EncodeWord(addr,0,seg);					// encode object address as a data word in this segment
		if(pLab->m_pClass->m_pSegment)
			g_Output.EncodeWord(pLab->m_pClass->m_IniClass,0,pLab->m_pClass->m_pSegment->m_Number);	// encode init table address
		else
			g_Output.EncodeWord(pLab->m_pClass->m_IniClass,0,SN_NONE); // class not in a segment (should never happen)
		if(pLab->m_Flags&LF_INITCTOR)						// if constructor with params
			g_Output.EncodeWord(initdata&0xFFFF,0,seg);		// encode end of object address, where init data is
		else
			g_Output.EncodeWord(0);							// mark to indicate no initialisation required
	}

	g_Output.EncodeWord(0);									// end-of-list mark
	g_Symbols.pCurSeg=pOldSeg;								// just in case
}

//--------------------------------------------------------
// Align on even origin	EVEN
//--------------------------------------------------------
int CEngine::Even(STR label, STR cmd, STR* pLine)
{
	if((g_Symbols.pCurSeg==NULL)||((g_Symbols.pCurSeg->m_Flags&0x0F)==0))
	{
		g_Log.Error("Internal error: no current segment. EVEN ignored.",ERR_WARNING,1);
		return 1;
	}
	if(g_Symbols.pCurSeg->m_PC&0x0001)						// uneven offset
	{
		g_Output.EncodeByte(0,0);							// skip one byte (issue >00)
	}	
	if((g_Symbols.pCurSeg->m_pDataseg)&&(g_Symbols.pCurSeg->m_pDataseg->m_PC&0x0001))	// ditto in data segment
	{
		g_Output.EncodeByte(0,1);							// skip one data byte (issue >00)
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
		g_Symbols.pCurSeg=g_Symbols.pPSEG;					// back to PSEG (meaningless for PEND)
		g_Log.Error("RORG encountered inside AORG section, entering PSEG",ERR_BENIGN,1);
	}

	val=EvalExpression(pLine,4,1);							// grab offset

	if((val.Flags&VF_SEGMASK)!=g_Symbols.pCurSeg->m_Number)
		g_Log.Error("RORG cannot change segments",ERR_MISCODE,1);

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
		g_Log.Error("AORG cannot use a relocatable address",ERR_MISCODE,1);

	g_Symbols.pCurSeg->m_PC=val.Value&0xFFFF;					// set new address

	return 0;
}

//--------------------------------------------------------
// Procedure declaration	PROC calltype,keywords	 PROCW wregs,calltype,keywords						
//--------------------------------------------------------
int CEngine::Proc(STR label, STR cmd, STR* pLine)
{
	int mode=0,flags=0,islocal,clone;
	CProc* pProc=NULL;
	CProc* pProc2=NULL;
	CProc* pFirst;
	CClass* pParent;
	STR name=NULL;
	STR calltype=NULL;
	STR procname=NULL;
	STR old;
	CValue wregs;
	CAVLnode* pNode;
	CMacro* pMac;
	CLabel* pLab;
	char* buf="      ";

	if(g_Symbols.pCurProc)									// we're already inside a procedure
	{
		g_Log.Error("ENDP assumed",ERR_BENIGN,1);			// warning: ENDP assumed
		g_Symbols.pCurProc=NULL;							// no more current procedure
		m_CmdFlags&=~CF_ALL;								// clear all command flags
	}
	
	if(strcmp(cmd,"PROCW")==0)								// PROCW if called with BLWP, 
	{
		mode=LF_BLWP;
		if(g_Symbols.Pass<2)								// first pass
			FindSeps(pLine,",");
		else
			wregs=EvalExpression(pLine,4);					// grab workspace for later
		SkipSeps(pLine," \t\n");		
		if(**pLine==',') (*pLine)++;						// skip comma if any
	}
	else mode=LF_BL;

	islocal=g_Symbols.isLocal;								// current status
	old=*pLine;

	name=GrabLabel(pLine,NULL,1);							// grab calltype name (or NULL)
	if((name)&&(strcmp(name,"FINAL")!=0)&&(strcmp(name,"VIRTUAL")!=0)&&(strcmp(name,"ABSTRACT")!=0)&&(strcmp(name,"LOCAL")!=0)&&(strcmp(name,"GLOBAL")!=0)&&(strcmp(name,"CLONE")!=0))
	{
		calltype=name;										// remember it
		name=NULL;
	}

	while(1)												// keywords loop
	{
		if(name==NULL)
		{
			if(**pLine!=',') break;							// no more
			(*pLine)++;										// skip the , sign
			name=GrabLabel(pLine,NULL,1);					// grab next keyword (or NULL)
			if(name==NULL)
			{
				g_Log.Error("Missing PROC qualifier or extra comma",ERR_WARNING,1);
				break;										// no more, despite comma
			}
		}

		if(strcmp(name,"VIRTUAL")==0)						// virtual proc
		{
			if(g_Symbols.pCurClass)
				flags|=LF_VIRTUAL;
			else if(g_Symbols.Pass<2)
				g_Log.Error("Only member functions can be VIRTUAL",ERR_WARNING,1);		
		}
		else if(strcmp(name,"FINAL")==0)					// final proc (cannot be overriden)
		{
			if(g_Symbols.pCurClass)
				flags|=LF_FINAL;
			else if(g_Symbols.Pass<2)
				g_Log.Error("Only member functions can be FINAL",ERR_WARNING,1);		
		}
		else if(strcmp(name,"ABSTRACT")==0)					// abstract proc (cannot contain code)
		{
				flags|=LF_ABSTRACT;		
		}
		else if(strcmp(name,"LOCAL")==0)					// local proc (only visible within segment)
		{
			if(!g_Symbols.pCurClass)
				islocal=1;
			else if(g_Symbols.Pass<2)						// illegal in a class
				g_Log.Error("LOCAL not allowed for member functions",ERR_WARNING,1);		
		}
		else if(strcmp(name,"GLOBAL")==0)					// global proc
		{
			if(!g_Symbols.pCurClass)
				islocal=0;
			else if(g_Symbols.Pass<2)						// illegal in a class
				g_Log.Error("GLOBAL not allowed for member functions",ERR_WARNING,1);		
		}
		else if(strcmp(name,"CLONE")==0)					// clone proc into a macro 
		{
			if(!g_Symbols.pCurClass)
			{
				clone=1;
				if(g_Symbols.pCurMacro)						// we're expanding it
				{
					procname=_strndup(g_Symbols.pCurMacro->m_Name,strcspn(g_Symbols.pCurMacro->m_Name,"#"));
					if(strcmp(procname,label)==0)
					{
						islocal=1;							// will be local by definition
						clone=0;							// not the clone command
					}
				}
				if(clone)
				{											// start storing it inside a macro
					if(m_InMacro)
					{
						g_Log.Error("Cannot clone inside a macro",ERR_ENDLINE,1);	// make sure it's not already inside another macro
						return 1;
					}
					if(g_Symbols.pCurSeg==NULL)
					{
						g_Log.Error("Cannot clone without a segment",ERR_ENDLINE,1);	// make sure it's not already inside another macro
						return 1;
					}
					m_InMacro=2;							// remember we're cloning a proc
					procname=_strcata(label,"#");			// coin macro name
					procname=_strcata(procname,g_Symbols.pCurSeg->m_Name);
					if(g_Symbols.Pass<2)					// only create macro on pass 1			
					{
						m_pMacrobody=new CMacro;			// create new macro
						g_Symbols.Macros.insert(procname,(PTR)m_pMacrobody);	// add it to macro tree
						m_pMacrobody->Declare(procname,NULL);	// no parameters
						free(procname);
						procname=_strcata(label," ");		// reconstitute current line
						procname=_strcata(procname,cmd,1);
						procname=_strcata(procname," ",1);
						procname=_strcata(procname,old,1);
						m_pMacrobody->AppendLine(procname);	// add current line to macro body
					}
					else if((pNode=g_Symbols.Macros.find(procname)))		// check if it's a macro
					{
						m_pMacrobody=(CMacro*)pNode->payload;	// remember so it can be invoked upon completion
					}
					free(procname);
					free(name);
					return 0;
				}
			}
			else if(g_Symbols.Pass<2)						// illegal in a class
				g_Log.Error("Member functions cannot be cloned. Clone the entire class instead.",ERR_MISCODE,1);		
		}

	else if(g_Symbols.Pass<2)							// unrecognized keyword
		{
				g_Log.Error("Unrecognized PROC qualifier",ERR_WARNING,1);		
		}
		free(name);											// reset loop
		name=NULL;
	} // while

	g_Symbols.isLocal=islocal;								// adjust status
	procname=g_Symbols.ScopeLabel(label);					// if local, change name as label"segment

	if(g_Symbols.Pass<2)									// first pass
	{
		if(g_Symbols.pCurClass)								// if we're in a class
		{
			pProc=(CProc*)CChain::Find(label,g_Symbols.pCurClass->m_pMemberProcs);		// see if it's a member
			if(pProc)										// label should not exist
			{
				if(!(pProc->m_Flags&LF_FORWARD)||!(pProc->m_Flags&LF_PROC))
				{
					g_Log.Error("Proc declared twice inside class",ERR_CRITICAL,1);		
					return 1;
				}
				if(mode==LF_BLWP) pProc->m_Flags|=LF_BLWP;	// set BLWP flag if needed
				return 1;
			}

			for(pParent=g_Symbols.pCurClass->m_pBaseClass;pParent;pParent=pParent->m_pBaseClass)	// iterate all parent classes
			{
				pProc2=(CProc*)CChain::Find(label,pParent->m_pMemberProcs);	// see if it exists in parents
				if(pProc2)									// base version found
				{	
					if(pProc2->m_Flags&LF_FINAL)			// make sure parent wasn't final
					{
						g_Log.Error("Cannot override a FINAL base-class proc",ERR_CRITICAL,1);		
						return 1;
					}
					break;									// found 1 parent: stop looking
				}
			}
			pProc=new CProc(label,mode,g_Symbols.pCurSeg);	// create proc with current address 
			if(m_CmdFlags&CF_PUBLIC1) pProc->m_Flags|=LF_PUBLIC;	// set object-oriented flags (if any)
			else if(m_CmdFlags&CF_PROTECTED1) pProc->m_Flags|=LF_PROTECTED;
			else if(m_CmdFlags&CF_PRIVATE1) pProc->m_Flags|=LF_PRIVATE;
			else if(m_CmdFlags&CF_PUBLIC) pProc->m_Flags|=LF_PUBLIC;
			else if(m_CmdFlags&CF_PROTECTED) pProc->m_Flags|=LF_PROTECTED;
			else if(m_CmdFlags&CF_PRIVATE) pProc->m_Flags|=LF_PRIVATE;
			else pProc->m_Flags|=LF_PUBLIC;					// public by default
			if(m_CmdFlags&CF_LOCAL1) pProc->m_Flags|=LF_LOCAL;	// set scope flags
			else if((m_CmdFlags&CF_LOCAL)&&(!(m_CmdFlags&CF_GLOBAL1))) pProc->m_Flags|=LF_LOCAL;
			g_Symbols.pCurClass->m_pMemberProcs=CChain::Add(pProc,g_Symbols.pCurClass->m_pMemberProcs,1);	// add as a new member
			procname=g_Symbols.ScopeLabel(label,0x01);		// decorate with class name
			g_Symbols.Labels.insert(procname,(PTR)pProc);	// register as name:class label
		}
		else												// not in a class
		{
			pProc=(CProc*)g_Symbols.FindLabel(procname);	// see if it already exists 
			if(pProc)										// label should not exist unless forwarded
			{
				if(!(pProc->m_Flags&LF_FORWARD)||!(pProc->m_Flags&LF_PROC))
				{
					g_Log.Error("Proc declared twice",ERR_CRITICAL,1);		
					return 1;
				}
				if(mode==LF_BLWP) pProc->m_Flags|=LF_BLWP;	// set BLWP flag if needed
			}
			else
			{
				pProc=new CProc(procname,mode,g_Symbols.pCurSeg);	// create it with current address in current segment
				g_Symbols.Labels.insert(procname,(PTR)pProc);	// register non-member proc
			}
			if(mode==LF_BLWP)								// need to insert BLWP vectors
				g_Symbols.pCurSeg->m_PC+=4;					// make room for 2 data words
		}
		pProc->m_Address=pProc->m_Value;					// in case it's modified later (if virtual or BLWP)
		pProc->m_Wregs=wregs;								// reset workspace (wregs is zero at pass 1)

		if((g_Symbols.pCurClass)&&(g_Symbols.pCurClass->m_Flags&LF_INTERFACE))
			pProc->m_Flags|=LF_ABSTRACT;					// all procs in an interface must be abstract
		if((g_Symbols.pCurClass)&&(g_Symbols.pCurClass->m_Flags&LF_FINAL))
			pProc->m_Flags|=LF_FINAL;						// all procs in a final class are final

		if(calltype==NULL)									// no calltype indicated: use default
		{
			if(mode==LF_BLWP)
				calltype=strdup("CT_NONE_BLWP");
			else
				calltype=strdup("CT_NONE_BL");
		}
		pNode=g_Symbols.Calltypes.find(calltype);			// see if it exists
		if(pNode==NULL)
			g_Log.Error("PROC calling type does not exist",ERR_WARNING,1);		
		else
		{
			if((pProc->m_Flags&LF_FORWARD)&&(pProc->m_pCalltype!=(CCalltype*)pNode->payload))
			{
					g_Log.Error("Calling type does not match FORWARD definition",ERR_MISCODE,1);		
			}
			pProc->m_pCalltype=(CCalltype*)pNode->payload;	// point to calling type
			if(pProc->m_pCalltype->m_Flags&(LF_BL|LF_BLWP|LF_STACKRT))	// calling type defines a type of call
				pProc->m_Flags&=~(LF_BL|LF_BLWP|LF_STACKRT);	// remove existing flags
			pProc->m_Flags|=pProc->m_pCalltype->m_Flags&(LF_BL|LF_BLWP|LF_STACKRT);		// set all flags in calling type
		}
		free(calltype);

		if((pProc->m_pCalltype!=NULL)&&(pProc->m_pCalltype->m_pCaller!=NULL))	// caller macros
		{
			for(pMac=pProc->m_pCalltype->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)	// go through the list
			{
				m_pCallerChain=CChain::Add(new CLabel(pMac->m_Name,0),m_pCallerChain,0);	// save macro name as a label (for parsing)
			}
		}

		pProc->m_Flags&=~LF_FORWARD;						// remove the forward flag
		pProc->m_Flags|=flags;								// add flags from keywords (if any)
		
		if(pProc2)											// there is a parent proc
		{
			if((pProc->m_Flags&LF_VIRTUAL)!=(pProc2->m_Flags&LF_VIRTUAL))
			{
				g_Log.Error("VIRTUAL flag must match base-class proc. Modified.",ERR_WARNING,1);		
				pProc->m_Flags&=~LF_VIRTUAL;				// remove virtual flag if parent wasn't virtual
				pProc->m_Flags|=pProc2->m_Flags&LF_VIRTUAL;	// force flag if it was
			}
			pProc->m_pRetval=pProc2->m_pRetval;				// copy return variable
			if(pProc2->m_pParams) 
				pProc->m_pParams=new CChain(pProc2->m_pParams);		// copy list of params
		}

		if(g_Symbols.pCurClass)								// member proc
		{
			pProc->m_Flags|=LF_MEMBER;						// set member flag (all procs are members)
			pProc->m_pClass=g_Symbols.pCurClass;			// remember which class it's in
			pProc->m_Value=pProc->m_Offset=g_Symbols.pCurClass->m_Size;	// current offset in object data space
			pProc->m_pSegment=NULL;							// label is an offset
			pProc->m_pCodeSeg=g_Symbols.pCurClass->m_pSegment;	// segment where the code is		
			g_Symbols.pCurClass->m_Size+=4;					// make room for current entry

			if(pProc->m_Flags&LF_VIRTUAL)					// virtual proc
			{
				for(pParent=g_Symbols.pCurClass->m_pBaseClass,pFirst=NULL;pParent&&pParent->m_pBaseClass;pParent=pParent->m_pBaseClass)	// walk up parent chain
				{
					if((pParent->m_pBaseClass)&&(pParent->m_pBaseClass->m_pMemberProcs->Find(label)))	// see if parent contains this proc
						pFirst=(CProc*)pParent->m_pBaseClass->m_pMemberProcs->Find(label);	// memorize (or overwrite) it
				}
				if(pFirst)									// parent version exists (most basal one)
					pProc->m_Value=pFirst->m_Value;			// point to first parent entry in data space
			}
		}
		else												// not in a class
		{
			pProc->m_pCodeSeg=pProc->m_pSegment=g_Symbols.pCurSeg;	// use current segment
		}
	} // first pass
	else													// second pass
	{
		if(g_Symbols.pCurClass)								// if we're in a class
		{
			pProc=(CProc*)CChain::Find(label,g_Symbols.pCurClass->m_pMemberProcs);		// see if it's a member
			if(!pProc)										// label should not exist
			{
				g_Log.Error("Member proc not found on pass 2",ERR_CRITICAL);	// should never happen
				return 1;
			}
			g_Symbols.pCurClass->m_Size+=4;					// make room in class data space
		}
		else												// not in a class
		{
			pProc=(CProc*)g_Symbols.FindLabel(procname);	// see if it already exists 
			if(!pProc)										// label should exist
			{
				g_Log.Error("Proc not found on pass 2",ERR_CRITICAL,1);	// should never happen
				return 1;
			}
			if(pProc->m_Flags&LF_BLWP)						// need to insert BLWP vectors
			{
				g_Output.EncodeWord(wregs.Value&0xFFFF,0,wregs.Flags&VF_SEGMASK);	// encode workspace as a constant data word
				g_Output.EncodeWord(g_Symbols.pCurSeg->m_PC+2,0,g_Symbols.pCurSeg->m_Number);	// points to next word
			}
		}
		pProc->m_Wregs=wregs;								// remember workspace (if any), wasn't assigned on pass 1
	}

	// Generate prolog code

	if((pProc->m_pCalltype!=NULL)&&(pProc->m_pCalltype->m_pProlog!=NULL))	// process prolog, if any
	{
		if(pProc->m_pCalltype->m_pProlog->Invoke(NULL,*pLine)>0)	// process the invocation
		{													// an error occured
			g_Log.Error("PROC prolog invocation error",ERR_ENDLINE,1);
			return 0;
		}
		pLab=g_Symbols.FindLabel("_P_FLAGS",0);				// see if flags label already exists
		if(pLab==NULL)										// not yet
		{
			pLab=new CLabel("_P_FLAGS",NULL,NULL);			// create label object
			g_Symbols.Labels.insert("_P_FLAGS",(PTR)pLab);	// register it
		}
		pLab->m_Value=pProc->m_Flags;						// set value as current proc flags

		if(pProc->m_Name) pProc->m_pCalltype->m_pProlog->SetParam('N',label);	// %N will be proc name (not decorated)
		if(pProc->m_pClass) pProc->m_pCalltype->m_pProlog->SetParam('C',pProc->m_pClass->m_Name); // %C will be class name
		_itoa(pProc->m_Size&0xFFFF,buf,10);			
		pProc->m_pCalltype->m_pProlog->SetParam('S',buf);	// %S will be proc size  
		g_Symbols.pCurProc=pProc;							// remember we're in this procedure
		g_Symbols.CurFlags=0;								// clear all typedef flags
		return Parse(pProc->m_pCalltype->m_pProlog,NULL);	// recursive call to process the macro body
	}

	g_Symbols.pCurProc=pProc;								// remember we're in this procedure
	g_Symbols.CurFlags=0;									// clear all typedef flags

	return 0;
}

//--------------------------------------------------------
// End of a procedure		ENDP
//--------------------------------------------------------
int CEngine::EndProc(STR label, STR cmd, STR* pLine)
{
	CChain* pList;
	CChain* pNameChain;
	CLabel* pLabel;
	int optional;

	if(g_Symbols.pCurProc==NULL)
	{
		g_Log.Error("Unexpected ENDP. Ignored",ERR_BENIGN,1);
		return 1;
	}

	if(g_Symbols.Pass<2)
	{														// for PARAMS, replace chains of names with chains of labels
		for(pList=g_Symbols.pCurProc->m_pParams;pList;pList=pList->m_pChain)	// process chain of parameter chains
		{
			pNameChain=pList->m_pNext;						// remember head of name chain
			pList->m_pNext=NULL;							// detach it
			for(optional=0;pNameChain;pNameChain=pNameChain->m_pNext)	// process chain of names
			{
				if(pNameChain->m_Name&&(strcmp(pNameChain->m_Name,"(")==0))	// is it the "(" mark ?
				{
					optional=1;								// remaining parameters are optional
					continue;								// skip this name
				}

				pLabel=g_Symbols.FindLabel(pNameChain->m_Name,1);	// find the label with this name, within scope
				if(pLabel==NULL)
					g_Log.Error("Label not found for PARAMS",ERR_WARNING,1);
				else
				{
					pLabel->m_Flags|=LF_PARAM;				// set PARAM flag
					if(g_Symbols.pCurClass)					// for member procs
						pLabel->m_Flags|=g_Symbols.pCurProc->m_Flags&(LF_PUBLIC|LF_PROTECTED|LF_PRIVATE|LF_LOCAL); // set same flags as proc
					pList->Add(pLabel,-1,optional);					// add to parameter list (now a chain of labels)
				}
			} // end of chain of names
		} // end of chain of chains
	}

	Even(NULL,NULL,NULL);									// in case data is uneven

	if(g_Symbols.pCurClass);								// member procs already done
	else if(g_Symbols.pCurSeg&&(g_Symbols.pCurSeg->m_Flags&SF_LOCAL))		// non-member: set local flag according to segment
		g_Symbols.isLocal=1;
	else
		g_Symbols.isLocal=0;

	g_Symbols.pCurProc=NULL;								// no more current procedure
	m_CmdFlags&=~CF_ALL;									// clear all command flags
	g_Symbols.CurFlags=0;									// clear all typedef flags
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

	if(g_Symbols.Pass<2) return 0;							// ignored at pass 1

	SkipSeps(pLine," \t\n");
	while(**pLine)											// process comma-separated list
	{
		name=GrabLabel(pLine);								// grab name
		SkipSeps(pLine,", \t");								// skip ,
		if(name==NULL) continue;

		pNode=g_Symbols.Labels.find(name);					// find the label
		free(name);
		if(pNode==NULL)
			g_Log.Error("Label not found for DEF",ERR_WARNING,1);
		else
		{
			pLabel=(CLabel*)pNode->payload;
			pLabel->m_Flags|=LF_DEF;						// set DEF flag
		}
	}
	return 0;	
}


//--------------------------------------------------------
// Declare a temporary label defined later	FORWARD
//--------------------------------------------------------
int CEngine::Forward(STR label, STR cmd, STR* pLine)
{
	CAVLnode* pNode;
	CLabel* pLab;
	CProc* pProc;
	CClass* pClass;
	STR name=NULL;
	CValue val;
	int size,i;

	if(g_Symbols.Pass>1) return 0;							// only on first pass
	if((label==NULL)||(label[0]==0)) return 0;				// ignored if no label

	pNode=g_Symbols.Labels.find(label);						// find the label
	if(pNode)												// already exists
	{
		g_Log.Error("FOWARD label already exits",ERR_WARNING,1);
		return 1;
	}
	
	name=GrabLabel(pLine);									// grab name
	if(!name) return 0;										// none specified

	if(strcmp(name,"CLASS")==0)								// class
	{
		pClass=new CClass(label);							// create class
		g_Symbols.Classes.insert(label,(PTR)pClass);		// register it
		pClass->m_pSegment=g_Symbols.pCurSeg;				// use current segment
		pClass->m_Flags|=LF_CLASS|LF_FORWARD;				// set forward flag
	}
	else if((strcmp(name,"PROC")==0)||(strcmp(name,"PROCW")==0))	// procedure
	{
		pProc=new CProc(label,0,g_Symbols.pCurSeg);			// create it with current address in current segment
		g_Symbols.Labels.insert(label,(PTR)pProc);			// register non-member proc
		pProc->m_Flags|=LF_PROC|LF_FORWARD;					// set forward flag
		free(name);
		if(**pLine!=',') return 0;							// no calling type provided
		(*pLine)++;											// skip the comma
		name=GrabLabel(pLine);								// grab calling type
		if(!name) return 0;									// no type specified

		pNode=g_Symbols.Calltypes.find(name);				// see if it exists
		if(pNode==NULL)
			g_Log.Error("PROC calling type does not exist",ERR_MISCODE,1);		
		else
		{
			pProc->m_pCalltype=(CCalltype*)pNode->payload;		// point to calling type
			if(pProc->m_pCalltype->m_Flags&(LF_BL|LF_BLWP|LF_STACKRT))	// calling type defines a type of call
				pProc->m_Flags&=~(LF_BL|LF_BLWP|LF_STACKRT);	// remove existing flags
			pProc->m_Flags|=pProc->m_pCalltype->m_Flags&(LF_BL|LF_BLWP|LF_STACKRT);		// set all flags in calling type
		}
	}
	else if((pNode=g_Symbols.Types.find(name)))				// data type
	{
		if(m_pLabel)										// inside structure/union
		{
			g_Log.Error("FORWARD not allowed within structure/union",ERR_ENDLINE,1);
			return 1;
		}
		pLab=new CLabel(label,0);							// create a new label
		pLab->m_pType=(CType*)pNode->payload;				// replace type in label object
		pLab->m_Flags|=LF_FORWARD;							// set forward flag
		g_Symbols.Labels.insert(label,(PTR)pLab);			// register label
		if(**pLine=='*')									// pointer
		{
			pLab->m_Flags|=LF_PTR;							// set pointer flag
			pLab->m_Size=2;									// all pointers are 2 bytes
		}
		else
		{
			for(i=0,size=1;i<4;i++)							// arrays (max 4 dimensions)
			{
				if(**pLine!='[') break;						// no more dimensions
				(*pLine)++;									// skip the [
				val=EvalExpression(pLine,4);
				size*=val.Value;
				if(**pLine!=']')
				{
					g_Log.Error("Missing ] sign, truncating",ERR_BENIGN,1);
					break;
				}
				(*pLine)++;									// skip the ]
			}
			pLab->m_Size=size*pLab->m_pType->m_Size;		// total size of forwarded label
		}
	}

	if(name) free(name);
	return 0;
}

//--------------------------------------------------------
// Import external labels 	REF
//--------------------------------------------------------
int CEngine::Ref(STR label, STR cmd, STR* pLine)	
{
	STR name;
	CLabel* pLabel;

	if(g_Symbols.Pass>1) return 0;							// ignored at pass 2

	SkipSeps(pLine," \t\n");
	while(**pLine)											// process comma-separated list
	{
		name=GrabLabel(pLine);								// grab name
		SkipSeps(pLine,", \t");								// skip , and whitespaces
		if(name==NULL) continue;

		pLabel=g_Symbols.FindLabel(name);					// find the label
		if(pLabel)											// found
		{
			free(name);
				g_Log.Error("Label already exists for REF",ERR_BENIGN,1);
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

	if(g_Symbols.pCurTypedef)
	{
		g_Log.Error("STRUCT/UNION command illegal within TYPEDEF/STRUCT/UNION block",ERR_CRITICAL,1);
		return 1;
	}
	if(m_pLabel)
	{
		g_Log.Error("Nested STRUCT/UNION not supported (use TYPEDEF)",ERR_CRITICAL,1);
		return 1;
	}
	if((label==NULL)||(*label==0))							// error: 
	{
		g_Log.Error("No label provided for STRUCT",ERR_CRITICAL,1);
		return 1;
	}

	if((m_CmdFlags&CF_LOCAL1)||((m_CmdFlags&CF_LOCAL)&&!(m_CmdFlags&CF_GLOBAL1)))
		s1=g_Symbols.ScopeLabel(label,0x0D);				// generate local name without proc name
	else if((m_CmdFlags&CF_GLOBAL1)||((m_CmdFlags&CF_GLOBAL)&&!(m_CmdFlags&CF_LOCAL1)))
		s1=g_Symbols.ScopeLabel(label,0x15);				// generate global name without proc name
	else
		s1=g_Symbols.ScopeLabel(label);						// generate decorated name	
	pLab=g_Symbols.FindLabel(s1,1);							// see if it already exists
	if(g_Symbols.Pass<2)									// first pass
	{
		if(pLab)											// label should not exist
			g_Log.Error("Label declared twice",ERR_MISCODE,1);
		else
		{
			pLab=DataLabel(s1,NULL);						// check/create it
			pLab->m_Flags|=LF_STRUCT;						// set flag
			free(s1);
		}
	}
	else													// second pass
	{
		if(!pLab)											// label should not exist
			g_Log.Error("Label not found on pass 2",ERR_MISCODE,2);	// should never happen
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
		g_Log.Error("USES is only valid inside a PROC, ignored",ERR_BENIGN,1);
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
		SkipSeps(pLine," \t\n");
		if(**pLine!=',') break;								// no more
		SkipSeps(pLine,", \t\n");							// skip comma and whitespace		
	}

	g_Symbols.pCurProc->m_Uses=regs;						// save result
	g_Symbols.pCurProc->m_NestedUse|=regs;					// include registers used by nested BL calls

	return 0;											
}

//--------------------------------------------------------
// Define procedure parameters PARAM
//--------------------------------------------------------
int CEngine::Params(STR label, STR keyword, STR* pLine)
{
	STR name;
	CChain* pChain;
	int optional=0;

	if(g_Symbols.Pass>1) return 0;							// ignored at pass 2

	if(!g_Symbols.pCurProc)									// only valid inside procedure
	{
		g_Log.Error("PARAMS is only valid inside a PROC, ignored",ERR_BENIGN,1);
		return 0;											// ignore
	}

	pChain=CChain::AddChain(g_Symbols.pCurProc->m_pParams);	// add new chain to param chain
	if(g_Symbols.pCurProc->m_pParams==NULL) g_Symbols.pCurProc->m_pParams=pChain;	// first time

	while(**pLine)											// process comma-separated list
	{
		if(**pLine=='(')									// mark to indicate optional params: ,(name) syntax
		{
			(*pLine)++;										// skip the (
			if(!optional) pChain->Add("(",-1);				// add mark to parameter list
			optional=1;										// do it only once
		}
		name=GrabLabel(pLine);								// grab name
		if(name==NULL) break;
		pChain->Add(name,-1);								// add name to parameter list

		if(**pLine==')') (*pLine)++;						// ignore )
		if(**pLine=='(')									// mark to indicate optional params: (,name) syntax
		{
			(*pLine)++;										// skip the (
			if(!optional) pChain->Add("(",-1);				// add mark to parameter list (only once)
			optional=1;
		}
		if(**pLine!=',') break;								// no more labels
		(*pLine)++;											// skip the comma ,
	}

	return 0;
}

//--------------------------------------------------------
// Define procedure return value	RETVAL
//--------------------------------------------------------
int CEngine::Retval(STR label, STR keyword, STR* pLine)
{
	STR name;
	CLabel* pLabel;

	if(g_Symbols.Pass>1) return 0;							// ignored at pass 2

	if(!g_Symbols.pCurProc)									// only valid inside procedure
	{
		g_Log.Error("RETVAL is only valid inside a PROC",ERR_BENIGN,1);
		return 0;											// ignore
	}
	if(g_Symbols.pCurProc->m_pRetval)
	{
		g_Log.Error("RETVAL already defined",ERR_WARNING,1);
		return 0;											// ignore
	}

	SkipSeps(pLine," \t\n");
	name=GrabLabel(pLine);									// grab name
	if(name==NULL) return 0;

	pLabel=g_Symbols.FindLabel(name,1);						// find the label, within scope
	free(name);

	if(pLabel==NULL)
		g_Log.Error("Label not found for RETVAL",ERR_MISCODE,1);
	else
	{
		pLabel->m_Flags|=LF_PARAM;							// set PARAM flag
		g_Symbols.pCurProc->m_pRetval=pLabel;				// save into proc
	}
	SkipSeps(pLine," \t\n");
	if(**pLine==',')										// make sure there are no more
		g_Log.Error("Only one label can be specified with RETVAL, others ignored",ERR_BENIGN,1);

	return 0;
}

//--------------------------------------------------------
// Handle data modifiers	VAR CTE CONST FINAL ABSTRACT PRIVATE PROTECTED PUBLIC STATIC GLOBAL LOCAL
//--------------------------------------------------------
int CEngine::VarCte(STR label, STR keyword, STR* pLine)
{	
	CAVLnode* pNode;
	STR cmd=_strdup(keyword);								// so it can be freed
	STR s1;

	if((g_Symbols.pCurTypedef)&&(m_TypeType>2))
	{
		g_Log.Error("No data allowed within a TYPEDEF",ERR_ENDLINE,1);
		return 1;
	}

	while(1)
	{
		if(strcmp(cmd,"VAR")==0)							// place data in associated data segment
		{
			if(**pLine==':')
			{
				m_CmdFlags=(m_CmdFlags&~CF_CTE)|CF_VAR;		// set flag
				return 0;
			}
			else
				m_CmdFlags=(m_CmdFlags&~CF_CTE1)|CF_VAR1;	// set temporary flag
				
		}
		else if(strcmp(cmd,"CTE")==0)						// place data in current code segment
		{	
			if(**pLine==':')
			{
				m_CmdFlags=(m_CmdFlags&~CF_VAR)|CF_CTE;		// set flag
				return 0;
			}
			else
				m_CmdFlags=(m_CmdFlags&~CF_VAR1)|CF_CTE1;	// set temporary flag
		}
		else if(strcmp(cmd,"CONST")==0)						// data is read-only
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_MUTABLE)|CF_CONST;	
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_MUTABLE1)|CF_CONST1;	
		}		
		else if(strcmp(cmd,"MUTABLE")==0)					// data is not constant
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_CONST)|CF_MUTABLE;					
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_CONST1)|CF_MUTABLE1;
		}
		else if(strcmp(cmd,"FINAL")==0)						// proc is final
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_CONST|CF_FINAL|CF_ABSTRACT)|CF_FINAL;	
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_CONST1|CF_FINAL1|CF_ABSTRACT1)|CF_FINAL1;
		}		
		else if(strcmp(cmd,"ABSTRACT")==0)						// proc is abstract
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_CONST|CF_FINAL|CF_ABSTRACT)|CF_ABSTRACT;	
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_CONST1|CF_FINAL1|CF_ABSTRACT1)|CF_ABSTRACT1;	
		}
		else if(strcmp(cmd,"PUBLIC")==0)					// data is public
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_PUBLIC|CF_PRIVATE|CF_PROTECTED)|CF_PUBLIC;	
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_PUBLIC1|CF_PRIVATE1|CF_PROTECTED1)|CF_PUBLIC1;
		}		
		else if(strcmp(cmd,"PROTECTED")==0)					// data is protected
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_PUBLIC|CF_PRIVATE|CF_PROTECTED)|CF_PROTECTED;						
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_PUBLIC1|CF_PRIVATE1|CF_PROTECTED1)|CF_PROTECTED1;	
		}
		else if(strcmp(cmd,"PRIVATE")==0)					// data is private
		{	
			if(**pLine==':')
			{
				m_CmdFlags=m_CmdFlags&~(CF_PUBLIC|CF_PRIVATE|CF_PROTECTED)|CF_PRIVATE;					
				return 0;
			}
			else
				m_CmdFlags=m_CmdFlags&~(CF_PUBLIC1|CF_PRIVATE1|CF_PROTECTED1)|CF_PRIVATE1;
		}
		else if(strcmp(cmd,"STATIC")==0)					// data is static
		{	
			if(**pLine==':')
			{
				m_CmdFlags|=CF_STATIC;						
				return 0;
			}
			else
				m_CmdFlags|=CF_STATIC1;						
		}		
		else if(strcmp(cmd,"LOCAL")==0)						// label is local (scope limited to segment)
		{	
			if(**pLine==':')
			{
				m_CmdFlags|=CF_LOCAL;						
				m_CmdFlags&=~CF_GLOBAL;						// thus not global					
				return 0;
			}
			else if(strchr(";\n",**pLine))					// nothing else on this line (except comment starting with ; )
			{
				s1=g_Symbols.ScopeLabel(label,0x08);		// generate decorated name
				CodeLabel(s1);								// check/create it
				free(s1);
			}
			else
			{
				m_CmdFlags|=CF_LOCAL1;
				m_CmdFlags&=~CF_GLOBAL1;									
			}
		}		
		else if(strcmp(cmd,"GLOBAL")==0)					// label is global (scope is entire program)
		{	
			if(**pLine==':')
			{
				m_CmdFlags|=CF_GLOBAL;						
				m_CmdFlags&=~CF_LOCAL;						// thus not local					
				return 0;
			}
			else if(strchr(";\n",**pLine))					// nothing else on this line (except comment starting with ; )
			{
				s1=g_Symbols.ScopeLabel(label,0x10);		// generate decorated name
				CodeLabel(s1);								// check/create it
				free(s1);
			}
			else
			{
				m_CmdFlags|=CF_GLOBAL1;
				m_CmdFlags&=~CF_LOCAL1;						// thus not local					
			}
		}		
		else break;											// other command (presumably data type)

		SkipSeps(pLine,": \t");								// skip separators, including : 
		if(cmd) free(cmd);
		cmd=GrabLabel(pLine);								// grab next keyword
		if(!cmd) return 0;									// no more ( : syntax)
	}

	if(pNode=g_Symbols.Types.find(cmd))						// check if it's a data type
	{
		if((g_Symbols.pCurTypedef)&&(m_TypeType>2))
		{
			g_Log.Error("No data allowed within TYPEDEF",ERR_ENDLINE,1);
			return 1;
		}
		DeclareData(label,cmd,pNode->payload,pLine);		// handle data declaration
	}
	else if((pNode=g_Symbols.Classes.find(cmd)))			// check if it's a class name
	{
		DeclareObject(label,(CClass*)pNode->payload,pLine);	// declare an object
	}

	m_CmdFlags&=~(CF_VAR1|CF_CTE1|CF_PARAM1|CF_CONST1|CF_STATIC1|CF_LOCAL1|CF_GLOBAL1|CF_FINAL1);		// clear temporary flags
	
	if(cmd) free(cmd);
	return 0;
}

//--------------------------------------------------------
// Conditional assembly		IF ELSEIF ELIF
//--------------------------------------------------------
int CEngine::Ifs(STR label, STR cmd, STR* pLine)
{
	if(strcmp(cmd,"UNTIL")==0)								// REPEAT-UNTIL loop
	{
		if(EvalCondition(pLine,1))							// evaluate logical condition
		{													// true: exit macro
			g_Symbols.pCurMacro->Reset(0x07);
			return 0;
		}
		else												// false: repeat macro
		{
			if(g_Symbols.pCurMacro->m_Invocations>m_MaxLoops)
			{
				g_Symbols.pCurMacro->Reset(0x07);					// exit macro
				g_Log.Error("Too many repeats in REPEAT loop",ERR_CRITICAL,1);
				return 1;
			}
			g_Symbols.pCurMacro->Reset(0x04);				// rewind to first line
			g_Symbols.pCurMacro->m_Invocations++;			// so labels don't have the same name
			return 0;
		}
	}
	else if((strcmp(cmd,"WHILE")==0)||(strcmp(cmd,"FOR")==0))	// WHILE-LOOP or FOR-NEXT loop
	{
		if((g_Symbols.pCurMacro)&&(g_Symbols.pCurMacro->GetParam('Z')))	// we're inside the loop
		{
			if(EvalCondition(pLine,1))						// evaluate logical condition
			{												// true: repeat macro
				g_Symbols.pCurMacro->SetParam('Z',NULL);	// delete param for next time
				return 0;									// stay inside macro
			}
			else											// false: exit macro
			{
				g_Symbols.pCurMacro->Reset(0x07);			// empty macro, so we exit it
				return 0;
			}
		}
		else												// first time we see WHILE
			return Macro(label,cmd,pLine);					// enter new macro def	
	}
	else if(EvalCondition(pLine,1))							// IF ELIF 
		return 2;											// report true
	else 
		return 5;											// report false
}

//--------------------------------------------------------
// Defining new namespace	NAMESPACE
//--------------------------------------------------------
int CEngine::Namespace(STR label, STR cmd, STR* pLine)
{
	STR name;

	if(**pLine!='"') return 0;								// syntax: NAMESPACE "name"
	(*pLine)++;												// skip the initial "
	name=GrabLabel(pLine);									// grab label name

	g_Symbols.CurNamespace=_strcata(g_Symbols.CurNamespace,"/",1);
	g_Symbols.CurNamespace=_strcata(g_Symbols.CurNamespace,name,1);
	free(name);

	return 0;
}

//--------------------------------------------------------
// End of namespace			ENDN
//--------------------------------------------------------
int CEngine::EndNamespace(STR label, STR cmd, STR* pLine)
{
	STR p;
	
	if(g_Symbols.CurNamespace==NULL)						// none started
	{
		g_Log.Error("ENDN without matching NAMESPACE, ignored",ERR_BENIGN,1);
		return 0;
	}
	p=strrchr(g_Symbols.CurNamespace,'/');					// find last / mark
	if(p==NULL)												// none found
	{
		g_Log.Error("ENDN without matching NAMESPACE",ERR_BENIGN,1);
		return 0;
	}
	p=_strclip(g_Symbols.CurNamespace,p);					// remove last name
	free(g_Symbols.CurNamespace);							// free current namespace
	g_Symbols.CurNamespace=p;								// replace with truncated namespace
	
	return 0;
}

//--------------------------------------------------------
// Use a namespace			USING
//--------------------------------------------------------
int CEngine::Using(STR label, STR cmd, STR* pLine)
{
	STR s;
	CChain* pChain=NULL;

	if(**pLine=='~')
	{
		(*pLine)++;											// skip the ~
		s=GrabString(pLine,1);								// grab quoted string
		if(s[0]!='/')										// relative path
		{
			s=_strcata("/",s,2);							// make it absolute
			s=_strcata(g_Symbols.CurNamespace,s,2);			// relative to current namespace
		}
		if(g_Symbols.pUsing)
		{
			g_Symbols.pUsing->Remove(s,&g_Symbols.pUsing,0x01,-1);	// remove all occurences, free strings
		}
		else
		{
			g_Log.Error("Namespace not found for USING",ERR_WARNING,1);
		}
	}
	else if((**pLine=='0')&&(g_Symbols.pUsing))				// delete all used namaspaces
	{
		g_Symbols.pUsing->Purge(0x01);
		delete(g_Symbols.pUsing);
		g_Symbols.pUsing=NULL;
	}
	else													// add new namespace
	{
		s=GrabString(pLine,1);								// grab quoted string
		if(s[0]!='/')										// relative path
		{
			s=_strcata("/",s,2);							// make it absolute
			s=_strcata(g_Symbols.CurNamespace,s,2);			// relative to current namespace
		}
		g_Symbols.pUsing=CChain::Add(s,g_Symbols.pUsing,1);	// add it, no duplicate
	}

	return 0;												// don't free s, it's used in chain
}

//--------------------------------------------------------
// Handle user-defined settings		PRAGMA
//--------------------------------------------------------
int CEngine::Pragma(STR label, STR cmd, STR* pLine)
{
	STR	directive;
	CValue val,val2,val3,val4;
	STR s1;
	STR name;
	int i,j,padrec=-1,padchar=-1,addcr=-1,tagF=-1,numbered=-1,reclen=-1,comp=-1;
	char endline[]="01234567890123456789";

	directive=GrabLabel(pLine);
	SkipSeps(pLine," \t");

	// Error filtering by level

	if(strcmp(directive,"ERRORS")==0)
	{
		free(directive);

		if((**pLine==0)||(strchr("\n\r;",**pLine))) return 0;
		val=EvalExpression(pLine,4);						// grab value
		g_Log.m_WarnLevel=val.Value;						// warning level (issue messages)
		if(**pLine!=',') return 0;							// no more

		(*pLine)++;											// skip comma
		if((**pLine==0)||(strchr("\n\r;",**pLine))) return 0;
		val=EvalExpression(pLine,4);						// grab value
		if(val.Value>g_Log.m_WarnLevel)						// error level cannot be lower than warning
			g_Log.m_ErrLevel=val.Value;
		if(**pLine!=',') return 0;							// no more


		(*pLine)++;											// skip comma
		if((**pLine==0)||(strchr("\n\r;",**pLine))) return 0;
		val=EvalExpression(pLine,4);						// grab value
		if(val.Value>=g_Log.m_ErrLevel)						// fatal level cannot be lower than error
			g_Log.m_FatalLevel=val.Value;
		return 0;
	}

	// Suppress error messages

	else if(strcmp(directive,"SUPPRESS")==0)
	{
		s1=GrabString(pLine,1);								// grab quoted string
		if(s1[0]!=0)
			g_Log.m_Ignored.Add(s1,1);
	}

	// Prevent initialization (e.g. to do it from a file)

	else if(strcmp(directive,"NOINIT")==0)
	{
		g_Symbols.m_Initialized=-1;							// init only works if 0
	}

	// Set limits

	else if(strcmp(directive,"MAXLOOPS")==0)
	{
		val=EvalExpression(pLine,4);						// grab flag value
		if(val.Value==0)
			m_MaxLoops=MAXLOOPS;							// 0 means default
		else
			m_MaxLoops=val.Value;
	}

	else if(strcmp(directive,"MACRODEPTH")==0)
	{
		val=EvalExpression(pLine,4);						// grab flag value
		if(val.Value==0)
			m_Recursivity=MACRODEPTH;						// 0 means default
		else
			m_Recursivity=val.Value;
	}

	// Set record length and compression

	else if(strcmp(directive,"RECLEN")==0)
	{
		val=EvalExpression(pLine,4);						// grab flag value
		reclen=val.Value;
		if(**pLine!=',')									// there is more
		{
			(*pLine)++;
			val=EvalExpression(pLine,4);					// grab flag value
			if(val.Value==0)
				comp=0;
			else if(val.Value==-1)
				comp=-1;
			else
				comp=1;
		}
		g_Output.SetFormat(reclen,comp,-1,-1,-1,-1,-1,NULL);
	}

	// Set end-of-line sequence

	else if(strcmp(directive,"ENDLINE")==0)
	{
		val=EvalExpression(pLine,4);						// grab tagF flag value
		tagF=val.Value;
		if(**pLine!=',')									// do we stop here ?
		{
			g_Output.SetFormat(-1,-1,tagF,-1,-1,-1,-1,NULL);	// send modified params
			return 0;
		}
		(*pLine)++;											// more to come: skip the comma

		if(strchr("'\"",**pLine))							// quoted string
		{
			s1=GrabString(pLine,1);
			if(s1[0]==0)									// empty string
				padrec=0;									// no padding
			else
			{
				padrec=1;									// set flag
				padchar=(int)s1[0];							// set padding char
			}
		}
		else
		{
			val=EvalExpression(pLine,2);					// grab byte value
			padchar=val.Value&0xFF;							// set padding char
			padrec=1;
		}

		if(**pLine!=',')									// do we stop here ?
		{
			g_Output.SetFormat(-1,-1,tagF,padrec,padchar,-1,-1,NULL);	// send modified params
			return 0;
		}
		(*pLine)++;											// more to come: skip the comma
		
		val=EvalExpression(pLine,4);						// grab numbered records flag value
		numbered=val.Value;
		
		if(**pLine!=',')									// do we stop here ?
		{
			g_Output.SetFormat(-1,-1,tagF,padrec,padchar,numbered,-1,NULL);	// send modified params
			return 0;
		}
		(*pLine)++;											// more to come: skip the comma


		if(strchr("'\"",**pLine))							// quoted string
		{
			addcr=1;										// set flag
			s1=GrabString(pLine,1);
			if(s1[0]==0)									// empty string
				addcr=0;									// no endmark
			else
			{
				for(i=0;(i<20)&&(s1[i]);i++)				// copy endmark string
					endline[i]=s1[i];
			}
		}
		else
		{
			addcr=1;										// set flag
			for(i=0;i<20;i++)
			{
				val=EvalExpression(pLine,2);				// grab value
				endline[i]=val.Value&0xFF;					// set endmark char
				if(**pLine!=',') break;						// no more
				(*pLine)++;									// skip the comma
			}
			endline[i+1]='\0';								// end of string
		}

		if(addcr)											// output result
			g_Output.SetFormat(-1,-1,tagF,padrec,padchar,numbered,addcr,endline);
		else
			g_Output.SetFormat(-1,-1,tagF,padrec,padchar,numbered,addcr,NULL);	// in case there's no endline
	}

	// Set list file options

	else if(strcmp(directive,"LIST")==0)
	{
		s1=GrabLabel(pLine);								// grab option
		while(s1&&s1[0])
		{
			if(**pLine!='(')
			{
				g_Log.Error("Missing ( parenthesis",ERR_ENDLINE);
				free(s1);
				return 1;
			}
			(*pLine)++;										// skip the comma					
			if(strcmp(s1,"SHOW")==0)						// SHOW(address,code,source) each: 0 or 1
			{
				val.Value=val2.Value=val3.Value=val4.Value=i=0;
				if(**pLine!=')')							// get up to 3 numeric values
				{
					val=EvalExpression(pLine,4);			// get first value
					if(**pLine==',')						// is there more ?
					{
						(*pLine)++;							// skip the comma
						val2=EvalExpression(pLine,4);		// get second value
						if(**pLine==',')					// is there more ?
						{
							(*pLine)++;						// skip the comma
							val3=EvalExpression(pLine,4);	// get third value
						}
					}
				}
				if(val.Value) i|=0x01;
				if(val2.Value) i|=0x02;
				if(val3.Value) i|=0x04;
				g_List.SetFormat(i);						// set output format
			}
			else if(strcmp(s1,"ADDRESS_SEPS")==0)			// ADDRESS_SEPS(cc)
			{
				i=j=-1;
				if(**pLine!=')')
				{
					if(**pLine=='0') i=0;					// char 0 means no separator
					else i=(int)**pLine;					// grab segment separator as integer
					(*pLine)++;								// skip it
					if(**pLine!=')')						// is there more ?
					{
						if(**pLine=='0') j=0;				// char 0 means no separator
						else j=(int)**pLine;				// grab code separator as integer
						(*pLine)++;							// skip it
					}
					g_List.SetFormat(-1,i,-1,j);			// set output format
				}
				else
					g_List.SetFormat(-1,0,-1,0);			// () means no separators
			}
			else if(strcmp(s1,"ADDRESS_SEGMENT")==0)		// ADDRESS_SEGMENT(x) x=size in chars
			{
				if(**pLine!=')')
				{
					val=EvalExpression(pLine,4);			// get  value
					g_List.SetFormat(-1,-1,val.Value);		// set output format
				}
				else
					g_List.SetFormat(-1,-1,0);				// () means no segment
			}
			else if(strcmp(s1,"CODE_SIZE")==0)				// CODE_SIZE(x,y,z)
			{
				val.Value=val2.Value=val3.Value=0;
				if(**pLine!=')')							// get up to 3 numeric values
				{
					val=EvalExpression(pLine,4);			// get first value
					if(**pLine==',')						// is there more ?
					{
						(*pLine)++;							// skip the comma
						val2=EvalExpression(pLine,4);		// get second value
						if(**pLine==',')					// is there more ?
						{
							(*pLine)++;						// skip the comma
							val3=EvalExpression(pLine,4);	// get third value
						}
					}
				}
				g_List.SetFormat(-1,-1,-1,-1,val.Value,val2.Value,val3.Value);	// set output format
			}
			else if(strcmp(s1,"CODE_TAG")==0)				// CODE_TAG(x) x=0 or 1
			{
				if(**pLine!=')')
				{
					val=EvalExpression(pLine,4);			// get first value
					g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,val.Value);	// set output format
				}
				else
					g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,0);	// () means no tag
			}
			else if(strcmp(s1,"CODE_SEPS")==0)				// CODE_SEPS(cc)
			{
				i=j=-1;
				if(**pLine!=')')
				{
					if(**pLine=='0') i=0;					// char 0 means no separator
					else i=(int)**pLine;					// grab segment separator as integer
					(*pLine)++;								// skip it
					if(**pLine!=')')						// is there more ?
					{
						if(**pLine=='0') j=0;				// char 0 means no separator
						else j=(int)**pLine;				// grab code separator as integer
						(*pLine)++;							// skip it
					}
					g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,-1,i,j);	// set output format
				}
				else
					g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,-1,0,0);	// () means no separator
			}
			else if(strcmp(s1,"SOURCE_SIZE")==0)			// SOURCE_SIZE(x,y,z)
			{
				val.Value=val2.Value=val3.Value=0;
				if(**pLine!=')')
				{
					val=EvalExpression(pLine,4);			// get first value
					if(**pLine==',')						// is there more ?
					{
						(*pLine)++;							// skip the comma
						val2=EvalExpression(pLine,4);		// get second value
						if(**pLine==',')					// is there more ?
						{
							(*pLine)++;						// skip the comma
							val3=EvalExpression(pLine,4);	// get third value
						}
					}
				}
				g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,val.Value,val2.Value,val3.Value);	// set output format
			}
			else if(strcmp(s1,"SOURCE_MACRO")==0)			// SOURCE_MACRO(x) x=0, 1 or 2
			{
				if(**pLine!=')')
				{
					val=EvalExpression(pLine,4);			// get first value
					g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,val.Value);	// set output format
				}
				else
					g_List.SetFormat(-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,0);	// () means no tag
			}
			else if(strcmp(s1,"FILENAME")==0)				// FILENAME("file_path")
			{
				free(s1);									// reuse this ptr
				s1=GrabString(pLine,1);						// grab quoted string
				if(**pLine==',')							// is there more ?
				{
					(*pLine)++;								// skip the comma
					val=EvalExpression(pLine,4);			// get one value
					g_List.Open(s1,val.Value);				// use it as append flag
				}
				else
					g_List.Open(s1);						// default is no append
			}
			else
			{
				g_Log.Error("Illegal LIST option",ERR_WARNING);
			}
			if(**pLine!=')')								// final ) syntax check
				g_Log.Error("Missing ) parenthesis",ERR_BENIGN);	
			SkipSeps(pLine,") \t");							// skip spaces
			free(s1);
			s1=GrabLabel(pLine);							// get next option, if any
		}
	}

	// Output a table

	else if(strcmp(directive,"TABLE")==0)
	{
		name=GrabLabel(pLine);								// grab table name
		if(strcmp(name,"SYMBOLS")==0)
			g_List.SymbolTable(pLine,0);
		else if(strcmp(name,"CLASSES")==0)
			g_List.ClassTable(pLine);
		else if(strcmp(name,"MACROS")==0)
			g_List.MacroTable(pLine,0);
		else if(strcmp(name,"PROCS")==0)
			g_List.ProcTable(pLine,0);
		else if(strcmp(name,"SEGMENTS")==0)
			g_List.SegmentTable(pLine);
		else if((strcmp(name,"TYPES")==0)||(strcmp(name,"DATATYPES")==0))
			g_List.TypeTable(pLine);
		else if(strcmp(name,"CALLTYPES")==0)
			g_List.CalltypeTable(pLine);
		else if(strcmp(name,"ALIASES")==0)
			g_List.AliasTable(pLine);
	}
	else if(strcmp(directive,"SUBTABLE")==0)
	{
		name=GrabLabel(pLine);								// grab table name
		if((strcmp(name,"MEMBERS")==0)||(strcmp(name,"PARAMS")==0)||(strcmp(name,"OBJECTS")==0))
			g_List.SymbolTable(pLine,1);
		else if((strcmp(name,"MACROS")==0)||(strcmp(name,"PROLOGS")==0)||(strcmp(name,"CALLERS")==0)||(strcmp(name,"EPILOGS")==0))
			g_List.MacroTable(pLine,1);
		else if((strcmp(name,"PROCS")==0)||(strcmp(name,"FRIENDS")==0))
			g_List.ProcTable(pLine,2);
	}

	// Catch illegal directives

	else
	{
		g_Log.Error("Unrecognized PRAGMA directive, ignored",ERR_BENIGN,1);
	}

	free(directive);

	
	return 0;
}

//--------------------------------------------------------
// Handle data declaration
//--------------------------------------------------------
int CEngine::DeclareData(STR label, STR opcode, PTR payload, STR* pLine)
{	
	CType* pType=(CType*)payload;
	CClass* pClass=(CClass*)payload;
	int	size,isptr=0;
	char quote[]=".";
	CLabel* pLabel;
	CLabel* pProc;
	STR s1;
	STR old;

	if((g_Symbols.pCurTypedef)&&(m_TypeType==1))				// various language checks
	{
		g_Log.Error("No data allowed within TYPEDEF",ERR_ENDLINE,1);
		return 1;
	}
	if((g_Symbols.pCurProc)&&(g_Symbols.pCurProc->m_Flags&LF_ABSTRACT))
	{
		g_Log.Error("No data allowed within an ABSTRACT proc",ERR_ENDLINE,1);
		return 1;
	}
	if((g_Symbols.pCurClass)&&(g_Symbols.pCurClass->m_Flags&LF_INTERFACE)&&(m_CmdFlags&(CF_VAR|CF_VAR1)))
	{
		g_Log.Error("No variables allowed within an INTERFACE",ERR_ENDLINE,1);
		return 1;
	}
	if(strcmp(opcode,"CLASS")==0)	pType=NULL;				// called from DeclareObject()

	if((!m_pLabel)&&(!g_Symbols.pCurTypedef))				// inside structure/union ?
	{														// no							
		if((label==NULL)||(*label==0))						// no label provided
		{
			if(pType)
				pLabel=new CLabel("",pType);				// create dummy label
			else
				pLabel=new CLabel("",pClass);				// ditto for objects
		}
		else												// label provided
		{
			if((m_CmdFlags&CF_LOCAL1)||((m_CmdFlags&CF_LOCAL)&&!(m_CmdFlags&CF_GLOBAL1)))
				s1=g_Symbols.ScopeLabel(label,0x0D);		// generate local name without proc name
			else if((m_CmdFlags&CF_GLOBAL1)||((m_CmdFlags&CF_GLOBAL)&&!(m_CmdFlags&CF_LOCAL1)))
				s1=g_Symbols.ScopeLabel(label,0x15);		// generate global name without proc name
			else
				s1=g_Symbols.ScopeLabel(label);				// generate decorated name
			pLabel=g_Symbols.FindLabel(s1,5,g_Symbols.pCurClass);			// see if it already exists
			if(g_Symbols.Pass<2)							// first pass
			{
				if(pLabel)									// label should not exist
				{
					if(!pLabel->m_Flags&LF_FORWARD)
					{
						g_Log.Error("Label declared twice",ERR_WARNING,1);
						return 1;
					}
				}
				else
				{
					if(pType)
						pLabel=DataLabel(s1,pType);			// check/create it
					else
						pLabel=DataLabel(s1,NULL,pClass);	// ditto for objects
					free(s1);
				}
			}
			else											// second pass
			{
				if(!pLabel)									// label should exist
				{
					g_Log.Error("Label not found on pass 2",ERR_ENDLINE,2);	// should never happen
					return 1;
				}
			}
		}
		
		if((**pLine=='[')||((**pLine=='*')&&((*pLine)[1]=='[')))	// array declaration ( DATA*[] is an array of pointers)
		{
			DeclareArray(pLabel,pLine);
		}
		else												// non-array data
		{
			if(**pLine=='*')								// pointer
			{
				pLabel->m_Flags|=LF_PTR;					// set flag
				pLabel->m_Size=2;							// data word
				isptr=1;									// set flag
				(*pLine)++;									// skip the * sign
				if(strcmp(opcode,"PROC")==0)
				{
					SkipSeps(pLine," \t\n");				// skip separators
					old=*pLine;
					s1=GrabLabel(pLine);					// grab proc name
					pProc=g_Symbols.FindLabel(s1,1);		// find it
					free(s1);
					if(pProc==NULL)							// proc not found
					{
						g_Log.Error("Pointed PROC not found",ERR_ENDLINE,1);
						return 1;
					}
					pLabel->m_pCalltype=pProc->m_pCalltype;	// copy calling type (used by caller macro)
					*pLine=old;								// restore for initialization
				}
			}
			SkipSeps(pLine," \t\n");						// skip separators
			while(**pLine&&(**pLine!=' ')&&(**pLine!='\t')&&(**pLine!='\n'))	// use up all initialization
			{
				if(pType)
					size=InitData(pType,pType->m_Size,pLine,0,isptr,NULL);	// init one of this type (inarray=0)
				else if(isptr)								
					size=InitData(NULL,2,pLine,0,isptr,pClass);	// init ptr to object
				else
					size=InitObject(pClass,pLine,pLabel);	// init object
				if(size==0) break;
				if(pLabel->m_Size==0) pLabel->m_Size=size;	// init size to that of first value
				if((g_Symbols.Pass<2)&&(pLabel->m_Flags&LF_STACKVAR))	// stacked variable
					pLabel->m_Value-=size;					// reserve its size on the stack
				if(**pLine==',') (*pLine)++;				// skip comma, if any
				else break;
			}
		}
		pLabel->m_Flags&=~LF_FORWARD;						// remove forward flag, if any
	}
	else													// inside structure/union or typedef
	{
		if((label==NULL)||(*label==0))						// no label provided
		{
			g_Log.Error("No name provided for stucture/union member",ERR_CRITICAL,1);
			return 1;										// but always abort
		}

		if(m_pLabel)										// structure or union
		{
			if(g_Symbols.Pass<2)							// pass 1: create member
			{
				if((m_pLabel->m_pMembers)&&(m_pLabel->m_pMembers->Find(label)))
				{											// check if already exists among members
					g_Log.Error("Member already exists within structure/union",ERR_ENDLINE,1);
					return 1;										
				}
				else										// does not exist yet
				{
					if(pType)
						pLabel=new CLabel(label,pType,g_Symbols.pCurSeg);	// create label for data variable
					else
						pLabel=new CLabel(label,pClass,g_Symbols.pCurSeg);	// ditto for object
					m_pLabel->m_pMembers=CChain::Add(pLabel,m_pLabel->m_pMembers,-1);  // add at end of chain
				}
			}
			else if((m_pLabel->m_pMembers==NULL)||((pLabel=m_pLabel->m_pMembers->Find(label))==NULL))	// pass 2: get ptr
			{												
				g_Log.Error("Member of structure/union not found on pass 2",ERR_ENDLINE,2);
				return 1;									// abort if not found (should never happen)										
			}
		}
		else												// typedef structure/union
		{
			if(g_Symbols.Pass<2)							// pass 1: create member
			{
				if((g_Symbols.pCurTypedef->m_pMembers)&&(g_Symbols.pCurTypedef->m_pMembers->Find(label)))
				{												// check if already exists among members
					g_Log.Error("Structure/union member already exists within type",ERR_ENDLINE,1);
					return 1;										
				}
				else										// does not exist yet
				{
					if(pType)
						pLabel=new CLabel(label,pType,g_Symbols.pCurSeg);	// create data label
					else
						pLabel=new CLabel(label,pClass,g_Symbols.pCurSeg);	// ditto for objects
					g_Symbols.pCurTypedef->m_pMembers=CChain::Add(pLabel,g_Symbols.pCurTypedef->m_pMembers,-1);  // add at end of chain
				}
			}
			else return 0;									// don't do anything on pass 2
		}

		if((**pLine=='[')||((**pLine=='*')&&((*pLine)[1]=='[')))	// array declaration ( DATA*[] is an array of pointers)
		{
			size=DeclareArray(pLabel,pLine);	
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
			if(g_Symbols.pCurTypedef)						// typedef: skip initialization
			{
				if(isptr)
					size=2;									// ptr size is always 2
				else if(pType)										
					size=pType->m_Size;						// assume one of this type
				else if(pClass)
					size=pClass->m_Size;					// assume one of this class
				else
					size=0;									// should never happen
			}
			else
			{
				SkipSeps(pLine," \t\n");					// skip separators
				for(size=0;**pLine&&(**pLine!=' ')&&(**pLine!='\t')&&(**pLine!='\n');)	// use up all initialization
				{
					if(pType)
						size+=InitData(pType,pType->m_Size,pLine,0,isptr,NULL);	// init one of this type (inarray=0)
					else if(isptr)
						size=InitData(NULL,2,pLine,0,isptr,pClass);	// init ptr to object
					else
						size+=InitObject(pClass,pLine,pLabel);	// init object
					if(**pLine==',') (*pLine)++;				// skip comma, if any
					else break;
				}
			} 
		}

		if(m_TypeType==2)									// structure
		{
			if(m_pLabel)									// pure STRUCT
			{
				pLabel->m_Value=m_pLabel->m_Size;			// value = current offset in structure
				m_pLabel->m_Size+=size;						// add size of member to structure size
			}
			else											// TYPEDEF STRUCT
			{
				pLabel->m_Value=g_Symbols.pCurTypedef->m_Size;		// value = current offset in type
				g_Symbols.pCurTypedef->m_Size+=size;		// add size of member to type size
			}
		}
		else if(m_TypeType==3)								// union
		{
			pLabel->m_Value=0;								// offset is always zero
			if(m_pLabel)
			{
				if(m_pLabel->m_Size>0)
					g_Log.Error("Only one member of an UNION should be initialized",ERR_WARNING,1);
				m_pLabel->m_Size=max(m_pLabel->m_Size,size);	// keep size of the largest member
			}
			else											// typedef
			{
				if(g_Symbols.pCurTypedef->m_Size>0)
					g_Log.Error("Only one member of a TYPEDEF UNION should be initialized",ERR_WARNING,1);
				g_Symbols.pCurTypedef->m_Size=max(g_Symbols.pCurTypedef->m_Size,size);	// keep size of the largest member
			}
		}

		if((g_Symbols.Pass<2)&&(pLabel->m_Flags&LF_STACKVAR))	// stacked variable
			pLabel->m_Value-=pLabel->m_Size;				// reserve its size on the stack

	}

	return 0;     
}

//--------------------------------------------------------
// Handle data initialization
//--------------------------------------------------------
int CEngine::InitData(CType* pType, int grain, STR* pLine, int inarray, int isptr, CClass* pClass)
{
	int i,j,n,res,count=0;
	CValue val;
	char quote[]=".";
	STR old;
	CLabel* pLabel;
	CChain* pLink;
	int Dseg;
	int indata=0;
	int inclass=0;
	int onstack=0;
	
	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_CmdFlags&CF_VAR1)||((m_CmdFlags&CF_VAR)&&((m_CmdFlags&CF_CTE1)==0))))			// are we in VAR ?
	{
		Dseg=g_Symbols.pCurSeg->m_pDataseg->m_Number;		// data segment to use
		indata=1;											// flag to remember it
	}
	else
		Dseg=g_Symbols.pCurSeg->m_Number;					// otherwise, use current code segment
	
	if(indata&&g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Flags&LF_STACKVAR))	// stacked
		onstack=1;
	else if(indata&&g_Symbols.pCurClass&&((m_CmdFlags&(CF_STATIC|CF_STATIC1))==0))	// member var
		inclass=1;

	g_Output.CheckPC(Dseg);									// in case we just changed segment or VAR state

	// Pointer
	
	if(isptr)												// pointer
	{
		if(g_Symbols.pCurTypedef)
		{
			FindSeps(pLine,", \t}");						// skip init value
			return 2;										// typedef structure: just report size
		}
		if(onstack)											// stacked variable in procedure
		{
			if (g_Symbols.Pass<2) g_Symbols.pCurProc->m_Size+=2;	// reserve room in procedure stack
			FindSeps(pLine,", \t}");						// skip init value
			return 2;										// a pointer is 2 bytes
		}
		if(inclass)											// inside class declaration
		{
			g_Symbols.pCurClass->m_Size+=2;					// reserve room in object data space
			FindSeps(pLine,", \t}");						// skip init value
			return 2;										// a pointer is 2 bytes
		}

		if(g_Symbols.Pass<2)								// first pass
		{
			if(!indata)
				g_Symbols.pCurSeg->m_PC+=2;					// update PC for a data word
			else
				g_Symbols.pCurSeg->m_pDataseg->m_PC+=2;		// ditto in data segment
			FindSeps(pLine,", \t}");						// skip init value
		}
		else												// second pass
		{
			val=EvalExpression(pLine,4,4);					// grab word (could be 0 if pointer is not initialized)
			if(val.Flags&VF_REF)							// sanity check
			{
				g_Log.Error("Cannot take a pointer to a REF",ERR_ENDLINE,2);
			}
			if(val.pLabel)
			{
				if(pType)									// check if type matches
				{
					if(pType->Compat(val.pLabel->m_pType)>0x04) 
						g_Log.Error("Incompatible pointer types",ERR_ENDLINE,2);
				}
				else if((val.pLabel->m_pClass!=pClass)||(val.pLabel->m_pClass==NULL)||(val.pLabel->m_pClass->FindBaseclass(pClass->m_Name)==NULL))
						g_Log.Error("Incompatible object pointer",ERR_ENDLINE,2);	// check if class matches (baseclass ptr ok)
			}
			g_Output.EncodeWord(val.Value&0xFFFF,indata,val.Flags&VF_SEGMASK);	// encode pointer as a data word
		}
		return 2;											// and we're done
	} // pointer

	// Structure or union

	if(pType->m_pMembers)									// data type has members: structure or union
	{
		if(**pLine!='{')
			g_Log.Error("Init data for structure/union must be enclosed in { } marks",ERR_WARNING,1);
		else
			(*pLine)++;										// skip { mark

		for(pLink=pType->m_pMembers;pLink;pLink=pLink->m_pNext)	// iterate all members
		{
			pLabel=pLink->m_pLabel;							// get ptr to member
			if(pLabel->m_Dim[0])							// if it's an array
				i=InitArray(pLine,pLabel,-1);				// -1 flag: check if array of ptrs or objects
			else if(pLabel->m_pType)
				i=InitData(pLabel->m_pType,pLabel->m_pType->m_Size,pLine);	// recursively init one member, return size
			else if((pLabel->m_pClass)&&(pLabel->m_Flags&LF_PTR))
				i=InitData(NULL,2,pLine,0,1,pLabel->m_pClass);		// init object ptr
			else if(pLabel->m_pClass)
				i=InitObject(pLabel->m_pClass,pLine,pLabel); // init object member
			if(pLabel->m_Size==0) pLabel->m_Size=i;			// if that one had variable size, fix it
			count+=i;										// total size so far
			if(**pLine!=',') break;							// must be a comma between members
			(*pLine)++;										// skip it
		}

		if(**pLine!='}')
			g_Log.Error("Structure/union initialization: missing } sign",ERR_BENIGN,1);
		else
			(*pLine)++;										// skip } mark

		if(g_Symbols.pCurTypedef)	return count;			// typedef structure
		
		if(grain==1)										// pad with zeros if needed					
		{
			for(i=pType->m_Size-count;i>0;i--)				// bytewise
			{
				if(onstack)									// stacked
				{
					if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size++;	// reserve space
				}
				else if(inclass)							// inside class data declaration
					g_Symbols.pCurClass->m_Size++;			// reserve space	
				else
					g_Output.EncodeByte(0,indata);
			}
		}
		else
		{
			for(i=pType->m_Size-count;i>0;i-=2)				// wordwise
			{
				if(onstack)									// stacked
				{
					if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size+=2;		// reserve space
				}
				else if(inclass)							// inside class data declaration
					g_Symbols.pCurClass->m_Size+=2;			// reserve space	
				else
					g_Output.EncodeWord(0,indata);
			}
		}
		return pType->m_Size;								// and done	
	} // structure/union

	// All other types

	for(i=pType->m_Size-count;;)							// fill type size with data
	{
		switch(**pLine)
		{
		case '}':											// end of array initialization
			if(inarray) return count;
			(*pLine)++;										// skip the }
			g_Log.Error("Data initialization: Unexpected } sign",ERR_WARNING,1); // should not happen outside arrays
			break;			
		case '"':											// quoted string // TODO:check if text type ok
		case '\'':
		case '`':
			quote[0]=**pLine;								// remember delimiter			
			(*pLine)++;										// skip it
			old=*pLine;										// remember start point
			FindSeps(pLine,quote);							// find matching delimiter
			n=*pLine-old;									// calculate # of chars
			(*pLine)++;										// skip delimiter
			if(i>0)											// size defined ?
			{
				if(n>i)										// yes: check if ok
					g_Log.Error("Initialisation string is too long,truncated",ERR_WARNING,1);
				n=min(n,i);									// truncate if needed
			}
			else i=n;										// no: this will be the size
			if(g_Symbols.pCurTypedef)						// typedef structure
			{
				count+=n;
				SkipSeps(pLine," \t\n");					// skip whitespaces
				break;										// don't issue data or reserve space
			}
			if(quote[0]!='`')
			{
				for(j=0;j<n;j++,i--,old++,count++)			// for all characters in string
				{
					if(onstack)								// stacked
					{
						if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size++;		// reserve space7
					}
					else if(inclass)						// inside class data declaration
						g_Symbols.pCurClass->m_Size++;		// reserve space	
					else
						g_Output.EncodeByte(*old,indata);	// init char
				}
			}
			else											// basic bias
			{
				for(j=0;j<n;j++,i--,old++,count++)
				{
					if(onstack)								// stacked
					{
						if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size++;		// reserve space
					}
					else if(inclass)						// inside class data declaration
						g_Symbols.pCurClass->m_Size++;		// reserve space	
					else
						g_Output.EncodeByte((*old)+0x60,indata);	// add basic bias
				}
			}
			if((res=pType->Compat(TF_TEXT,n))>=0x04)		// check if text type and size is ok
			{
				g_Log.Error("Incompatible data types, cannot initialize",ERR_ENDLINE,2);
			}
			if(inarray) return count;						// force stop if we're in a text array
			break;
		case ',':											// numeric separator (comma)
			(*pLine)++;										// skip it
			break;
		case '\t':											// space before comment
		case ' ':
			FindSeps(pLine,"\n");							// skip to end of line
		case '\n':											// no more initialization
			if(inarray)
				g_Log.Error("Array initialization: missing } sign",ERR_BENIGN,1); 
			//(*pLine)++;										// skip linebreak
		case 0:												// end of line: pad rest of variable with zeros
			count+=i;
			if(g_Symbols.pCurTypedef)	return count;		// typedef structure
			if(grain==1)					
			{
				for(;i>0;i--)								// bytewise
				{
					if(onstack)								// stacked
					{
						if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size++;		// reserve space
					}
					else if(inclass)						// inside class data declaration
						g_Symbols.pCurClass->m_Size++;		// reserve space	
					else
						g_Output.EncodeByte(0,indata);
				}
			}
			else
			{
				for(;i>0;i-=2)								// wordwise
				{
					if(onstack)								// stacked
					{
						if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size+=2;		// reserve space
					}
					else if(inclass)						// inside class data declaration
						g_Symbols.pCurClass->m_Size+=2;		// reserve space	
					else
						g_Output.EncodeWord(0,indata);
				}
			}
			return count;									// and done
		default:											// all other characters 
			if(grain==1)
			{
				i--;										// decount it
				count++;
				val=EvalExpression(pLine,4);				// grab byte or word (should be byte)
				if(g_Symbols.pCurTypedef) break;			// typedef structure: don't issue data
				if(val.Flags&VF_REF)	
					g_Symbols.FixRef();						// in case it's a REF
				if(onstack)									// stacked
				{
					if(g_Symbols.Pass<2) g_Symbols.pCurProc->m_Size++;			// reserve space
				}
				else if(inclass)							// inside class data declaration
					g_Symbols.pCurClass->m_Size++;			// reserve space	
				else
					g_Output.EncodeByte(val.Value&0xFF,indata,val.Flags&VF_SEGMASK);	// encode byte
			}
			else
			{
				i-=2;										// decount 2 bytes
				count+=2;
				val=EvalExpression(pLine,4);				// grab word
				if(g_Symbols.pCurTypedef) break;			// typedef structure: don't issue data
				if(val.Flags&VF_REF)	
					g_Symbols.FixRef();						// in case it's a REF
				if(onstack)									// stacked
				{
					if(g_Symbols.Pass<2)	g_Symbols.pCurProc->m_Size+=2;			// reserve space
				}
				else if(inclass)							// inside class data declaration
					g_Symbols.pCurClass->m_Size+=2;			// reserve space	
				else
					g_Output.EncodeWord(val.Value&0xFFFF,indata,val.Flags&VF_SEGMASK);	// encode word
			}
			if(g_Symbols.Pass>1)
			{
				if(!pType->Validate(val.Value))
					g_Log.Error("Data initialization: value out of range",ERR_WARNING,2);
			}
			if(pType)
			{
				if(val.pLabel)								// check type compatibility
					res=pType->Compat(val.pLabel->m_pType);	// label provided
				else if(val.Value>0xFF)						// immediate value provided
					res=pType->Compat(TF_NUM,2,TF_SIGNED);	// word, signed or not
				else if(val.Value<-127)
					res=pType->Compat(TF_NUM|TF_SIGNED,2);	// signed word
				else if(val.Value<0)
					res=pType->Compat(TF_NUM|TF_SIGNED,1);	// signed byte			
				else
					res=pType->Compat(TF_NUM,1,TF_SIGNED);	// byte, signed or not		
				if(res>=0x04)								// tolerable, keep going
				{
					g_Log.Error("Incompatible data types, cannot initialize",ERR_ENDLINE,2);
				}
			}
			else if(pClass&&val.pLabel&&val.pLabel->m_pClass)
			{
				if((pClass!=val.pLabel->m_pClass)&&(pClass->FindBaseclass(val.pLabel->m_pClass->m_Name)==NULL))
					g_Log.Error("Incompatible classes, cannot initialize",ERR_ENDLINE,2);
			}
			break;
		}	// switch
		if(i>=0) break;
	}	// next i
	return count;											// how many bytes we encoded
}

//--------------------------------------------------------
// Handle array declaration
//
// Syntax: DATA[w][x][y][z]  max 4 dimensions, only the last can be empty (calculated from initialisation)
//--------------------------------------------------------
int CEngine::DeclareArray(CLabel* pLabel, STR* pLine)
{

	int elements,dim,ofwhat=0,size,tot=1;

	if(**pLine=='*')										// array of pointers e.g. DATA*[2][]
	{
		(*pLine)++;											// skip the *
		ofwhat=1;											// flag: array of pointers
	}
	else if(pLabel->m_Flags&LF_OBJECT) ofwhat=2;			// array of objects

	for (dim=0;dim<4;dim++)									// init all dimensions as 0
		pLabel->m_Dim[dim]=0;

	for(dim=0;(dim<4)&&(**pLine);dim++)						// in case of multidimensional array
	{
		if(**pLine=='[')									// new dimension
		{
			(*pLine)++;										// skip [
			SkipSeps(pLine," \t\n");						// skip whitespaces

			if(**pLine==']')								// number of elements not provided []
			{
				if(g_Symbols.pCurTypedef)					// not allowed inside a typedef
				{
					g_Log.Error("Array declaration: no dimension can be empty inside TYPEDEF",ERR_ENDLINE,1);
					return 0;								// error: default size
				}
				pLabel->m_Dim[dim]=-1;						// flag for "not declared"
				(*pLine)++;									// skip ]
				if(**pLine=='[')							// make sure no more [
						g_Log.Error("Array declaration: only last dimension can be empty",ERR_ENDLINE,1);
				tot=0;										// no size
				break;
			}
			
			elements=GetNumber(pLine,4).Value;				// get # of elements
			pLabel->m_Dim[dim]=elements;					// memorize it
			tot*=elements;									// total number of elements so far
			if(**pLine!=']')
				g_Log.Error("Missing ] in array declaration",ERR_BENIGN,1);
			else
			{
				(*pLine)++;									// skip ]
			}

		}
		else break;											// initialisation string reached
	}

	if(**pLine=='[')
		g_Log.Error("Maximum number of dimensions is 4",ERR_ENDLINE,1);

	if(ofwhat==0)											// array if data
		tot*=pLabel->m_pType->m_Size;						// total size in bytes			;
	else if(ofwhat==1)
		tot*=2;												// array of pointers
	else
		tot*=pLabel->m_pClass->m_Size;						// array of objects

	if(**pLine=='*')										// pointer to an array e.g. DATA[][]*
	{
		pLabel->m_Flags|=LF_PTR;							// set flag
		pLabel->m_Size=2;									// pointer is a data word
		(*pLine)++;											// skip the * sign
		if(m_pLabel) return 2;								// inside structure/union: no init
		if(g_Symbols.pCurTypedef) return 2;					// array inside a typedef: no init
		SkipSeps(pLine," \t");								// skip whitespace

		for(size=0;**pLine&&(**pLine!=' ')&&(**pLine!='\t')&&(**pLine!='\n');)	// use up all initialization (in case there are several pointers)
		{
			if(pLabel->m_pType)
				size+=InitData(pLabel->m_pType,pLabel->m_pType->m_Size,pLine,0,1,pLabel->m_pClass);	// init as data word (inarray=0, isptr=1)
			else if(pLabel->m_pClass)
				size+=InitData(pLabel->m_pType,pLabel->m_pClass->m_Size,pLine,0,1,pLabel->m_pClass);	// ditto for objects
			if(**pLine==',') (*pLine)++;					// skip comma, if any
			else break;
		}

		return size;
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
	if((pLabel->m_Flags&LF_FORWARD)&&(pLabel->m_Size!=tot))
	{
		g_Log.Error("Array size does not match FORWARD declaration",ERR_WARNING,1);
	}
	pLabel->m_Size=tot;										// declared size (possible 0 if variable size)
	SkipSeps(pLine," \t");									// skipe whitespace
	if(g_Symbols.pCurTypedef) return tot;					// array inside a typedef: skip initialization
	if(g_Symbols.pCurClass) return tot;						// array inside a class declaration: skip initialization
	
	for(size=0;;)											// use up all initialization (in case more arrays on same line)
	{
		size+=InitArray(pLine,pLabel,ofwhat);				// initialize one array, at least once in case no init
		if(**pLine==',')									// check if more arrays to init
		{
			(*pLine)++;										// skip the ,
		}
		if((**pLine==0)||(**pLine==' ')||(**pLine=='\t')||(**pLine=='\n')) break;	// no more
	}

	return size;
}


//--------------------------------------------------------
// Handle array initialisation 
//
// Syntax: DATA[w][x][y][z]  {value,value,value} 
// Multiple arrays: {value,value,value},{values,value,value}...
// Array of objects {{value,value,value},{},{value,value}}	May omit outside braces. Init data appears at end of array
//--------------------------------------------------------
int CEngine::InitArray(STR* pLine, CLabel* pLabel, int ofwhat)	// what: 0=normal 1=ptr 2=object -1=deduce from label flags
{
	int count=0,initdata,firstcount,addr,grain,elements,dim,Dseg,indata=0,j,nbobjects=0;

	if(ofwhat<0)											// deduce type from label
	{
		if(pLabel==NULL) ofwhat=0;							// no label
		else if(pLabel->m_Flags&LF_PTR) ofwhat=1;			// array of pointers
		else if(pLabel->m_Flags&LF_OBJECT) ofwhat=2;		// array of objects
		else ofwhat=0;										// array of variables
	}

	if((**pLine!='{')&&(ofwhat!=2))							// make sure it starts with { except for arrays of objects
	{
		g_Log.Error("Array initialisation: missing { sign, aborted",ERR_ENDLINE,1);
		FindSeps(pLine," \t\n");							// skip the rest of the line
		return 0;
	}
	else
	{
		if(**pLine=='{') (*pLine)++;						// skip the {

		if(ofwhat==0)										// array of variables
		{
			grain=pLabel->m_pType->m_Size;					// get size of one element
			while(**pLine&&((**pLine)!='}'))				// use up initialization upto }
			{
				count+=InitData(pLabel->m_pType,grain,pLine,1,0,pLabel->m_pClass);		// calculate array size (inarray=1)
				if(**pLine==',') (*pLine)++;				// skip comma, if any
				else break;
			}
		}
		else if(ofwhat==1)									// array of pointers
		{
			grain=2;										// pointers are data words
			while(**pLine&&((**pLine)!='}'))				// use up initialization upto }
			{
				count+=InitData(pLabel->m_pType,grain,pLine,1,1,pLabel->m_pClass);		// calculate array size (inarray=1 ofptrs=1)
				if(**pLine==',') (*pLine)++;				// skip comma, if any
				else break;
			}
		}
		else												// array of objects
		{
			grain=pLabel->m_pClass->m_Size;					// size of each element
			for(count=1,j=0;j<4;j++)						// number of elements
			{
				if(pLabel->m_Dim[j]>0) 
					count*=pLabel->m_Dim[j];				// add one dimension
				else
					break;									// no more
			}

			if(**pLine!='{')
			{
				if(*(*pLine-1)=='{')
					(*pLine)--;								// {{ syntax is optional, go back to single {
				else
					nbobjects=count;						// but we must know how many object to init
			}
			count*=grain;									// total size of array, start of init data
			firstcount=count;								// for first object in array

			for(addr=pLabel->m_Value;(nbobjects>0)||((**pLine)&&((**pLine)!='}'));addr+=grain,nbobjects--)	// use up initialization upto }
			{
				if(nbobjects);								// no initialization provided
				else if(**pLine!='{')						// {{ syntax
					g_Log.Error("Initialize array of objects: missing { sign assumed",ERR_BENIGN,1);
				else
					(*pLine)++;								// skip the {
			
				initdata=count+pLabel->m_Value;				// coin ptr to init data

				count+=InitObject(pLabel->m_pClass,pLine,pLabel,firstcount);	// initialize one object, reserve space for whole array  
				firstcount=0;								// don't reserve space again

				if(g_Symbols.Pass<2)						// remember each object on pass 1 
				{
					if(g_Symbols.pCurClass)					// we're in a class
						g_Symbols.pCurClass->m_Objects.Add(pLabel,-1);	// add it to list of object in class
					else
					{
						if((g_Symbols.pCurSeg)&&(g_Symbols.pCurSeg->m_Flags&SF_LOCAL))	// local segment
							g_Symbols.pCurSeg->m_Objects.Add(pLabel,-1,((addr<<16)&0xFFFF0000)+(initdata&0xFFFF));	// add it to list of object in segment
						else
							g_Symbols.pPSEG->m_Objects.Add(pLabel,-1,((addr<<16)&0xFFFF0000)+(initdata&0xFFFF));	// add it to list of object in $PSEG segment
					}
				}

				if(nbobjects)								// no initialization provided
					continue;								// next object
				else if(**pLine!='}')						// make sure it ends with }
					g_Log.Error("Initialize array of objects: missing } sign",ERR_BENIGN,1);
				else
					(*pLine)++;								// skip the } for object
				
				if(**pLine!=',') break;						// no more
				(*pLine)++;									// skip ,
			} // for 

		}

		if(**pLine!='}')									// make sure array ends with } 
		{
			if(ofwhat!=2)									// outer { } are optional for objects
				g_Log.Error("Array initialisation: missing } sign assumed",ERR_BENIGN,1);
		}
		else
			(*pLine)++;										// skip the }
	}

	if(pLabel->m_Size==0)									// variable size array: calculate total array size in bytes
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
		if(pLabel->m_Size==0)
		{
			g_Log.Error("Variable size arrays (e.g. AR[3][] ) must be intialized",ERR_ENDLINE,1);
			FindSeps(pLine," \t\n");						// skip the rest of the line
			return 0;
		}
	}

	if(ofwhat<2)											// not for objects, as init size depends on CTOR
	{
		if(count>pLabel->m_Size)							// check if initialization too big 
		{
			g_Log.Error("Array initialisation too big for array size",ERR_WARNING,1);
		}
		else if((count<pLabel->m_Size)&&(g_Symbols.pCurTypedef==NULL))	// too small: pad with zeros
		{
			if((g_Symbols.pCurSeg->m_pDataseg)&&((m_CmdFlags&CF_VAR1)||((m_CmdFlags&CF_VAR)&&((m_CmdFlags&CF_CTE1)==0))))			// are we in VAR ?
			{
				Dseg=g_Symbols.pCurSeg->m_pDataseg->m_Number;	// data segment to use
				indata=1;									// flag to remember it
			}
			else
				Dseg=g_Symbols.pCurSeg->m_Number;			// otherwise, use current code segment

			g_Output.CheckPC(Dseg);							// in case we just changed segment or VAR state
			if(grain==1)											
			{
				for(;count<pLabel->m_Size;count++)			// bytewise
				{
					if(indata&&g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Flags&LF_STACKVAR))
						g_Symbols.pCurProc->m_Size++;		// stacked
					else if(indata&&g_Symbols.pCurClass)	// inside class data declaration
						g_Symbols.pCurClass->m_Size++;		// reserve space	
					else
						g_Output.EncodeByte(0,indata);
				}	
			}
			else											// grain = 2
			{
				for(;count<pLabel->m_Size;count+=2)			// wordwise
				{
					if(indata&&g_Symbols.pCurProc&&(g_Symbols.pCurProc->m_Flags&LF_STACKVAR))
						g_Symbols.pCurProc->m_Size+=2;		// stacked
					else if(indata&&g_Symbols.pCurClass)	// inside class data declaration

						g_Symbols.pCurClass->m_Size+=2;		// reserve space	
					else
						g_Output.EncodeWord(0,indata);
				}
			}
		}
		count=pLabel->m_Size;								// revert to legal size
	}
	return count;
}


/*/--------------------------------------------------------
// Create a label with a given scope
//--------------------------------------------------------
CLabel* CEngine::MakeLabel(STR Name, CType* pType, STR scope)
{
	CLabel* pLabel;
	STR temp;

	temp=_strdup(Name);										// global label by default
	
	if((scope)&&(g_Symbols.pCurClass)&&((m_CmdFlags&(CF_STATIC|CF_STATIC1))==0))	// class member, not static
	{
		temp=_strcata(temp,":",1);							// modify label as name:class
		temp=_strcata(temp,g_Symbols.pCurClass->m_Name,1);
	}	

	if((scope)&&((m_CmdFlags&(CF_PARAM|CF_PARAM1))==0))		// scope provided, not a parameter
	{
		if((scope[0]==0)&&(g_Symbols.pCurProc))				// empty scope, use default
			scope=g_Symbols.pCurProc->m_Name;				// which is procedure name
		if(scope[0])										// we have a scope
		{
			temp=_strcata(temp,"@",1);						// modify label as name@scope
			temp=_strcata(temp,scope,1);
		}
	}

	pLabel=new CLabel(temp,pType,g_Symbols.pCurSeg);		// create label object
	g_Symbols.Labels.insert(temp,(PTR)pLabel);				// register it
	free(temp);												// housekeeping

	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_CmdFlags&CF_VAR1)||((m_CmdFlags&CF_VAR)&&!(m_CmdFlags&CF_CTE1))))	// if VAR: or VAR inline
		pLabel->m_pSegment=g_Symbols.pCurSeg->m_pDataseg;	// put data in associated DSEG 
	else
		pLabel->m_pSegment=g_Symbols.pCurSeg;				// otherwise in current segment

	if(m_CmdFlags&(CF_CTE1|CF_CONST|CF_CONST1))				// constant
		pLabel->m_Flags|=LF_CONST;							// set read-only flag
	if((m_CmdFlags&CF_CTE)&&(!(m_CmdFlags&CF_VAR1)))		// cte not modified as var
		pLabel->m_Flags|=LF_CONST;							// set read-only flag

	return pLabel;
}*/

//--------------------------------------------------------
// Resolve text when number is expected: alias, label, etc.
//--------------------------------------------------------
/*CValue CEngine::ResolveName(STR* pLine, int digits)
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
}
*/

//--------------------------------------------------------
// Class declaration	CLASS
//
// Syntax: Label CLASS EXTENDS baseclass INSIDE outerclass LOCAL GLOBAL ABSTRACT FINAL INTERFACE IMPLEMENTS interface_list
// or Label INTERFACE
// Valid on next lines: IMPLEMENTS interface_list
//--------------------------------------------------------
int CEngine::Class(STR label, STR cmd, STR* pLine)
{
	CLabel* pLabel;
	int mode=0,isinterface=0,islocal,clone;
	CClass* pClass;
	CClass* pClass2=NULL;
	CChain* pChain=NULL;
	STR keyword=NULL;
	STR baseclass=NULL;
	STR name=NULL;
	STR classname=NULL;
	STR old;
	STR outerclass=NULL;
	CAVLnode* pNode;

	if((g_Symbols.pCurTypedef)||(m_pLabel))					// various language checks
	{
		g_Log.Error("CLASS/INTERFACE command illegal within TYPEDEF/STRUCT/UNION block",ERR_CRITICAL,1);
		return 1;
	}
	if((label==NULL)||(*label==0))							// must have a name 
	{
		g_Log.Error("No label provided for CLASS/INTERFACE",ERR_CRITICAL,1);
		return 1;
	}												
	if(g_Symbols.pCurClass)									// we're inside a class: end it (no nested classes)
	{
		EndClass("","",NULL);								// end current class
	}
	if(g_Symbols.pCurProc)									// we're inside a procedure: end it
	{
		g_Log.Error("ENDP assumed",ERR_BENIGN,1);			// warning: ENDP assumed
		g_Symbols.pCurProc=NULL;							// exit current procedure
		m_CmdFlags&=~CF_ALL;								// clear all flags
	}
		
	old=*pLine;												// remember for clone
	islocal=g_Symbols.isLocal;								// current status
	SkipSeps(pLine," \t\n");								// skip spaces
	while(1)												// parse further keywords
	{
		if(keyword) free(keyword);
		keyword=GrabLabel(pLine,NULL,1);					// grab next keyword (or NULL)					
		if((keyword==NULL)||(keyword[0]==0)) break;			// no more
	
		if(strcmp(keyword,"EXTENDS")==0)					// EXTENDS baseclass
		{
			SkipSeps(pLine," \t\n");						// skip spaces
			baseclass=GrabLabel(pLine,NULL,1);				// grab baseclass name		
			if(baseclass==NULL)								// no base class name
			{
				g_Log.Error("Base class name missing",ERR_WARNING,1); 
			}
			else
			{
				pNode=g_Symbols.Classes.find(baseclass);	// see if baseclass exists and check it
				if(!pNode)											
					g_Log.Error("Base class not found. Ignored",ERR_WARNING,1); // does not exist
				else
				{
					pClass2=(CClass*)pNode->payload;		// baseclass found
					if(pClass2->m_Flags&LF_INTERFACE)
					{
						g_Log.Error("Base class should not be an interface. Ignored",ERR_WARNING,1);
						pClass=NULL;						// forget it
					}
				}
			}
			if(baseclass) free(baseclass);
		} // extends

		else if(strcmp(keyword,"INSIDE")==0)				// INSIDE classname 
		{
			SkipSeps(pLine," \t\n");						// skip spaces
			outerclass=GrabLabel(pLine,NULL,1);				// grab outer class name		
			if(outerclass==NULL)							// no name
				g_Log.Error("INSIDE: class name missing",ERR_WARNING,1); 
			else 
			{
				if(g_Symbols.Pass>1)						// only check on pass 2
				{
					pNode=g_Symbols.Classes.find(outerclass);	// see if outer class exists
					if(!pNode)											
						g_Log.Error("Outer class not found for INSIDE",ERR_MISCODE,1); // does not exist
				}
				outerclass=_strcata(":",outerclass,2);		// add leading separator
			}
		} // inside

		else if(strcmp(keyword,"ABSTRACT")==0)				// ABSTRACT
		{
			if(m_CmdFlags&LF_FINAL)
				g_Log.Error("Cannot be ABSTACT and FINAL. Will be FINAL",ERR_WARNING,1);	// warning: can't be final and abstract
			else
				m_CmdFlags|=LF_ABSTRACT;
		}
		else if(strcmp(keyword,"FINAL")==0)					// FINAL
		{
			if(m_CmdFlags&LF_ABSTRACT)
				g_Log.Error("Cannot be ABSTRACT and FINAL. Will be ABSTRACT",ERR_WARNING,1);	// warning: can't be final and abstract
			else
				m_CmdFlags|=LF_FINAL;
		}
		else if(strcmp(keyword,"LOCAL")==0)					// LOCAL
		{
			islocal=1;
		}
		else if(strcmp(keyword,"GLOBAL")==0)				// GLOBAL
		{
			islocal=0;
		}
		
		else if(strcmp(keyword,"CLONE")==0)					// CLONE a class for another segment
		{
			clone=1;
			if(g_Symbols.pCurMacro)						// we're expanding it
			{
				classname=_strndup(g_Symbols.pCurMacro->m_Name,strcspn(g_Symbols.pCurMacro->m_Name,"#"));
				if(strcmp(classname,label)==0)
				{
					islocal=1;							// will be local by definition
					clone=0;							// not the clone command
				}
			}
			if(clone)
			{											// start storing it inside a macro
				if(m_InMacro)
				{
					g_Log.Error("Cannot clone inside a macro",ERR_ENDLINE,1);	// make sure it's not already inside another macro
					return 1;
				}
				if(g_Symbols.pCurSeg==NULL)
				{
					g_Log.Error("Cannot clone without a segment",ERR_ENDLINE,1);	// make sure it's not already inside another macro
					return 1;
				}
				m_InMacro=3;							// remember we're cloning a class
				classname=_strcata(label,"#");			// coin macro name
				classname=_strcata(classname,g_Symbols.pCurSeg->m_Name);
				if(g_Symbols.Pass<2)					// only create macro on pass 1			
				{
					m_pMacrobody=new CMacro;			// create new macro
					g_Symbols.Macros.insert(classname,(PTR)m_pMacrobody);	// add it to macro tree
					m_pMacrobody->Declare(classname,NULL);	// no parameters
					free(classname);
					classname=_strcata(label," ");		// reconstitute current line
					classname=_strcata(classname,cmd,1);
					classname=_strcata(classname," ",1);
					classname=_strcata(classname,old,1);
					m_pMacrobody->AppendLine(classname);	// add current line to macro body
				}
				else if((pNode=g_Symbols.Macros.find(classname)))		// check if it's a macro
				{
					m_pMacrobody=(CMacro*)pNode->payload;	// remember so it can be invoked upon completion
				}
				free(classname);
				return 0;
			}
		} // clone

		else if(strcmp(keyword,"IMPLEMENTS")==0)			// IMPLEMENTS list_of_interfaces
		{
			while(1)										// get list of interfaces implemented
			{
				SkipSeps(pLine," \t\n");					// skip spaces
				name=GrabLabel(pLine,NULL,1);				// grab interface name
				if(name==NULL) break;						// no more
				pNode=g_Symbols.Classes.find(name);			// see if interface exists and check it
				if(!pNode)											
					g_Log.Error("Interface not found. Ignored",ERR_WARNING,1); // does not exist
				else
				{
					pLabel=(CLabel*)pNode->payload;			// pointer to class
					if((pLabel->m_Flags&LF_INTERFACE)==0)	// make sure it's an interface
						g_Log.Error("Not an interface, ignored by IMPLEMENTS",ERR_WARNING,1);	
					else
						pChain=new CChain(pLabel,pChain);	// add it to chain
				}
				if(name) free(name);
				FindSeps(pLine,",");
				SkipSeps(pLine," \t\n");
			}
		}
		else if(strcmp(keyword,"INTERFACE")==0)				// CLASS INTERFACE syntax
		{
			isinterface=1;									// set flag for later
		}
		else
		{
			g_Log.Error("Illegal keyword in CLASS declaration",ERR_WARNING,1);
			break;
		}
		if(**pLine==',') (*pLine)++;						// skip the comma
	}
	if(keyword) free(keyword);

	g_Symbols.isLocal=islocal;
	classname=g_Symbols.ScopeLabel(label);					// decorate name if local
	if(outerclass)											// if inner class
		classname=_strcata(classname,outerclass,3);			// append outer class name
	pNode=g_Symbols.Classes.find(classname);				// see if it exists 
	if(g_Symbols.Pass<2)									// first pass
	{
		if(pNode)											// class should not exist
		{
			pClass=(CClass*)pNode->payload;					// point to it 
			if(!pClass->m_Flags&LF_FORWARD)
			{
				g_Log.Error("Class declared twice",ERR_CRITICAL,1);		
				return 1;
			}
		}
		else												// create it
		{
			pClass=new CClass(classname);					// create class
			g_Symbols.Classes.insert(classname,(PTR)pClass);	// register it
		}
		pClass->m_pSegment=g_Symbols.pCurSeg;				// use current segment
	}
	else													// second pass
	{
		if(!pNode)											// class should exist
		{
			g_Log.Error("Class not found on pass 2",ERR_CRITICAL,2);	// should never happen
			return 1;
		}
		else
		{
			pClass=(CClass*)pNode->payload;					// point to it 
		}
	}

	g_Symbols.pCurClass=pClass;								// remember we're in this class declaration

	if(strcmp(cmd,"INTERFACE")==0) 							// shortcut for CLASS INTERFACE
		isinterface=1;										// set flag

	if(isinterface)											// class is an interface
	{
		pClass->m_Flags=LF_CLASS|LF_INTERFACE|LF_ABSTRACT;	// set flags 
		pClass->m_pBaseClass=NULL;							// no base class
		pClass->m_pImplements=NULL;							// no interface implemented
		m_CmdFlags=(m_CmdFlags&~CF_VAR)|CF_CTE|CF_PUBLIC;	// command flags: set CTE and PUBLIC by default
		if(pClass2)
			g_Log.Error("An INTERFACE cannot extend a base class",ERR_WARNING,1);
		if(pChain)
			g_Log.Error("An INTERFACE cannot implement another",ERR_WARNING,1);
		return 0;
	}
	m_CmdFlags=(m_CmdFlags&~CF_CTE)|CF_VAR|CF_PUBLIC;		// command flags: set VAR and PUBLIC by default

//	if(g_Symbols.Pass>1) return 0;							// on pass 2 stop here

	if(pClass2)												// baseclass specified
	{
		pClass->m_pBaseClass=pClass2;						// use baseclass
		pClass->m_pSegment=pClass2->m_pSegment;				// must be in same segment
	}

	if(pChain)												// class implements interface(s)
	{
		pClass->m_pImplements=pChain;						// set list of interfaces
	}

	return 0;
}

//--------------------------------------------------------
// End of a class		ENDC
//--------------------------------------------------------
int CEngine::EndClass(STR label, STR cmd, STR* pLine)
{
	CClass* pClass;
	CChain* pChain=NULL;
	CChain* pMember;
	CProc* pProc;
	CLabel* pLab;
	STR s;
	int seg,dim,offset,objs,i;

	if(!g_Symbols.pCurClass)
	{
		g_Log.Error("ENDC encounterd without matching CLASS or INTERFACE, ignored",ERR_BENIGN,1);
		return 0;
	}

	if(g_Symbols.Pass<2)									// only check on pass 1
	{
		for(pChain=g_Symbols.pCurClass->m_pImplements;pChain;pChain=pChain->m_pNext)	// iterate list of implemented interfaces
		{
			pClass=(CClass*)pChain->m_pLabel;				// get interface ptr
			if(pClass==NULL) continue;						// should never happen
			for(pMember=pClass->m_pMemberProcs;pMember;pMember=pMember->m_pNext)	// list of procs that must be implemented
			{
				if(!g_Symbols.pCurClass->m_pMemberProcs->Find(((CProc*)pMember->m_pLabel)->m_Name))
				{
					g_Log.Error("Missing a PROC in an implemented interface",ERR_WARNING,1);
				}
			}
		}
		if(g_Symbols.pCurSeg) g_Symbols.pCurClass->m_IniClass=g_Symbols.pCurSeg->m_PC;	// remember end of class
		s=g_Symbols.ScopeLabel("$INICLASS");				// generate decorated name 
		m_CmdFlags|=CF_PUBLIC1;								// trick to make it public
		CodeLabel(s);										// create label pointing here
		free(s);
	}
	
	if(g_Symbols.pCurSeg&&(g_Symbols.pCurSeg->m_Flags&SF_LOCAL))		// reset local flag according to segment
		g_Symbols.isLocal=1;
	else
		g_Symbols.isLocal=0;

	// Generate v-table initialisation data
	
	g_Output.CheckPC(g_Symbols.pCurSeg->m_Number);										// in case class has no code
	if(g_Symbols.pCurClass->m_pMemberProcs &&(pProc=(CProc*)g_Symbols.pCurClass->m_pMemberProcs->Find("DTOR")))	// find destructor
	{
		g_Output.EncodeWord(pProc->m_Value);				// write destructor offset to code segment
	}
	else
		g_Output.EncodeWord(0);								// no destructor

	g_Output.EncodeWord(g_Symbols.pCurClass->m_MaxSize);	// object data size

	if(g_Symbols.pCurClass->m_pMemberProcs) pChain=g_Symbols.pCurClass->m_pMemberProcs;
	for(;pChain!=NULL;pChain=pChain->m_pNext)				// walk list of procs
	{
		pProc=(CProc*)pChain->m_pLabel;						// get one
		if(pProc->m_Flags&LF_BLWP)							// BLWP proc
		{
			g_Output.EncodeWord(pProc->m_Offset);			// offset of entry in object data space
			g_Output.EncodeWord(pProc->m_Wregs.Value,0,pProc->m_Wregs.Flags&VF_SEGMASK);	// workspace
			g_Output.EncodeWord(pProc->m_Address,0,pProc->m_pCodeSeg->m_Number);	// real address
		}
//		else if(pProc->m_Flags&LF_VIRTUAL)					// virtual BL proc
		else												// all BL procs
		{
			g_Output.EncodeWord(pProc->m_Value);			// offset  of entry in object data space
			g_Output.EncodeWord(0);							// >0000 is code for B @
			g_Output.EncodeWord(pProc->m_Address,0,pProc->m_pCodeSeg->m_Number);	// real address
		}
	}
	g_Output.EncodeWord(0);									// end mark

	if(g_Symbols.pCurClass->m_pMemberProcs &&(pProc=(CProc*)g_Symbols.pCurClass->m_pMemberProcs->Find("CTOR")))	// find constructor
	{
		g_Output.EncodeWord(pProc->m_Value);				// write constructor offset to code segment
	}
	else
		g_Output.EncodeWord(0);								// no constructor

	// Generate list of nested objects

	for(pChain=g_Symbols.pCurClass->m_Objects.m_pNext;pChain;pChain=pChain->m_pNext)	// walk object chain
	{
		pLab=pChain->m_pLabel;
		if(pLab->m_pSegment) seg=pLab->m_pSegment->m_Number;	// get segment number
		
		for(dim=0,objs=1;(pLab->m_Dim[dim])&&(dim<4);dim++)	// number of objects if array
			objs*=pLab->m_Dim[dim];

		for(i=0,offset=0;i<objs;i++,offset+=pLab->m_pClass->m_Size)	// list each object in array 
		{
			g_Output.EncodeWord((pLab->m_Value+offset)&0xFFFF,0,SN_NONE);	// encode object offset as a data word
			if(pLab->m_pClass->m_pSegment)
				g_Output.EncodeWord(pLab->m_pClass->m_IniClass,0,pLab->m_pClass->m_pSegment->m_Number);	// encode init table address 
			else
				g_Output.EncodeWord(pLab->m_pClass->m_IniClass,0,SN_NONE); // class not in a segment (should never happen)
			g_Output.EncodeWord(0);								// mark to indicate no initialisation required
		}
	}

	g_Output.EncodeWord(0);									// end-of-list mark


	g_Symbols.pCurClass->m_MaxSize=g_Symbols.pCurClass->m_Size;	// remember for v-table in pass 2

	g_Symbols.pCurClass=NULL;								// no more current class
	g_Symbols.CurFlags=0;									// clear all typedef flags
	m_CmdFlags&=~CF_ALLCL;									// clear all command flags

	if(g_Symbols.pCurProc)									// in case we're in a proc
	{
		g_Log.Error("ENDP assumed before ENDC",ERR_BENIGN,1);	
		g_Symbols.pCurProc=NULL;							// no more current procedure
	}

	return 0;
}

//--------------------------------------------------------
// Interfaces implemented	IMPLEMENTS

//--------------------------------------------------------
int CEngine::Implements(STR label, STR cmd, STR* pLine)
{
	STR	name;
	CLabel* pLabel;
	CAVLnode* pNode;

	if(g_Symbols.Pass>1) return 0;							// only on pass 1

	if(!g_Symbols.pCurClass)								// only valid inside a class
	{
		g_Log.Error("IMPLEMENTS is only valid inside a class, ignored",ERR_BENIGN,1);	
		return 1;
	}

	while(1)												// get list of interfaces implemented
	{
		SkipSeps(pLine," \t\n");							// skip spaces
		name=GrabLabel(pLine);								// grab interface name
		if((name==NULL)||(name[0]==0)) break;				// no more
		pNode=g_Symbols.Classes.find(name);					// see if interface exists and check it
		if(!pNode)											
			g_Log.Error("Interface not found. Ignored",ERR_WARNING,1); // does not exist
		else
		{
			pLabel=(CLabel*)pNode->payload;					// pointer to class
			if((pLabel->m_Flags&LF_INTERFACE)==0)			// make sure it's an interface
				g_Log.Error("Not an interface, ignored by IMPLEMENTS",ERR_WARNING,1);	
			else
				g_Symbols.pCurClass->m_pImplements=new CChain(pLabel,g_Symbols.pCurClass->m_pImplements);	// add it to chain
		}
		FindSeps(pLine,",");
		SkipSeps(pLine," \t\n");
	}
	return 0;
}

//--------------------------------------------------------
// List of friend functions	  FRIEND
//--------------------------------------------------------
int CEngine::Friend(STR label, STR cmd, STR* pLine)
{
	CLabel* pLab=NULL;
	STR label1=NULL;

	if(g_Symbols.pCurClass==NULL)
	{
		if(g_Symbols.Pass<2) g_Log.Error("FRIEND is only valid within a CLASS",ERR_ENDLINE,1);
		return 1;
	}

	while(1)												// can be more than one
	{
		label1=GrabLabel(pLine);							// grab label name 
		if(label1==NULL)									// there must be at least one
		{
			if(g_Symbols.Pass<2) g_Log.Error("Expected syntax: FRIEND proc1,proc2,etc.",ERR_ENDLINE,1);
			return 1;
		}
		if(g_Symbols.Pass<2)
		{
			g_Symbols.pCurClass->m_pFriends=CChain::Add(label1,g_Symbols.pCurClass->m_pFriends,-1);	// add name at end of chain
		}
		else												// pass 2
		{
			pLab=g_Symbols.FindLabel(label1);				// see if label exists
			if(pLab==NULL)
			{
				g_Log.Error("Label not found for FRIEND",ERR_CRITICAL,2);
				return 1;
			}
			if(!(pLab->m_Flags&LF_PROC)||(pLab->m_Flags&LF_MEMBER))	// make sure it's a non-member proc
			{
				g_Log.Error("A FRIEND must be a non-member PROC",ERR_ENDLINE,2);
				return 1;
			}
		}
		if(**pLine!=',') break;								// no more
		(*pLine)++;											// skip the comma
	}

	return 0;
}

//--------------------------------------------------------
// Immediate label (re)assignment  EQU REQU 
//--------------------------------------------------------
int CEngine::Equate(STR label, STR cmd, STR* pLine)
{
	CLabel* pLab=NULL;
	STR label1=NULL;
	CValue	val;

	if(strcmp(cmd,"REQU")==0)								// REQU re-equate
	{
		label1=GrabLabel(pLine);							// grab label name 
		if((label1==NULL)||(**pLine!=','))					// syntax: REQU label,value
		{
			g_Log.Error("Expected syntax: (no label) REQU label,value",ERR_ENDLINE,1);
			return 1;
		}
		pLab=g_Symbols.FindLabel(label1);					// see if already exists (ok if not)
		(*pLine)++;											// skip the comma
		label=label1;										// for later
	}
	else													// EQU simple equate
	{
		pLab=g_Symbols.FindLabel(label);					// see if already exists
		if(pLab&&(g_Symbols.Pass<2))						// illegal on first pass
		{
			g_Log.Error("To modify a label use REQU, not EQU",ERR_ENDLINE,1);
			return 1;
		}
	}
	val=EvalExpression(pLine,4);							// grab value
	
	if(pLab==NULL)											// label not found (on pass 1)
	{
		pLab=new CLabel(label,val.Value);					// create a new label with specified value
		pLab->m_pType=m_pTypeEquate;
		g_Symbols.Labels.insert(label,(PTR)pLab);			// register it
	}
	
//	if(pLab->m_Flags)										// make sure user is not messing up with the system
//	{
//		g_Log.Error("Can only REQU a label previously created with EQU or REQU",ERR_ENDLINE);
//		return 1;
//	}

	if(strcmp(cmd,"REQU")==0) pLab->m_Value=val.Value;		// modify value (for REQU)

	if(label1) free(label1);
	return 0;
}

//--------------------------------------------------------
// Enumeration declaration	ENUM  FLAGS
// Syntax: typename ENUM (start,step,end1,end2,...) label1,label2,...
//--------------------------------------------------------
int CEngine::Enum(STR label, STR cmd, STR* pLine)
{
	int start,step=1,stop[100];								// parameters for incrementation
	int v;													// current enum value
	int n;													// number of labels created so far
	int i;
	int isflags;
	STR name=NULL;
	STR name2=NULL;
	CValue val;
	CLabel* pLabel;
	char* ptr1, *ptr2;
	char* pBuf;
	char Buf[100];
	int wildcard;
	CType* pType;

	if(g_Symbols.Pass>1) return 0;							// first pass only

	if(strcmp(cmd,"ENUM")==0)
	{
		start=0;											// init start value
		isflags=0;											// remember command
	}
	else 
	{
		start=1;
		isflags=1;
	}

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
		SkipSeps(pLine," \t\n");							// and any spaces	
	}

	for(i=0,wildcard=0,n=1,v=start;i<100;)					// parse label list
	{
		if(wildcard==0)										// previous label had no wildcards or stop reached
		{
			if(n>1)											// except for first label
			{
				if(**pLine!=',') break;						// no more labels: done
				(*pLine)++;									// skip the ,
			}
			if(name) free(name);
			name=GrabLabel(pLine,"#%");						// get new label, accept # and %
			if(name==NULL) break;							// no more: done
		}
		else if((step>0)&&(v>=stop[i]))						// wildcard end value reached
		{
			i++;											// next end value
			wildcard=0;										// reset flag
			continue;										// next label
		}
		else if((step<0)&&((v<=stop[i])||(isflags&&(v==0))))		// wildcard end value reached counting down (or zero reached when shifting right)
		{
			i++;
			wildcard=0;
			continue;
		}

		if(name2) free(name2);
		name2=_strdup(name);								// temporary copy
	
		if(strchr(name,'#'))								// wildcard # present
		{
			for(Buf[0]=0,pBuf=Buf,ptr1=name2;(ptr2=strchr(ptr1,'#'))!=NULL;ptr1=ptr2+1)	// replace # with label number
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
			for(Buf[0]=0,pBuf=Buf,ptr1=name2;(ptr2=strchr(ptr1,'%'))!=NULL;ptr1=ptr2+1) // replace % with label value
			{
				pBuf=strncat(pBuf,ptr1,ptr2-ptr1);			// get first part
				pBuf+=ptr2-ptr1;							// adjust ptr
				pBuf+=sprintf(pBuf,"%d",v);					// insert number
				wildcard=1;									// set flags: don't grab new label
			}
			if(name2) free(name2);
			name2=_strdup(Buf);								// temporary copy
		}

		pLabel=new CLabel(name2,v,NULL,m_pTypeEquate,NULL);	// create label object
		g_Symbols.Labels.insert(name2,(PTR)pLabel);			// register it
		if(!isflags)										// command = enum
		{
			v+=step;										// next enum value
		}
		else												// command = flags
		{
			if(step>0)
				v=v<<step;									// shift left
			else
				v=v>>-step;									// shift right
		}
		n++;												// next label
	} // for	

	if(name) free(name);									// housekeeping
	if(name2) free(name2);

	if(label&&label[0])										// make it a data type (name = label)
	{
		pType=new CType(label,2,2,TF_NUM);					// create new type object
		if(isflags)
			pType->m_Step=-0xFFFF;							// accept all bits (negative step indicates a flag type)
		else pType->m_Step=abs(step);						// positive step indicates an integer

		pType->m_Min=start;									// save limit values
		pType->m_Max=v;										// if max<min CType::Validate will use negative step

		g_Symbols.Types.insert(pType->m_Name,(PTR)pType);	// insert it into tree
	}

	return 0;
}

//--------------------------------------------------------
// Start defining a calling type	CALLDEF
//--------------------------------------------------------
int CEngine::CallDef(STR label, STR cmd, STR* pLine)
{
	CAVLnode* pNode;
	CValue val;

	m_InCalldef=1;
	if(g_Symbols.Pass>1) return 0;							// ignored at pass 2

	if((label==NULL)||(*label==0))							// error: no name provided for calling type
	{
		g_Log.Error("CALLDEF must have a name (missing label)",ERR_CRITICAL,1);		
		return 1;
	}
	if(m_pMacrobody)										// error: no macro declaration within a macro
	{
		g_Log.Error("Cannot use CALLDEF within a macro",ERR_CRITICAL,1);		
		return 1;
	}
	if(m_pCalltype)											// error: no call def within another
	{
		g_Log.Error("Nested CALLDEF are not allowed",ERR_CRITICAL,1);		
		return 1;
	}

	pNode=g_Symbols.Calltypes.find(label);					// see if it exists
	if(pNode==NULL)											// no
	{
		m_pCalltype=new CCalltype(label);					// create new call type
		g_Symbols.Calltypes.insert(label,(PTR)m_pCalltype);		// add it to calling types tree
	}
	else
	{
		g_Log.Error("CALLDEF already exists, updating it",ERR_BENIGN,1);
		m_pCalltype=(CCalltype*)(pNode->payload);			// reuse old one
	}

	val=EvalExpression(pLine,4);							// grab numeric value (if any)
	if(val.Flags&VF_RELOC)
		g_Log.Error("Relocatable value not allowed with CALLDEF",ERR_WARNING,1);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed with CALLDEF",ERR_WARNING,1);
	else
		m_pCalltype->m_Flags=val.Value;						// set flags

	return 0;
}

//--------------------------------------------------------
// Clone a calltype inside another		CLONE
//
// Syntax CLONE calltype or CLONE calltype.$EPILOG or CLONE calltype.$EPILOG.cmacroname or clone macroname
// Syntax CLONE procname,"segmentname" or classname,"segmentname"
//--------------------------------------------------------
int CEngine::Clone(STR label, STR cmd, STR* pLine)
{
	STR callname;
	STR macname=NULL;
	STR subname;
	CAVLnode* pNode=NULL;
	CCalltype* pOldType;
	CMacro* pMac;
	CMacro* pNewMac;
	int flags=0;

	if(m_InCalldef==0)										// CLONE command for proc or classes	
	{
		macname=GrabLabel(pLine);							// grab proc or class name
		macname=_strcata(macname,"#",1);
		if(**pLine==',')
		{
			(*pLine)++;										// skip the comma
			subname=GrabString(pLine);						// segment name
			macname=_strcata(macname,subname,1);			// coin label#segmentname 
		}
		else
			macname=_strcata(macname,"$BLANK",1);			// noname segment

		pNode=g_Symbols.Macros.find(macname);				// check macro exists
		if(pNode==NULL)
		{
			g_Log.Error("Clone not found",ERR_ENDLINE,1);
			return 1;
		}
		
		pMac=(CMacro*)pNode->payload;						// get macro ptr
		pMac->Invoke(NULL,NULL);							// process the invocation
		return Parse(pMac,NULL);							// recursive call to process the macro body
	}

	// CLONE within a TYPEDEF

	if(g_Symbols.Pass>1) return 0;							// skip it at pass 2
	callname=GrabLabel(pLine);								// grab typedef name
	pNode=g_Symbols.Calltypes.find(callname);				// see if it exists
	if(pNode==NULL)											// no
	{
		g_Log.Error("Calltype to CLONE not found",ERR_ENDLINE,1);		
		return 1;
	}
	pOldType=(CCalltype*)(pNode->payload);

	if(**pLine!='.') 
		flags=0x07;											// clone entire calltype
	else
	{
		(*pLine)++;											// skip the dot
		subname=GrabLabel(pLine);
		if(strcmp(subname,"$PROLOG")==0)					// clone the prolog
		{
			flags=0x01;
		}
		else if(strcmp(subname,"$CALLER")==0)				// clone one or all callers
		{
			flags=0x02;
			if(**pLine=='.')								// macro name specified
			{
				(*pLine)++;									// skip the dot
				macname=GrabLabel(pLine);					// grab macro name
			}
		}
		else if(strcmp(subname,"$EPILOG")==0)				// clone one or all epilogs
		{
			flags=0x04;
			if(**pLine=='.')								// macro name specified
			{
				(*pLine)++;									// skip the dot
				macname=GrabLabel(pLine);					// grab macro name
			}
		}
		else												// clone a specific macro by name
		{
			flags=0x06;										// check callers and epilogs
			macname=subname;
		}
	}


	if((flags&0x01)&&(pOldType->m_pProlog))					// check if prolog to clone
	{
		if(m_pCalltype->m_pProlog==NULL)					// check if one already exists
		{
			m_pCalltype->m_pProlog = new CMacro(pOldType->m_pProlog);// clone prolog macro
		}
	}

	if((flags&0x04)&&(pOldType->m_pEpilog))					// check if prolog to clone
	{
		for(pMac=pOldType->m_pEpilog;pMac!=NULL;pMac=pMac->m_pNext)
		{
			if((macname!=NULL)&&(strcmp(macname,pMac->m_Name)!=0)) continue;	// skip if different name specified

			if(m_pCalltype->Find(pMac->m_Name,2)==NULL)		// make sure it does not exist yet
			{
				pNewMac=new CMacro(pMac);					// copy old macro into new one
				m_pCalltype->Add(pNewMac,2,pMac->m_Name);	// add to list
			}
		}
	}

	if((flags&0x02)&&(pOldType->m_pCaller))					// check if caller to clone
	{
		for(pMac=pOldType->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)
		{
			if((macname!=NULL)&&(strcmp(macname,pMac->m_Name)!=0)) continue;	// skip if different name specified

			if(m_pCalltype->Find(pMac->m_Name,1)==NULL)		// make sure it does not exist yet
			{
				pNewMac=new CMacro(pMac);					// copy old macro into new one
				m_pCalltype->Add(pNewMac,1,pMac->m_Name);	// add to list
			}
			else if(macname!=NULL)							// only warn if name specified
			{
				g_Log.Error("Macro already exists, cannot CLONE",ERR_WARNING,1);		
			}
		}
	}

	return 0;
}


//--------------------------------------------------------
// Parse the CALL macro
// --------------------
// Possible syntax:
//	CALL @PROC			symbolic
//  CALL *PTR			indirect (cannot pass params/retval)
//  CALL(type) *Rx		register indirect (must indicate calling type)
//  CALL @OBJECT.PROC	object
//  CALL *PTR->PROC		pointer
//	CALL(class) *Rx->PROC register pointer (must indicate object class)
//--------------------------------------------------------
int CEngine::ParseCall(STR* pLine, STR macroname)
{
	STR obj=NULL;
	STR ptr=NULL;
	STR proc=NULL;
	STR reg=NULL;
	STR cast=NULL;
	STR classname=NULL;
	CProc* pProc=NULL;
	int Flags=0;
	int Type=0;
	CLabel* pLabel1;
	CLabel* pLabel2;
	CValue val;
	STR old;
	STR name1;
	STR name2;
	STR params;
	CCalltype* pCalltype;
	CMacro* pMac;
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
			g_Log.Error("Parentheses ) not closed",ERR_BENIGN,1);
		SkipSeps(pLine," \t");
		params=*pLine;
	}

	if(**pLine=='@')					
	{
		(*pLine)++;											// skip the @ sign
		name1=GrabLabel(pLine);
		pLabel1=g_Symbols.FindLabel(name1,1);				// check labels  
		if(!pLabel1)										// error label not found
		{
			g_Log.Error("Label not found for call macro",ERR_ENDLINE,1);
			return 1;
		}
		if(pLabel1->m_Flags&LF_OBJECT)						// check if it's an object
		{
			if(**pLine!='.')								// check syntax
			{
				g_Log.Error("Member proc should be called with @OBJ.PROC syntax",ERR_ENDLINE,1);
				return 1;
			}
			(*pLine)++;										// skip the dot
			name2=GrabLabel(pLine);
			pLabel2=g_Symbols.FindLabel(name2,1,pLabel1->m_pClass);			// check labels 
			if(!pLabel2)											// error label not found
			{
				g_Log.Error("Label not found",ERR_ENDLINE,1);
				return 1;
			}
			Type=CT_OBJECT;
			pProc=(CProc*)pLabel2;
			proc=name2;
			obj=name1;
			classname=pLabel1->m_pClass->m_Name;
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
		old=*pLine;
		if((**pLine=='R')||((**pLine>='0')&&(**pLine<='9')))	// possible register
		{
			val=EvalExpression(pLine,0);					// grab register number (0 = trick for *Rn+)
			if((val.Value>=0)&&(val.Value<15)) 				// valid register number
			{
				if(cast==NULL)								// make sure there was a cast
				{
					g_Log.Error("CALL(cast) syntax required with a register pointer",ERR_ENDLINE,1);
					return 1;
				}
				if((**pLine=='-')&&((*pLine)[1]=='>'))		// register pointer to object
				{
					(*pLine)+=2;							// skip the arrow
					name2=GrabLabel(pLine);
					pLabel2=g_Symbols.FindLabel(name2,1);	// check labels   TODO ajust scope parameter to look for member proc
					if(!pLabel2)							// label not found
					{
						g_Log.Error("Label not found",ERR_ENDLINE,1);
						return 1;
					}
					pClass=(CClass*)g_Symbols.FindLabel(cast);	// see if it already exists 
					if(pClass==NULL)						// check if label is indeed a class
					{
						g_Log.Error("Invalid class name",ERR_ENDLINE,1);
						return 1;
					}
					Type=CT_REGPTR;
					pProc=(CProc*)pLabel2;
					proc=name2;
					ptr=cast;
					classname=cast;
				}
				else										// register pointer to fct
				{
					pNode=g_Symbols.Calltypes.find(cast);	// see if it exists
					if(pNode==NULL)
					{
						g_Log.Error("Invalid calling type",ERR_ENDLINE,1);
						return 1;
					}
					Type=CT_REGISTER;
					*pLine=old;								// return to Rx
					reg=GrabLabel(pLine);					// grab register  
				}
			}
			*pLine=old;										// not a register, restore old pointer
		}

		if(Type!=CT_REGISTER)								// not a register, check if pointer
		{
			name1=GrabLabel(pLine);							// grab pointer name
			pLabel1=g_Symbols.FindLabel(name1,1);			// find it
			if(!pLabel1)									// label not found
			{
				g_Log.Error("Label not found",ERR_ENDLINE,1);
				return 1;
			}
			if(**pLine=='.')								// check syntax
			{
				g_Log.Error("Member proc should be called with *PTR->PROC syntax",ERR_ENDLINE,1);
				return 1;
			}
			else if((**pLine=='-')&&((*pLine)[1]=='>'))		// pointer to object
			{
				(*pLine)+=2;								// skip the arrow
				name2=GrabLabel(pLine);
				pLabel2=g_Symbols.FindLabel(name2,1,pLabel1->m_pClass);		// check labels  
				if(!pLabel2)								// label not found
				{
					g_Log.Error("Label not found",ERR_ENDLINE,1);
					return 1;
				}
				Type=CT_PTR;
				pProc=(CProc*)pLabel2;
				proc=name2;
				ptr=name1;
				if(pLabel1->m_pClass) classname=pLabel1->m_pClass->m_Name;
			}
			else											// ptr to a regular proc
			{
				Type=CT_INDIRECT;
				pProc=(CProc*)pLabel1;						// to recover calling type
				ptr=name1;
			}
		}
	}
	else
	{
			g_Log.Error("Illegal call syntax",ERR_ENDLINE,1);
			return 1;
	}

	if(pProc==NULL)											// no specific proc named
	{
		if(cast==NULL)										// make sure we have a calling type
		{
			g_Log.Error("A (cast) is required",ERR_ENDLINE,1);
			return 1;
		}
		pNode=g_Symbols.Calltypes.find(cast);				// see if it exists
		if(pNode==NULL)
		{
			g_Log.Error("PROC calling type does not exist",ERR_ENDLINE,1);
			return 1;
		}
		pCalltype=(CCalltype*)pNode->payload;
		if(pCalltype->m_pCaller==NULL)						// check if calling macro defined
		{
				g_Log.Error("No such CALL for this calling type",ERR_ENDLINE,1);
				return 1;
		}
		for(pMac=pCalltype->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)	// find the right one
		{
			if(strcmp(pMac->m_Name,macroname)==0) break;	// found
		}
		if(pMac==NULL)										// not found
		{
				g_Log.Error("No such CALL for this PROC",ERR_ENDLINE,1);
				return 1;
		}
	}
	else
	{
		if((pProc->m_pCalltype==NULL)||(pProc->m_pCalltype->m_pCaller==NULL))	// check if calling macro defined
		{
				g_Log.Error("No such CALL for this PROC",ERR_ENDLINE,1);
				return 1;
		}
		for(pMac=pProc->m_pCalltype->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)	// find the right one
		{
			if(strcmp(pMac->m_Name,macroname)==0) break;	// found
		}
		if(pMac==NULL)										// not found
		{
				g_Log.Error("No such CALL for this PROC",ERR_ENDLINE,1);
				return 1;
		}
	}
	
	pLabel1=g_Symbols.FindLabel("_P_FLAGS");				// see if label already exists
	if(pLabel1==NULL)										// not yet
	{
		pLabel1=new CLabel("_P_FLAGS",NULL,NULL);			// create label object
		g_Symbols.Labels.insert("_P_FLAGS",(PTR)pLabel1);	// register it
	}
	pLabel1->m_Value=Flags;

	pLabel1=g_Symbols.FindLabel("_C_TYPE");					// see if label already exists
	if(pLabel1==NULL)										// not yet
	{
		pLabel1=new CLabel("_C_TYPE",NULL,NULL);			// create label object
		g_Symbols.Labels.insert("_C_TYPE",(PTR)pLabel1);	// register it
	}
	pLabel1->m_Value=Type;

	ParseParams(pLine,pProc);								// parse arguments into parameters, if any

	while(**pLine==',')										// return value expected
	{
		if(pProc->m_pRetval==NULL)
		{
			g_Log.Error("No RETVAL defined for this PROC",ERR_MISCODE,1);
			break;
		}
		
		if(GenerateMove(2,pLine,&m_GetRetval,pProc->m_pRetval,pProc->m_Size)) break;
	}

	*pLine=params;											// restore initial ptr
	if(pMac->Invoke(NULL,*pLine)>0)							// invoke macro
	{														// an error occured
		g_Log.Error("CALL macro invocation error",ERR_ENDLINE,1);
		return 0;
	}

	if(proc) pMac->SetParam('N',proc);						// assing macro parameters (overwrite if needed)
	if(ptr) pMac->SetParam('P',ptr);
	if(obj) pMac->SetParam('O',obj);
	if(reg) pMac->SetParam('R',reg);
	if(classname) pMac->SetParam('C',classname);

	return Parse(pMac,NULL);								// recursive call to process the macro body
}


//--------------------------------------------------------
// Parse arguments of a CALL, copy them into proc params
// Syntax: CALL(@VAR1,Rx,VAR2,>1234),@retval
//--------------------------------------------------------
int CEngine::ParseParams(STR* pLine, CProc* pProc)
{
	CChain* pList;
	CChain* pChain;
	int	Flags,immed,ok=0,noargs;
	int listnb,par,i;
	STR oldline;
	STR nbpar0=NULL;
	STR nbpar1=NULL;
	STR nbpar2=NULL;
	STR parlist0=NULL;
	STR parlist1=NULL;
	STR parlist2=NULL;

	m_PassParams.Reset(3);									// reset special macros
	m_ImmedData.Reset(3);
	m_GetRetval.Reset(3);
	
	if(pProc->m_pParams==NULL)								// no params were defined
	{
		if(**pLine!='(') return 0;							// no arguments passed after proc name: done
		(*pLine)++;											// skip the ( sign
		SkipSeps(pLine," \t\n");							// and any spaces	
		if(**pLine==')') return 0;							// empty argument list () after proc name: done
		g_Log.Error("No PARAMS defined in this PROC",ERR_WARNING,1);
		return 1;
	}
	else if(**pLine=='(')									// (argument_list) syntax
	{
		(*pLine)++;											// skip the ( sign
		SkipSeps(pLine," \t\n");							// and any spaces	
		if(**pLine==')') noargs=1;							// empty argument list () after proc name
		else noargs=0;										// flag to indicate no arguments passed in the CALL
	}
	else noargs=1;											//	no (args) syntax
	
	oldline=*pLine;											// remember this point

	for(pList=pProc->m_pParams,listnb=0;pList;pList=pList->m_pChain,listnb++)	// check parallel chains corresponding to individual PARAMS statements
	{
		Flags=0;											// init variables changed by GenerateMove()
		immed=0;
		pChain=pList->m_pNext;								// pointer to a PARAMS list
		
		if((pChain)&&(strncmp(pChain->m_pLabel->m_Name,"PARLIST:",8)==0))	// parameter list number requested
		{
			if(!parlist0)									// prepare commands with full label name (only once)
			{
				parlist0=_strcata(" CLR @",pChain->m_pLabel->m_Name);
				parlist0=_strcata(parlist0,"(6)",1);	
				parlist1=_strcata(" INC @",pChain->m_pLabel->m_Name);
				parlist1=_strcata(parlist1,"(6)",1);	
				parlist2=_strcata(" INCT @",pChain->m_pLabel->m_Name);
				parlist2=_strcata(parlist2,"(6)",1);	
			}
			pChain=pChain->m_pNext;							// skip this parameter
		}
		if((pChain)&&(strncmp(pChain->m_pLabel->m_Name,"NBPAR:",6)==0))	// parameter count requested
		{	
			if(!nbpar0)										// prepare commands
			{
				nbpar0=_strcata(" CLR @",pChain->m_pLabel->m_Name);	
				nbpar0=_strcata(nbpar0,"(6)",1);	
				nbpar1=_strcata(" INC @",pChain->m_pLabel->m_Name);
				nbpar1=_strcata(nbpar1,"(6)",1);	
				nbpar2=_strcata(" INCT @",pChain->m_pLabel->m_Name);
				nbpar2=_strcata(nbpar2,"(6)",1);	
			}
			pChain=pChain->m_pNext;							// skip this parameter
		}

		par=0;												// number of params
		if(!pChain)											// empty PARAMS list
		{
			if(noargs)										// no arguments passed
			{
				ok=1;										// perfect, we're done
				break;
			}
			continue;										// skip this empty list, arguments were provided
		}
		if(noargs)											// no arguments in the CALL
		{
			if(pChain->m_Option==0)	continue;				// first param is not optional: skip this chain
			ok=1;											// match found
			break;
		}

		for(;(pChain)&&(**pLine)&&(**pLine!=')');pChain=pChain->m_pNext)		// process comma-separated list of arguments and parameter chain
		{
			if(GenerateMove(1,pLine,&m_PassParams,pChain->m_pLabel,pProc->m_Size+2,&Flags,&immed)) break;	// exit loop if error
			SkipSeps(pLine," \t\n");
			par++;											// count parameters
			if(**pLine==',')								// more arguments to come
			{
				(*pLine)++;									// skip the comma
			}
			else if(**pLine==')')							// end of list
			{
				(*pLine)++;									// skip the )
				if(pChain->m_pNext&&(pChain->m_pNext->m_Option==0)) break;	// more params declared, not optional
				ok=1;										// indicate success
				break;										// done
			}
			else break;										// illegal syntax
		} // param loop
		if(ok) break;										// success

		*pLine=oldline;										// reset line pointer
		m_PassParams.Reset(3);								// reset special macros
		m_ImmedData.Reset(3);
		m_GetRetval.Reset(3);
	} // list loop

	if(!ok)													// nothing worked
	{
		g_Log.Error("CALL argument list does not match PARAMS for this PROC",ERR_ENDLINE,1);
		if(parlist0) delete parlist0;						// cleanup
		if(parlist1) delete parlist1;
		if(parlist2) delete parlist2;
		if(nbpar0) delete nbpar0;
		if(nbpar1) delete nbpar1;
		if(nbpar2) delete nbpar2;
		return 1;
	}

	if(parlist0)											// list number was requested
	{
		m_PassParams.AppendLine(parlist0);					// first list is #0: issue CLR statement
		for(i=0;i<listnb;i+=2)								
		{
			if(listnb-i==1) m_PassParams.AppendLine(parlist1);		// for uneven numbers: issue INC statement
			else m_PassParams.AppendLine(parlist2);			// otherwise INCT
		}
	}
	if(nbpar0)												// list number was requested
	{
		m_PassParams.AppendLine(nbpar0);					// no params: issue CLR statement
		for(i=0;i<par;i+=2)								
		{
			if(par-i==1) m_PassParams.AppendLine(nbpar1);		// for uneven numbers: issue INC statement
			else m_PassParams.AppendLine(nbpar2);			// otherwise INCT
		}
	}
	if(parlist0) delete parlist0;							// cleanup
	if(parlist1) delete parlist1;
	if(parlist2) delete parlist2;
	if(nbpar0) delete nbpar0;
	if(nbpar1) delete nbpar1;
	if(nbpar2) delete nbpar2;

	if(Flags&0x01)											// R1 was saved inside GenerateMove (Flags was set)
	{
		m_PassParams.AppendLine(" MOV @SAVR1,1");
	}
	if(Flags&0x02)											// R2 was saved
	{
		m_PassParams.AppendLine(" MOV @SAVR2,2");
	}
	if(immed>0)												// IMMEDATA must be issued
	{
		m_PassParams.AppendLine(" JMP OVERIM");				// jump over it
		m_PassParams.AppendLine("IMD IMMEDATA");			// issue immediate data
		m_PassParams.AppendLine("OVERIM");
	}

	return 0;
}


//--------------------------------------------------------
// Grab return value in epilog	PUTRETVAL
//--------------------------------------------------------
int CEngine::PutRetval(STR label, STR keyword, STR* pLine)
{
	m_PutRetval.Reset(3);									// forget current body
	m_ImmedData.Reset(3);

	if((**pLine==NULL)||(**pLine==';')) return 0;			// no parameter

	if(g_Symbols.pCurProc->m_pRetval==NULL)
	{
		g_Log.Error("No RETVAL defined for this PROC",ERR_WARNING,1);
		return 1;
	}
	
	if(GenerateMove(3,pLine,&m_PutRetval,g_Symbols.pCurProc->m_pRetval,0)) return 1;

	m_PutRetval.Invoke(NULL,"");
	return Parse(&m_PutRetval,NULL);						// process newly created macro body
}

//--------------------------------------------------------
// Create/verify a label for a line of code
//--------------------------------------------------------
CLabel* CEngine::CodeLabel(STR Name, CType* pType, CClass* pClass)
{
	CLabel* pLabel;
	
	if((Name==NULL)||(Name[0]==0)) return NULL;				// safety check

	if(!g_Symbols.pCurSeg)
	{
		g_Log.Error("Internal error: no current segment",ERR_WARNING);
		return NULL;
	}

	pLabel=g_Symbols.FindLabel(Name,2);						// see if label exists (scope already provided, don't check classes)

	if(g_Symbols.Pass<2)									// pass 1
	{
		if(pLabel)											// label aready exists
			g_Log.Error("Label declared twice",ERR_BENIGN,1);

		if(pType==NULL) pType=m_pTypeCodelabel;
		pLabel=new CLabel(Name,g_Symbols.pCurSeg->m_PC,g_Symbols.pCurSeg,pType,pClass);	// create a new label with PC value
		g_Symbols.Labels.insert(Name,(PTR)pLabel);			// register it
		if(m_CmdFlags&CF_PUBLIC1) pLabel->m_Flags|=LF_PUBLIC;	// set object-oriented flags (if any)
		else if(m_CmdFlags&CF_PROTECTED1) pLabel->m_Flags|=LF_PROTECTED;
		else if(m_CmdFlags&CF_PRIVATE1) pLabel->m_Flags|=LF_PRIVATE;
		else if(m_CmdFlags&CF_PUBLIC) pLabel->m_Flags|=LF_PUBLIC;
		else if(m_CmdFlags&CF_PROTECTED) pLabel->m_Flags|=LF_PROTECTED;
		else if(m_CmdFlags&CF_PRIVATE) pLabel->m_Flags|=LF_PRIVATE;
		else pLabel->m_Flags|=LF_PROTECTED;					// protected by default
		if(m_CmdFlags&CF_LOCAL1) pLabel->m_Flags|=LF_LOCAL;	// set scope flag
		else if((m_CmdFlags&CF_LOCAL)&&(!(m_CmdFlags&CF_GLOBAL1))) pLabel->m_Flags|=LF_LOCAL;
		if(!(m_CmdFlags&CF_MUTABLE1)&&(!(m_CmdFlags&CF_MUTABLE)||(m_CmdFlags&CF_CONST1))) 
			pLabel->m_Flags|=LF_CONST;
		if(m_CmdFlags&(CF_STATIC|CF_STATIC1))
		{
			pLabel->m_Flags|=LF_STATIC;						// mark static class member
			pLabel->m_Value=g_Symbols.pCurSeg->m_PC;		// substitute static address
		}
	}
	else													// pass 2
	{
		if(!pLabel)											// label not found
		{
			g_Log.Error("Code label not found on pass 2",ERR_WARNING,2);
			return NULL;
		}
		if(pLabel->m_Value!=g_Symbols.pCurSeg->m_PC)		// value doesn't match pass 1
			g_Log.Error("Code label has different value on pass 2",ERR_WARNING,2);
	}
	return pLabel;
}

//--------------------------------------------------------
// Create/verify a label for data declaration
//--------------------------------------------------------
CLabel* CEngine::DataLabel(STR Name, CType* pType, CClass* pClass)
{
	CLabel* pLabel;
	CLabel* pBaseLab;
	STR name2=Name;
	STR name0;

	pLabel=g_Symbols.FindLabel(Name,2);						// see if label exists (scope already provided, don't check class)

	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_CmdFlags&CF_VAR1)||((m_CmdFlags&CF_VAR)&&((m_CmdFlags&CF_CTE1)==0))))			// are we in VAR ?
	{
		if(g_Symbols.Pass<2)								// pass 1
		{
			if(pLabel)										// label aready exists
				g_Log.Error("Label declared twice, ignored",ERR_WARNING,1);

			if(g_Symbols.pCurClass)							// we are in a class definition
			{
				if(pClass==NULL) pClass=g_Symbols.pCurClass;
				if(g_Symbols.pCurProc==NULL)				// member variable
				{
					name0=GrabLabel(&name2);				// isolate name
					pBaseLab=g_Symbols.FindMember(name0,g_Symbols.pCurClass->m_Name,NULL,LF_PUBLIC|LF_PROTECTED|LF_PRIVATE);	// see if exists in base class
					if(name0) free(name0);
					if(pBaseLab&&(pBaseLab->m_Flags&LF_FINAL))
						g_Log.Error("Label is FINAL in baseclass",ERR_WARNING,1);
					pLabel=new CLabel(Name,g_Symbols.pCurClass->m_Size,NULL,pType,pClass);	// create a new label with current offset in v-table
					g_Symbols.pCurClass->m_pMembers=CChain::Add(pLabel,g_Symbols.pCurClass->m_pMembers,1);	// add as a new member
					pLabel->m_Flags|=LF_MEMBER;				// set class member flag
					if(m_CmdFlags&(CF_FINAL|CF_FINAL1)) pLabel->m_Flags|=LF_FINAL;		// set object-oriented flags
					if(m_CmdFlags&CF_PUBLIC1) pLabel->m_Flags|=LF_PUBLIC;	// set object-oriented flags (if any)
					else if(m_CmdFlags&CF_PROTECTED1) pLabel->m_Flags|=LF_PROTECTED;
					else if(m_CmdFlags&CF_PRIVATE1) pLabel->m_Flags|=LF_PRIVATE;
					else if(m_CmdFlags&CF_PUBLIC) pLabel->m_Flags|=LF_PUBLIC;	// set object-oriented flags (if any)
					else if(m_CmdFlags&CF_PROTECTED) pLabel->m_Flags|=LF_PROTECTED;
					else if(m_CmdFlags&CF_PRIVATE) pLabel->m_Flags|=LF_PRIVATE;	
					else pLabel->m_Flags|=LF_PROTECTED;		// protected by default
					if(m_CmdFlags&(CF_STATIC|CF_STATIC1))
					{
						pLabel->m_Flags|=LF_STATIC;	// mark static class member
						pLabel->m_Value=g_Symbols.pCurSeg->m_pDataseg->m_PC;	// substitute static address
					}
				} // member
				else										// local to a proc
				{
					if(g_Symbols.pCurProc->m_Flags&LF_STACKVAR)	// proc uses stacked variables
					{
						pLabel=new CLabel(Name,-g_Symbols.pCurProc->m_Size,NULL,pType,pClass);	// create a new label with negative offset on stack 
						pLabel->m_Flags|=LF_STACKVAR;		// set stack flag for this variable
						if((m_CmdFlags&CF_LOCAL1)||(m_CmdFlags&CF_GLOBAL1))
						{
							g_Log.Error("Stacked variables cannot be GLOBAL or LOCAL",ERR_ENDLINE,1);
						}
					}
					else									// proc uses object data space
					{
						pLabel=new CLabel(Name,g_Symbols.pCurClass->m_Size,g_Symbols.pCurSeg->m_pDataseg,pType,pClass);	// create a new label inside class data space
						pLabel->m_Flags|=LF_MEMBER;			// set member flag
					}
				}
			} // class definition
			else if(g_Symbols.pCurProc)						// local to a proc
			{
				if(g_Symbols.pCurProc->m_Flags&LF_STACKVAR)	// proc uses stacked variables
				{
					pLabel=new CLabel(Name,-g_Symbols.pCurProc->m_Size,NULL,pType,pClass);	// create local label with negative offset on stack (encoded as immediate value)
					pLabel->m_Flags|=LF_STACKVAR;			// set stack flag for this variable
					if((m_CmdFlags&CF_LOCAL1)||(m_CmdFlags&CF_GLOBAL1))
					{
						g_Log.Error("Stacked variables cannot be GLOBAL or LOCAL",ERR_ENDLINE,1);
					}
				}
				else
					pLabel=new CLabel(Name,g_Symbols.pCurSeg->m_pDataseg->m_PC,g_Symbols.pCurSeg->m_pDataseg,pType,pClass);	// create local label with current offset in segment
			}
			else											// global label
			{
				pLabel=new CLabel(Name,g_Symbols.pCurSeg->m_pDataseg->m_PC,g_Symbols.pCurSeg->m_pDataseg,pType,pClass);	// create global label with current offset in segment
			}
			g_Symbols.Labels.insert(Name,(PTR)pLabel);		// register it

			if(m_CmdFlags&CF_LOCAL1) pLabel->m_Flags|=LF_LOCAL;	// set scope flag
			else if((m_CmdFlags&CF_LOCAL)&&(!(m_CmdFlags&CF_GLOBAL1))) pLabel->m_Flags|=LF_LOCAL;
			if((m_CmdFlags&CF_CONST1)||((m_CmdFlags&CF_CONST)&&!(m_CmdFlags&CF_MUTABLE1)))
				pLabel->m_Flags|=LF_CONST;					// set read-only flag
		} // pass 1
		else												// pass 2
		{
			if(!pLabel)										// label not found
			{
				g_Log.Error("Data label not found on pass 2",ERR_WARNING,2);
				return NULL;
			}
			if(g_Symbols.pCurClass)							// we are in a class definition  TODO: stacked variables
			{
				if(pLabel->m_Value!=g_Symbols.pCurClass->m_Size)		// value doesn't match pass 1
					g_Log.Error("Data label has different value on pass 2",ERR_WARNING,2);
			}
			else											// not in a class
			{
				if(pLabel->m_Value!=g_Symbols.pCurSeg->m_pDataseg->m_PC)		// value doesn't match pass 1
					g_Log.Error("Data label has different value on pass 2",ERR_WARNING,2);
			}
		}
		return pLabel;
	}
	else return CodeLabel(Name,pType,pClass);				// not in VAR, use current code segment
}

//--------------------------------------------------------
// Handle object declaration
//--------------------------------------------------------
int CEngine::DeclareObject(STR label, CClass* pClass,STR* pLine)
{
	CLabel* pLabel;
	STR s1;
	int size;

	if(g_Symbols.pCurTypedef||m_pLabel)						// inside typedef or structure/union
	{
		if((**pLine=='*')||(g_Symbols.pCurTypedef==NULL))	// pointer to object or not a typdef
		{
			return DeclareData(label,"CLASS",(PTR)pClass,pLine);
		}
		g_Log.Error("No object allowed within TYPEDEF",ERR_ENDLINE,1);
		return 1;
	}
	if((g_Symbols.pCurProc)&&(g_Symbols.pCurProc->m_Flags&LF_ABSTRACT))
	{
		g_Log.Error("No object allowed within an ABSTRACT proc",ERR_ENDLINE,1);
		return 1;
	}
	if((g_Symbols.pCurClass)&&(g_Symbols.pCurClass->m_Flags&LF_INTERFACE)&&(m_CmdFlags&(CF_VAR|CF_VAR1)))
	{
		g_Log.Error("No variables allowed within an INTERFACE",ERR_ENDLINE,1);
		return 1;
	}
	if(pClass->m_Flags&LF_ABSTRACT)							// abstract class
	{
		g_Log.Error("Cannot create an object of an ABSTRACT class",ERR_ENDLINE,1);
		return 1;
	}

	if((label==NULL)||(*label==0))							// no label provided
	{
		g_Log.Error("Cannot create an object (pointer) without a label",ERR_ENDLINE,1);
		return 1;
	}

	if((g_Symbols.pCurClass)&&(pClass->m_Flags&LF_FORWARD)&&(**pLine!='*'))	// object of forwarded class inside another class
	{
		g_Log.Error("Cannot create an object of a FORWARD class",ERR_ENDLINE,1);
		return 1;
	}
	
	if((m_CmdFlags&CF_LOCAL1)||((m_CmdFlags&CF_LOCAL)&&!(m_CmdFlags&CF_GLOBAL1)))
		s1=g_Symbols.ScopeLabel(label,0x0D);			// generate local name without proc name
	else if((m_CmdFlags&CF_GLOBAL1)||((m_CmdFlags&CF_GLOBAL)&&!(m_CmdFlags&CF_LOCAL1)))
		s1=g_Symbols.ScopeLabel(label,0x15);			// generate global name without proc name
	else
		s1=g_Symbols.ScopeLabel(label);					// generate decorated name
	pLabel=DataLabel(s1,NULL,pClass);					// check/create it
	free(s1);
	if(pLabel==NULL) return 1;							// error in data declaration

	if((**pLine=='[')||((**pLine=='*')&&((*pLine)[1]=='[')))	// array declaration ( classname*[] is an array of pointers)
	{
		DeclareArray(pLabel,pLine);	// arrays of objects
	}
	else												// non-array data
	{
		if(**pLine=='*')								// pointer 
		{
			pLabel->m_Flags|=LF_PTR;					// set pointer flag
			pLabel->m_Size=2;							// data word
			(*pLine)++;									// skip the * sign
			SkipSeps(pLine," \t");						// skip whitespaces
			while(**pLine)								// use up all initialization
			{
				size=InitData(NULL,2,pLine,0,1,pClass);	// init one (no type,grain=2,inarray=0,isptr=1)
				if(**pLine==',') (*pLine)++;			// skip comma, if any
				else break;
			}
		}
		else											// object
		{
			if(g_Symbols.Pass<2)						// pass 1 only
			{
				if(g_Symbols.pCurClass)					// we're in a class
					g_Symbols.pCurClass->m_Objects.Add(pLabel,-1);	// add it to list of object in class
				else if((g_Symbols.pCurSeg)&&(g_Symbols.pCurSeg->m_Flags&SF_LOCAL))	// local segment
					g_Symbols.pCurSeg->m_Objects.Add(pLabel,-1);	// add it to list of object in segment
				else
					g_Symbols.pPSEG->m_Objects.Add(pLabel,-1);	// add it to list of object in $PSEG segment
			}
			pLabel->m_Size=pClass->m_Size;				// data size is specified in class declaration
			InitObject(pClass,pLine,pLabel);			// init at least one object (inarray=0)
		}
	}

	return 0;
}

//--------------------------------------------------------
// Handle object initialization
//
// Find a matching PARAMS list in CTOR, issue initialisation data
// Syntax: value,value,{element,element,element},value,value
// Return: size of init data
//--------------------------------------------------------
int CEngine::InitObject(CClass* pClass, STR* pLine, CLabel* pLabel, int arraysize)		
{
	CLabel* pLab;
	CLabel* pParlist=NULL;
	CLabel* pNbpar=NULL;
	CChain* pChain, *pList;
	CProc* pConstr;
	CValue val,val2;
	char quote[]=".";
	char* old;
	STR s;
	int Dseg,indata=0,i,size,inclass,ok=0,inarray=0,nbpar,parlist,inisize=0;

	// Reserve space for object data

	if((g_Symbols.pCurSeg->m_pDataseg)&&((m_CmdFlags&CF_VAR1)||((m_CmdFlags&CF_VAR)&&((m_CmdFlags&CF_CTE1)==0))))			// are we in VAR ?
	{
		Dseg=g_Symbols.pCurSeg->m_pDataseg->m_Number;		// data segment to use
		indata=1;											// flag to remember it
	}
	else
		Dseg=g_Symbols.pCurSeg->m_Number;					// otherwise, use current code segment

	inclass = (indata&&g_Symbols.pCurClass&&((m_CmdFlags&(CF_STATIC|CF_STATIC1))==0));	// in case we're inside a class

	g_Output.CheckPC(Dseg);									// in case we just changed segment or VAR state

	if(arraysize<0) arraysize=pClass->m_Size;				// if not an array, get size of 1 object

	SkipSeps(pLine," \t\n");								// skip whitespaces
	if(g_Symbols.Pass<2)									// first pass
	{
		if(inclass)											// inside class data declaration
			g_Symbols.pCurClass->m_Size+=arraysize;			// reserve space inside class
		else if(!indata)
			g_Symbols.pCurSeg->m_PC+=arraysize;				// update PC in code segment
		else
			g_Symbols.pCurSeg->m_pDataseg->m_PC+=arraysize;	// ditto in data segment
	}
	else													// second pass
	{
		if(inclass)											// inside class data declaration
			g_Symbols.pCurClass->m_Size+=arraysize;			// reserve space inside class
		else
		{
			for(i=0;i<arraysize;i+=2)
				g_Output.EncodeWord(0,indata);				// issue zeros (constructor will init)
		}
	}

	// Find constructor param list matching declaration data

	if((pClass->m_pMemberProcs==NULL) || !(pConstr=(CProc*)pClass->m_pMemberProcs->Find("CTOR")))	// find constructor
	{
		return 0;											// no constructor = no init data	
	}

	old=*pLine;												// remember this point in declaration
	for(pList=pConstr->m_pParams,size=0,parlist=1;pList;pList=pList->m_pChain,parlist++)	// check parallel chains corresponding to individual PARAMS statements
	{
		pChain=pList->m_pNext;								// pointer to a PARAMS list
		
		if((pChain)&&(strncmp(pChain->m_pLabel->m_Name,"PARLIST:",8)==0))	// parameter list number requested
		{
			pParlist=pChain->m_pLabel;						// remember label
			pChain=pChain->m_pNext;							// skip this parameter
		}
		if((pChain)&&(strncmp(pChain->m_pLabel->m_Name,"NBPAR:",6)==0))	// parameter count requested
		{	
			pNbpar=pChain->m_pLabel;						// remember label
			pChain=pChain->m_pNext;							// skip this parameter
		}
		if(!pChain)											// empty PARAMS list
		{
			if((**pLine!=0)&&(!strchr(" }\t\n;",**pLine))) continue;	// initialization provided: try next chain
			ok=1;											// no intialization: it's a match
			break;											// stop looking
		}

		size=0;												// reset current size
		while((**pLine)&&(!strchr("};\n\r",**pLine)))		// check if param list matches declaration line
		{
			pLab=pChain->m_pLabel;							// get parameter
			if(!pLab) break;								// should never happen
			
			if((**pLine=='"')||(**pLine=='\'')||(**pLine=='`'))	// quoted string
			{
				s=GrabString(pLine);						// skip it
				size+=strlen(s);							// to get its size
				if(size>pLab->m_Size) break;				// too big for variable
			}
			else if(**pLine=='{')							// multi-words arguments in { , , } lists
			{
				inarray++;
			}
			else if(**pLine=='}')							// end sublist
			{
				if(inarray)	inarray--;						// array parameter: end of array init list
				else break;									// array of objects: end on init list for one object
			}
			else if(pLab->m_Size==1)						// byte
			{
				val=EvalExpression(pLine,2,2);				// grab byte
				if(val.Flags&VF_REF) break;					// can't use a ref for init
				else if((val.Value<=-128)&&(val.Value>=255))	// check if too big for a byte
						break;								// ok
				size+=1;
				if(size>pLab->m_Size) break;				// too big for variable
			}
			else											// must be word	
			{
				val=EvalExpression(pLine,4,4);				// grab word
				if(val.Flags&VF_REF) break;					// can't use a ref for init
				size+=2;
				if(size>pLab->m_Size) break;				// too big for variable
			}

			if(**pLine==',')								// next init value
			{
				(*pLine)++;									// skip comma
				if(inarray) continue;						// stay on same variable
				size=0;										// reset size for next param
				pChain=pChain->m_pNext;						// get next param
				if(!pChain) break;							// no more
			}
			else											// no more initialization											
			{
				if(pChain->m_pNext&&(pChain->m_pNext->m_Option==0)) break;	// more params to come: error 
				ok=1;										// param list used up
				break;										// we are done
			}
		} //**pLine

		if(ok) break;										// a match was found, we're done
		(*pLine)=old;										// reset *pLine and try next chain
	} // pList
	
	(*pLine)=old;											// reset *pLine 
	if(!ok)													// no match found
	{
		parlist=0;											// 0 means "no matching list found"
		if((**pLine)&&(!strchr("};\n\r",**pLine)))			// are there init data ?
		{													// yea: announce error, skip the while loop below
			g_Log.Error("Initialization list does not match any PARAMS list in CTOR",ERR_ENDLINE,1);
		}
	}

	// Param list found. Encode intialisation data based on param types
		
	if(pList) pChain=pList->m_pNext;						// use matching PARAMS chain
	nbpar=0;												// reset number of parameters
	while((**pLine)&&(!strchr("};\n\r",**pLine)))			// process declaration line (stop if comment)
	{
		pLab=pChain->m_pLabel;								// get parameter
		if(strncmp(pLab->m_Name,"PARLIST",7)==0)
		{
			pChain=pChain->m_pNext;							// get next param
			if(!pChain) break;								// no more
			continue;
		}
		if(strncmp(pLab->m_Name,"NBPAR",5)==0)
		{
			pChain=pChain->m_pNext;							// get next param
			if(!pChain) break;								// no more
			continue;
		}

		nbpar++;											// count initialized parameters

		val2.Value=pLab->m_Value;							// get value 
		if(pLab->m_Flags&&(LF_MEMBER||LF_STACKVAR))			// stacked variables or class members (including proc vars)
			val2.Flags|=(SN_NONE&VF_SEGMASK);				// set "no segment" flag
		else if(pLab->m_pSegment)							// unless it's an EQU label
		{
			val2.Flags=(pLab->m_pSegment->m_Number&VF_SEGMASK);	// set segment number
			if((pLab->m_pSegment->m_Number!=SN_AORG)&&(pLab->m_pSegment->m_Number!=SN_NONE))
				val2.Flags|=VF_RELOC;						// add reloc flag unless it's AORG or EQUate
		}
		else val2.Flags|=(SN_NONE&VF_SEGMASK);				// otherwise set "no segment" flag

		if(pLab->m_Flags&(LF_REF|LF_SREF))
			val2.Flags|=VF_REF;								// add REF flag

		g_Output.EncodeWord(val2.Value&0xFFFF,indata,val2.Flags&VF_SEGMASK);	// encode label address	
		g_Output.EncodeWord(pLab->m_Size,indata);			// encode param size
		inisize+=4;											// count 2 words

		pLabel->m_Flags|=LF_INITCTOR;						// flag for object list at end of segment
			
		if((**pLine=='"')||(**pLine=='\'')||(**pLine=='`'))	// quoted string
		{
			quote[0]=**pLine;								// remember delimiter			
			(*pLine)++;										// skip it
			for(i=0;i<pLab->m_Size;i++,(*pLine)++)
			{
				if(**pLine==quote[0])						// end of quoted string
				{
					for(;i<pLab->m_Size;i++)				// but not end of parameter string
					{
						g_Output.EncodeByte(0,indata);		// pad with zeros
					}
				}
				else if(quote[0]!='`')
					g_Output.EncodeByte(**pLine,indata);	// init char
				else									
					g_Output.EncodeByte((**pLine)+0x60,indata);	// add basic bias
				inisize++;									// count byte
			}
			if(**pLine!=quote[0])							// should never happen
			{
				g_Log.Error("Initialisation string too long. Truncated",ERR_WARNING,1);		
				FindSeps(pLine,quote);
			}
			(*pLine)++;										// skip final delimiter
		}
		else if(**pLine=='{')								// multi-words arguments in { , , } lists
		{
			inarray=1;
		}
		else if(**pLine=='}')								// end sublist
		{
			if(inarray)	inarray=0;							// array parameter: end of array init list
			else break;										// array of objects: end on init list for one object
		}
		else if(pLab->m_Size==1)							// byte
		{
			val=EvalExpression(pLine,2,2);					// grab byte
			if(val.Flags&VF_REF)	
				g_Symbols.FixRef();							// in case it's a REF
			g_Output.EncodeByte(val.Value&0xFF,indata,val.Flags&VF_SEGMASK);	// encode byte
			inisize++;										// count byte
		}
		else												// must be word
		{
			val=EvalExpression(pLine,4,4);					// grab word
			if(val.Flags&VF_REF)	
				g_Symbols.FixRef();							// in case it's a REF
			g_Output.EncodeWord(val.Value&0xFFFF,indata,val.Flags&VF_SEGMASK);	// encode word
			inisize+=2;										// count word
		}

		if(**pLine==',')									// next init value
		{
			(*pLine)++;										// skip comma
			if(inarray) continue;							// stay on same variable
			pChain=pChain->m_pNext;							// get next param
			if(!pChain) break;								// no more
		}
		else break;											// no more initialization											
	} //**pLine

	if(pParlist)											// PARLIST encountered
	{
		if(pParlist->m_Flags&LF_STACKVAR)
			g_Log.Error("PARLIST cannot be a stacked variable",ERR_MISCODE,1);

		if((pParlist->m_Flags&&LF_MEMBER==0)&&pParlist->m_pSegment)			// if not a class member
			g_Output.EncodeWord(pParlist->m_Value&0xFFFF,indata,pParlist->m_pSegment->m_Number);	// encode label address	
		else
			g_Output.EncodeWord(pParlist->m_Value&0xFFFF,indata);	// encode label offset
		g_Output.EncodeWord(2,indata);						// encode param size (always 2)
		g_Output.EncodeWord(parlist,indata);				// encode value
		inisize+=6;											// count 3 words
	}
	if(pNbpar)												// NBPAR encountered
	{
		if(pNbpar->m_Flags&LF_STACKVAR)
			g_Log.Error("NBPAR cannot be a stacked variable",ERR_MISCODE,1);

		if((pNbpar->m_Flags&&LF_MEMBER==0)&&pNbpar->m_pSegment)			// it not a class member
			g_Output.EncodeWord(pNbpar->m_Value&0xFFFF,indata,pNbpar->m_pSegment->m_Number);	// encode label address
		else
			g_Output.EncodeWord(pNbpar->m_Value&0xFFFF,indata);		// encode label offset
		g_Output.EncodeWord(2,indata);						// encode param size (always 2)
		g_Output.EncodeWord(nbpar,indata);					// encode value
		inisize+=6;											// count 3 words
	}

	g_Output.EncodeWord(0,indata);							// endmark
	inisize+=2;												// count it

	return inisize;
}

//--------------------------------------------------------
// Create new object dynamically		NEW
//
// Syntax:	NEW ptr,class(init_list)
//--------------------------------------------------------
int CEngine::NewObject(STR label, STR cmd, STR* pLine)
{
	STR ptr;
	STR classname;
	STR s;
	CLabel* pLabel;
	CClass* pClass=NULL;
	CProc* pConstr;
	CAVLnode* pNode;

	ptr=GrabLabel(pLine);
	if(!ptr)
	{
		g_Log.Error("Expected syntax: NEW ptr,classname",ERR_ENDLINE,1);
		return 1;
	}
	if(**pLine!=',')
	{
		g_Log.Error("Expected syntax: NEW ptr,classname",ERR_ENDLINE,1);
		return 1;
	}
	(*pLine)++;
	classname=GrabLabel(pLine);
	if(!classname)
	{
		g_Log.Error("Expected syntax: NEW ptr,classname",ERR_ENDLINE,1);
		return 1;
	}
		
	pLabel=g_Symbols.FindLabel(ptr,1);						// make sure ptr exists
	if((!pLabel)&&(g_Symbols.Pass>1))						// label not found on pass 2
	{
		g_Log.Error("Label not found for NEW",ERR_ENDLINE,1);
		return 1;
	}

	pNode=g_Symbols.Classes.find(classname);				// see if class exists 
	if(pNode)											
	{
		pClass=(CClass*)pNode->payload;						// global class exists
	}
	else													// see if local class exists												
	{
		classname=_strcata(classname,"#",1);
		classname=_strcata(classname,g_Symbols.pCurSeg->m_Name,1);
		pNode=g_Symbols.Classes.find(classname);			// see if class exists 
		if(pNode)										
		{
			pClass=(CClass*)pNode->payload;					// local class exists
		}
		else												// now that's bad
		{
			g_Log.Error("Class not found for NEW",ERR_ENDLINE,1);
			return 1;
		}
	}

	pConstr=(CProc*)CChain::Find("CTOR",pClass->m_pMemberProcs);		// find constructor (if any)
				
	m_NewDel.Reset(3);										// empty special macro
	s=_strdup(" BLWP @OONEW\n CTE DATA ");					
	s=_strcata(s,ptr,1);								
	s=_strcata(s,"\n CTE DATA $INICLASS:",1);										
	s=_strcata(s,pClass->m_Name,1);							// coin $INICLASS:classname
	m_NewDel.AppendLine(s);
	free(s);

	if(pConstr)												// constructor exists, add code to call it
	{													
		m_NewDel.AppendLine(" PASSPARAMS\n BL @OONEW2");
		ParseParams(pLine,pConstr);							// parse constructor arguments (if any)					
	}
	else
		m_NewDel.AppendLine(" MOV 11,14\n RTWP");			

	if(m_NewDel.Invoke(NULL,*pLine)>0)						// invoke macro
	{														// an error occured
		g_Log.Error("NEW macro invocation error",ERR_ENDLINE,1);
		return 1;
	}
	return Parse(&m_NewDel,NULL);							// recursive call to process the (undeclared) macro body
}

//--------------------------------------------------------
// Delete object dynamically			DELETE
//
// Syntax:	DELETE	ptr
//--------------------------------------------------------
int CEngine::DeleteObject(STR label, STR cmd, STR* pLine)
{
	STR ptr;
	STR	s;
	STR classname=NULL;
	CLabel* pLabel;

	ptr=GrabLabel(pLine);									// grab ptr name
	if(!ptr)
	{
		g_Log.Error("Expected syntax: DELETE ptr",ERR_ENDLINE,1);
		return 1;
	}
	pLabel=g_Symbols.FindLabel(ptr,1);						// make sure ptr exists
	if(!pLabel)												// label not found on pass 2
	{
		g_Log.Error("Pointer not found for DELETE",ERR_ENDLINE,1);
		return 1;
	}
	else if(!(pLabel->m_Flags&LF_PTR)||!(pLabel->m_pClass))
	{
		g_Log.Error("Label should be a pointer to an object",ERR_ENDLINE,1);
		return 1;
	}
	else
		classname=pLabel->m_pClass->m_Name;

	s=" BLWP @OODEL\n CTE DATA ";							// BLWP @OODEL
	s=_strcata(s,ptr);										// DATA PTR,VINIT
	s=_strcata(s,",$INICLASS:",1);										
	s=_strcata(s,classname,1);								// coin $INICLASS:classname							

	m_NewDel.Reset(3);
	m_NewDel.AppendLine(s);

	if(m_NewDel.Invoke(NULL,*pLine)>0)						// invoke macro
	{														// an error occured
		g_Log.Error("DELETE macro invocation error",ERR_ENDLINE,1);
		return 1;
	}
	return Parse(&m_NewDel,NULL);							// recursive call to process the (undeclared) macro body
}

//--------------------------------------------------------
// Access member variables	MOVE 
//
// MOVE	@source,@dest								source and dest can be: @label, @label(Rx), Rx, *Rx, *Rx+
// MOVE(datatype/class) @source,@dest				type cast
// MOVE immediate,@dest								immediate value, including EQU labels
// MOVE "text",@dest								immediate text
// MOVE *pointer,*pointer->member					indirect
// MOVE @source,*Rx									assume Rx points at same type as pointer
// MOVE(datatype/class) *Rx,*Ry						mandatory cast
// MOVE *Rx:class,*Ry:class							alternative to the above, for object ptrs only
// MOVE *pointer:class->member,*Rx:class->member	pointer cast (assume Rx same class as pointer)
//  
//--------------------------------------------------------
int CEngine::Move(STR label, STR cmd, STR* pLine)
{
	m_NewDel.Reset(3);
	m_ImmedData.Reset(3);
	return GenerateMove(0,pLine,&m_NewDel,NULL,0);
}

//--------------------------------------------------------
// Generate macro code to copy large variables and to access member variable or parameters
//
// command: 0=MOVE, 1=PASSPARAMS 2=GETRETVAL 3=PUTRETVAL
// pLabel: proc parameter (null for MOVE)
// stacksize: needed to access stacked parameters
//--------------------------------------------------------
int CEngine::GenerateMove(int command, STR* pLine, CMacro* pMacro, CLabel* pLabel, int stacksize, int* pFlags, int* pImmed)
{
	int immed,res,i;
	int	type1,type2;	// 0: @xxxx, 1:Rx 2:*Rx, 3:*Rx+, 4:@xxxx(Rx) 5:immediate 6:"text" 7:@object.member 8:*pointer->member 9:*Rx->class:member 10: *pointer
	int size,size1,size2,offset,grain,wr1,wr2;
	int castedsize=-1;
	int saveR1=0,saveR2=0,ok=0,indir1=0,indir2=0;
	int whole1=0,whole2=0,flags=0,elem1,elem2;
	STR s=NULL;
	STR pt;
	STR opcode=NULL;
	STR object1=NULL;
	STR member1=NULL;
	STR pointer1=NULL;
	STR var1=NULL;
	STR reg1=NULL;
	STR class1=NULL;
	STR object2=NULL;
	STR member2=NULL;
	STR pointer2=NULL;
	STR class2=NULL;
	STR var2=NULL;
	STR reg2=NULL;
	STR indexreg=NULL;
	STR tempR1=NULL;
	STR tempR2=NULL;
	STR cast=NULL;
	STR defR1="1";
	STR defR2="2";
	char* buf="123456";
	char* delimiter="'";
	STR valid = "ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";				// valid label first characters
	CLabel* pLab1=NULL;
	CLabel* pLab2=NULL;
	CLabel* pLab;
	CValue val;
	CClass* pClass;
	CType* pType;
	CAVLnode* pNode;

	grain=2;												// by default wordwise

	if(pImmed)												// if called from PASSPARAM
		immed=*pImmed;										// keep current offset in IMMEDATA
	else
		immed=0;

	if(command==2)											// called from GETRETVAL								
	{
		pLab1=pLabel;										// source label passed by caller
		size1=pLab1->m_Size;								// get source size
		if(size1==0) size1=99999;							// variable size
		var1=_strdup(pLabel->m_Name);						// source = variable name
		type1=0;											// always @variable format 
	}
	else if((command==1)||(command==3))						// called from PASSPARAMS or PUTRETVAL
	{
		type2=0;											// param always accessed with @variable syntax
		pLab2=pLabel;										// destination label passed by caller
		size2=pLabel->m_Size;								// get destination size
		if(size2==0) size2=99999;							// variable size
		var2=_strdup(pLabel->m_Name);						// destination = variable name
	}
	else if((command==0)&&(**pLine=='('))					// MOVE (cast) syntax
	{
		(*pLine)++;											// skip the ( sign
		pt=*pLine;											// remember this point
		if(strchr(valid,**pLine))							// valid label
		{
			cast=GrabLabel(pLine);							// grab type name
			if(pNode=g_Symbols.Types.find(cast))			// find type
			{
				pType=(CType*)pNode->payload;
				castedsize=pType->m_Size;					// and type size
			}
			else if(pNode=g_Symbols.Classes.find(cast))		// if not type, try class
			{
				pClass=(CClass*)pNode->payload;
				castedsize=pClass->m_Size;
			}
			else											// otherwise, size passed as a numberic expression starting with a label
			{
				*pLine=pt;									// back to start of cast
				val=EvalExpression(pLine,4);				// grab numeric value
				castedsize=val.Value;						// save it (0=always ok)
			}
		}
		else if(**pLine==')')								// empty cast ()
			castedsize=0;									// default
		else												// numeric expression, not starting with a label
		{
			val=EvalExpression(pLine,4);					// grab numeric value
			castedsize=val.Value;							// save it (0=always ok)
		}
		if(**pLine==')')									// endmark
			(*pLine)++;										// skip the ) sign
		else
			g_Log.Error("Parentheses ) not closed",ERR_BENIGN,1);
		SkipSeps(pLine," \t");								// skip to arguments
	}

	if(command!=0)											// not called from MOVE: a label was passed
	{
		if(pLabel->m_Flags&LF_STACKVAR)						// if passed label is a stack variable
		{
			_itoa(stacksize,buf,10);						// future stack increment (proc is not called yet/anymore)
			if(command==2)									// GETRETVAL
			{
				var1=_strcata(var1,"+",1);
				var1=_strcata(var1,buf,1);					// change name into name+offset
			}
			else											// PUTRETVAL and PASSPARAM
			{
				var2=_strcata(var2,"+",1);
				var2=_strcata(var2,buf,1);					// change name into name+offset
			}
			pLab=g_Symbols.FindLabel("_STACK_R");			// prepare indexing registers  
			if(pLab==NULL)									// stack register specified ?										
				i=10;										// no: use R10 by default
			else
				i=pLab->m_Value&0x0F;						// yes: use specified register
			if(i==0) i=10;									// can't index with R0, use R10
			_itoa(i,buf,10);
			indexreg=_strcata("(",buf);
			indexreg=_strcata(indexreg,")",1);				// coin (Rx) string for stacked variables
		}
		else if(pLabel->m_Flags&LF_MEMBER)					// if passed label is a member variable (of this object)
		{
			pLab=g_Symbols.FindLabel("_THIS_R");			// see if label exists
			if(pLab==NULL)										
				i=9;										// no: use R9 by default
			else
				i=pLab->m_Value&0x0F;						// yes: use specified register
			if(i==0) i=9;									// can't index with R0, use R9
			_itoa(i,buf,10);
			indexreg=_strcata("(",buf);
			indexreg=_strcata(indexreg,")",1);				// coin (Rx) string for member variables
		}

		if(pLabel->m_Value&0x01) grain=1;					// variable is byte-aligned, must use MOVB
	}

	while(1)												// to handle errors
	{
		// Parse source argument

		if(command!=2)										// not GETRETVAL: source must be parsed
		{
			for(indir1=0;(**pLine=='*')&&((*pLine)[1]=='*');indir1++)	// process multiple indirections (***label or **@label)
				(*pLine)++;									// skip one * sign
			if(**pLine=='@')								// @variable+offset(Rx) or @object.member  or @immediate(Rx) NB @array[i][j] and @struct.mb are handled by ResolveName() ?
			{
				type1=0;									// assume no index for now
				(*pLine)++;									// skip the @ sign
				pt=*pLine;									// remeber this point
				if(strchr(valid,**pLine)==NULL)				// @immediate
				{
					EvalExpression(pLine,4);				// skip the immediate value
					var1=_strclip(pt,*pLine);				// grab immediate value
					size1=2;								// assume word pointer
					if(**pLine=='(')						// @immediate(Rx)
					{
						pt=*pLine;							// remember this point
						FindSeps(pLine,")");				// find the )
						(*pLine)++;							// skip it
						reg1=_strclip(pt,*pLine);			// grab (Rx)
						type1=4;
					}
				} // @immediate
				else										// @label
				{
					type1=0;						
					s=GrabLabel(pLine);
					pLab1=g_Symbols.FindLabel(s,1);			// find variable (add scope)
					if(s) free(s);
					s=NULL;
					if(pLab1==NULL)
					{
						g_Log.Error("Label not found in MOVE source argument",ERR_ENDLINE,1);
						if(s) free(s);
						break;
					}
					*pLine=pt;								// back to after the @ sign
					val=EvalExpression(pLine,4);			// grab any math applied onto label, array notation, structure member, etc.
					var1=_strclip(pt,*pLine);				// save for later

					if((val.pLabel&&val.pLabel->m_Flags&LF_OBJECT)||((pLab1->m_Flags&LF_OBJECT)&&(val.pLabel==pLab1)))	// label is entire object, not a member
					{
						pLab1=val.pLabel;					// important if it's a structure member
						size1=pLab1->m_Size;				// will copy entire object data space, including v-table
						if(val.Flags&VF_ELEMENT) whole1=2;	// array element
						else whole1=1;						// single object or entire array
					}
					else									// regular assembly syntax: @variable+offset(Rx) or object member @object.member
					{
						if(val.pLabel)
						{
							pLab1=val.pLabel;				// important if it's a structure member or an array element
							if((val.Flags&VF_ELEMENT)&&(pLab1->m_pType))	// array element
								size1=pLab1->m_pType->m_Size;	// element size
							else
								size1=pLab1->m_Size;		// total size
							if((pLab1->m_pType)&&(pLab1->m_pType->m_Align==1))	grain=1;	// byte-aligned, use MOVB
						}
						if(**pLine=='(')					// @variable(Rx)
						{
							pt=*pLine;						// remeber this point
							FindSeps(pLine,")");			// find the )
							(*pLine)++;						// skip it
							reg1=_strclip(pt,*pLine);		// grab (Rx)
							type1=4;
						}
						else
							SkipSeps(pLine," \t");
					}
				} // @label
			} // @something
			else if(**pLine=='*')							// *Rx or *Rx+ or *pointer->member or *Rx->class:member  
			{
				(*pLine)++;									// skip the * sign
				if(**pLine=='@')							// *@struct.memberptr or *@object.memberptr
				{
					(*pLine)++;								// skip the @ sign
					pt=*pLine;								// remember this point
					i=-1;									// flag for later
					FindSeps(pLine,":-+ ,\t\n");
					pointer1=_strclip(pt,*pLine);			// grab pointer or register name
				}
				else
				{
					pt=*pLine;								// remember this point
					FindSeps(pLine,":-+ ,\t\n");
					pointer1=_strclip(pt,*pLine);			// grab pointer or register name
					if(pointer1[0]=='R')
						i=sscanf(pointer1,"R%d",&wr1);		// grab register number
					else
						i=sscanf(pointer1,"%d",&wr1);		// grab register number (no prefix)
				}
				if((i==1)&&(wr1>=0)&&(wr1<=15))				// valid register
				{
					if(**pLine==':')						// *Rx:type or *Rx:class
					{
						type1=9;
						pt=*pLine;
						val=EvalExpression(pLine);			// grab any math applied onto label, array notation, structure member, etc.
						var1=_strclip(pt,*pLine);			// grab :type->member and possible math/array
						if(val.pLabel)
						{
							pLab1=val.pLabel;
							size1=pLab1->m_Size;			// get size of variable
							if(pLab1->m_Value&0x01) grain=1;	// byte-aligned, use MOVB
						}
						else size1=2;						// assume numeric data word
					}
					else									// *Rx or *Rx+
					{
						reg1=pointer1;						// grab register
						pointer1=NULL;
						if(**pLine=='+')					// *Rx+
						{
							type1=3;
							(*pLine)++;						// skip the + sign
							size1=99999;					// unlimited size
						}
						else								// *Rx
						{
							type1=2;
							size1=2;						// can only transfer 1 word
						}
					}
				} // *R
				else										// invalid register name: must be *pointer->member
				{
					type1=8;
					*pLine=pt;								// back to after the * sign (or *@)
					val=EvalExpression(pLine,4);			// grab any math applied onto label, array notation, structure member, etc.
					if(val.pLabel)
					{
						pLab1=val.pLabel;					// important if it's a structure member or an array element
						if((val.Flags&VF_ELEMENT)&&(pLab1->m_pType))	// array element
							size1=pLab1->m_pType->m_Size;	// element size
						else
							size1=pLab1->m_Size;			// total size
						if((pLab1->m_pType)&&(pLab1->m_pType->m_Align==1))	grain=1;	// byte-aligned, use MOVB
					}
					if(val.Flags&VF_MEMBER)					// pointing to member
						var1=_strclip(pt,*pLine);			// grab variable name and possible math (e.g. @BIP+5)
					else
					{										// whole object/structure
						if(val.Flags&VF_ELEMENT) whole1=2;	// array element
						else whole1=1;						// single object or entire array
						var1=strdup("0");
						if(pLab1&&pLab1->m_pType)
							size1=pLab1->m_pType->m_Size;	// size of structure type
						else if(pLab1&&pLab1->m_pClass)
							size1=pLab1->m_pClass->m_Size;	// size of object
						else size1=2;
					}
					SkipSeps(pLine," \t");
				} // *pointer
			} // *something
			else if(**pLine=='R')							// Rx notation (must have the initial R, else immediate
			{
				type1=1;
				pt=*pLine;									// remeber this point
				SkipSeps(pLine,"R0123456789");
				reg1=_strclip(pt,*pLine);					// grab register
				size1=2;
			}
			else if((**pLine=='"')||(**pLine=='\'')||(**pLine=='`'))	// quoted string
			{
				type1=5;
				delimiter[0]=**pLine;						// grab delimiter
				var1=GrabString(pLine);						// grab string
				size1=strlen(var1);							// get its size
				s=_strcata(" CTE TEXT ",delimiter);			// copy constant string between delimiters into ImmedData macro
				s=_strcata(s,var1,1);
				s=_strcata(s,delimiter,1);
				m_ImmedData.AppendLine(s);					// append it to immediate data macro
				if(size1&0x0001)
					m_ImmedData.AppendLine(" EVEN");		// in case string contains uneven number of bytes
			}
			else											// immediate expression
			{
				type1=6;
				pt=*pLine;									// remember this point
				val=EvalExpression(pLine,4);				// grab numeric value
				var1=_strclip(pt,*pLine);					// grab math expression, possibly including labels but no whitespace (e.g.2*BIP+5)
				if((grain>1)||(val.Value>255)||(val.Value<-128))	// cannot be a byte	
				{
					s=_strcata(" CTE DATA ",var1);			// will be a word constant
					size1=2;
				}
				else
				{
					s=_strcata(" CTE BYTE ",var1);			// could be a byte constant
					size1=1;
				}
				m_ImmedData.AppendLine(s);					// append it to immediate data macro
			}
		}
		s=NULL;

		// Parse destination argument (if any)

		if((command!=1)&&(command!=3))						// for PASSPARAMS and PUTRETVAL destination is passed as a label
		{
			if(**pLine==',')								// make sure there are 2 terms
				(*pLine)++;									// skip comma
			else 
			{
					g_Log.Error("Expected syntax: source,destination",ERR_ENDLINE,1);
					break;
			}

			for(indir2=0;(**pLine=='*')&&((*pLine)[1]=='*');indir2++)	// process multiple indirections (***label or **@label)
				(*pLine)++;									// skip one * sign

			if(**pLine=='@')								// @variable+offset(Rx) or @object.member  or @immediate(Rx)
			{
				type2=0;									// assume no index for now
				(*pLine)++;									// skip the @ sign
				pt=*pLine;									// remeber this point
				if(strchr(valid,**pLine)==NULL)				// @immediate
				{
					EvalExpression(pLine,4);				// skip the immediate value
					var2=_strclip(pt,*pLine);				// grab immediate value
					size2=2;								// assume word pointer
					if(**pLine=='(')						// @immediate(Rx)
					{
						pt=*pLine;							// remember this point
						FindSeps(pLine,")");				// find the )
						(*pLine)++;							// skip it
						reg2=_strclip(pt,*pLine);			// grab (Rx)
						type2=4;
					}
				}
				else										//	@label
				{
					type2=0;						
					s=GrabLabel(pLine);
					pLab2=g_Symbols.FindLabel(s,1);			// find variable (add scope)
					if(s) free(s);
					if(pLab2==NULL)
					{
						g_Log.Error("Label not found in MOVE destination argument",ERR_ENDLINE,1);
						break;
					}
					*pLine=pt;								// back to after the @ sign
					val=EvalExpression(pLine);				// grab any math applied onto label, array notation, structure member, etc.
					var2=_strclip(pt,*pLine);				// save for later

					if((val.pLabel&&val.pLabel->m_Flags&LF_OBJECT)||((pLab2->m_Flags&LF_OBJECT)&&(val.pLabel==pLab2)))	// label is entire object, not a member
					{
						pLab2=val.pLabel;					// important if it's a structure member
						size2=pLab2->m_Size;				// will copy entire object data space, including v-table
						if(val.Flags&VF_ELEMENT) whole2=2;	// array element
						else whole2=1;						// single object or entire array
					}
					else									// regular assembly syntax: @variable+offset(Rx) or object member @object.member
					{
						if(val.pLabel)
						{
							pLab2=val.pLabel;				// important if it's a structure member or an array element
							if((val.Flags&VF_ELEMENT)&&(pLab2->m_pType))	// array element
								size2=pLab2->m_pType->m_Size;	// element size
							else
								size2=pLab2->m_Size;		// total size
							if((pLab2->m_pType)&&(pLab2->m_pType->m_Align==1))	grain=1;	// byte-aligned, use MOVB
						}
						if(**pLine=='(')					// @variable(Rx)
						{
							pt=*pLine;						// remeber this point
							FindSeps(pLine,")");			// find the )
							(*pLine)++;						// skip it
							reg2=_strclip(pt,*pLine);		// grab (Rx)
							type2=4;
						}
						else
							SkipSeps(pLine," \t");
					}
				}
			}
			else if(**pLine=='*')							// *Rx or *Rx+ or *pointer->member
			{
				(*pLine)++;									// skip the * sign
				if(**pLine=='@')							// *@struct.memberptr or *@object.memberptr
				{
					(*pLine)++;								// skip the @ sign
					pt=*pLine;								// remember this point
					i=-1;									// flag for later
					FindSeps(pLine,":-+ ,\t\n");
					pointer2=_strclip(pt,*pLine);			// grab pointer or register name
				}
				else
				{
					pt=*pLine;								// remember this point
					FindSeps(pLine,":-+ \t\n");
					pointer2=_strclip(pt,*pLine);			// grab pointer or register name
					if(pointer2[0]=='R')
						i=sscanf(pointer2,"R%d",&wr2);		// grab register number
					else
						i=sscanf(pointer2,"%d",&wr2);		// grab register number (no prefix)
				}
				if((i==1)&&(wr2>=0)&&(wr2<=15))				// valid register
				{
					if(**pLine==':')						// *Rx:type or *Rx:class
					{
						type2=9;
						pt=*pLine;
						val=EvalExpression(pLine);			// grab any math applied onto label, array notation, structure member, etc.
						var2=_strclip(pt,*pLine);			// grab :type->member and possible math/array
						if(val.pLabel)
						{
							pLab2=val.pLabel;
							size2=pLab2->m_Size;			// get size of variable
							if(pLab2->m_Value&0x01) grain=1;	// byte-aligned, use MOVB
						}
						else size2=2;						// assume numeric data word
					}
					else									// *Rx or *Rx+
					{
						reg2=pointer2;						// grab register
						pointer2=NULL;
						if(**pLine=='+')					// *Rx+
						{
							type2=3;
							(*pLine)++;						// skip the + sign
							size2=99999;					// unlimited size
						}
						else								// *Rx
						{
							type2=2;
							size2=2;						// can only transfer 1 word
						}
					}
				}
				else										// invalid register name: must be *pointer->member
				{
					type2=8;
					*pLine=pt;								// back to after the @ sign
					val=EvalExpression(pLine,4);			// grab any math applied onto label, array notation, structure member, etc.
					if(val.pLabel)
					{
						pLab2=val.pLabel;					// important if it's a structure member or an array element
						if((val.Flags&VF_ELEMENT)&&(pLab2->m_pType))	// array element
							size2=pLab2->m_pType->m_Size;	// element size
						else
							size2=pLab2->m_Size;			// total size
						if((pLab1->m_pType)&&(pLab2->m_pType->m_Align==1))	grain=1;	// byte-aligned, use MOVB
					}
					if(val.Flags&VF_MEMBER)					// pointing to member
						var2=_strclip(pt,*pLine);			// grab variable name and possible math (e.g. @BIP+5)
					else
					{										// whole object/structure
						if(val.Flags&VF_ELEMENT) whole2=2;	// array element
						else whole2=1;						// single object or entire array
						var2=strdup("0");
						if(pLab2&&pLab2->m_pType)
							size2=pLab2->m_pType->m_Size;	// size of structure type
						else if(pLab2&&pLab2->m_pClass)
							size2=pLab2->m_pClass->m_Size;	// size of object
						else size2=2;
					}
					SkipSeps(pLine," \t");
				}
			}
			else											// must be register Rx (with or without the initial R)
			{
				type2=1;
				pt=*pLine;									// remeber this point
				val=EvalExpression(pLine,4);				// grab numeric value
				if((val.Value<0)||(val.Value>15))
				{
					g_Log.Error("Illegal register number in MOVE destination argument",ERR_ENDLINE,1);
					break;
				}
				reg2=_strclip(pt,*pLine);					// grab register
				size2=2;
			}
		} // if
		ok=1;												// no error
		break;												// exit while loop
	} // while

	if(!ok)													// an error occured
	{
		if(object1) free(object1);							// clean up string constants
		if(member1) free(member1);
		if(pointer1) free(pointer1);
		if(var1) free(var1);
		if(reg1) free(reg1);
		if(class1) free(class1);
		if(object2) free(object2);
		if(member2) free(member2);
		if(pointer2) free(pointer2);
		if(class2) free(class2);
		if(var2) free(var2);
		if(reg2) free(reg2);
		if(opcode) free(opcode);
		if(tempR1!=defR1) free(tempR1);
		if((tempR2!=defR1)&&(tempR2!=defR2)) free(tempR2);
		return 1;
	}
	
	// Copy entire object via replicator 

	if((whole1||whole2)&&(whole1||(type1==2)||(type1==8))&&(whole2||(type2==2)||(type2==8)))
	{	
		if(pLab1&&pLab2)									// check if classes are compatible
		{
			for(pClass=pLab1->m_pClass;pClass!=pLab2->m_pClass;pClass=pClass->m_pBaseClass);
			if(pClass==NULL)
			{
					g_Log.Error("Imcompatible classes, cannot copy object with MOVE",ERR_ENDLINE,1);
					return 1;
			}
		}
		i=0;												// coin flag word >FsAd F: >8 = s is register, >4 = s is ptr, >2 = d is register, >1 = d is ptr  A: >8 = s array of ptrs, >4 = d is array of ptrs, >1 = array 

		if(type1==2)										// source is *R
		{
			i|=0x8000;										// set register flag	
			i|=(wr1<<8)&0x0F00;								// add register number
		}
		else if(type1==8)									// source is *pointer
		{
			i=(indir1&0x000F)<<8;							// number of indirections
			if(pLab1&&pLab1->m_Dim[0])						// array of ptrs
				i|=0x0090;									// set array flag and source ptr array flag
			else
				i|=0x4000;									// set ptr flag

		}
		else if((pLab1&&pLab1->m_Dim[0])&&(whole1!=2))		// array of object, not an element
			i|=0x0010;										// set array flag
	
		if(type2==2)										// dest is *R
		{
			i|=0x2000;										// set register flag	
			i|=wr2&0x000F;									// add register number
		}
		else if(type2==8)									// dest is *pointer
		{
			i|=(indir2&0x000F);								// number of indirections
			if(pLab2&&pLab2->m_Dim[0])						// array of ptrs
				i|=0x0050;									// set array flag and dest ptr array flag
			else
				i|=0x1000;									// set ptr flag
		}
		else if((pLab2&&pLab2->m_Dim[0])&&(whole2!=2))		// array of object, not an element
			i|=0x0010;										// set array flag 
		_itoa(i,buf,10);									// make it a string
		
		if((pLab1&&pLab1->m_pClass&&pLab1->m_pClass->m_pMemberProcs&&pLab1->m_pClass->m_pMemberProcs->Find("RTOR"))||(pLab2&&pLab2->m_pClass&&pLab2->m_pClass->m_pMemberProcs&&pLab2->m_pClass->m_pMemberProcs->Find("RTOR"))) 	
		{													// there is a replicator
			pMacro->AppendLine(" BLWP @OORTOR");			// write command to macro
			s=_strcata(" CTE DATA ",buf);					// flag word
			pMacro->AppendLine(s);							// append to macro
			free(s);
			if(whole1)										// source is not register
			{
				if(type1==0)
					s=_strcata(" CTE DATA ",var1);			// source object
				else
					s=_strcata(" CTE DATA ",pointer1);		// source pointer
				pMacro->AppendLine(s);						// append to macro
				free(s);
			}
			if(whole2)										// dest is not register
			{
				if(type2==0)
					s=_strcata(" CTE DATA ",var2);			// dest object
				else
					s=_strcata(" CTE DATA ",pointer2);		// dest pointer
				pMacro->AppendLine(s);						// append to macro
				free(s);
			}
			if(i&0x0010)									// array
			{
				elem1=elem2=1;								// default number of elements
				if(pLab1&&pLab1->m_Dim[0])					// source is an array
				{
					for(i=0;(i<4)&&pLab1->m_Dim[i];i++)		// count elements
						elem1*=pLab1->m_Dim[i];
				}
				if(pLab2&&pLab2->m_Dim[0])					// dest is an array
				{
					for(i=0;(i<4)&&pLab2->m_Dim[i];i++)		// count elements
						elem2*=pLab2->m_Dim[i];
				}
				i=min(elem1,elem2);							// minimum number of elements  
				_itoa(i,buf,10);							// make it a string
				s=_strcata(" CTE DATA ",buf);				// make it an instruction

				if(pLab1&&pLab1->m_pClass)					// find object size
					i=pLab1->m_pClass->m_Size;
				else if(pLab2&&pLab2->m_pClass)
					i=pLab2->m_pClass->m_Size;
				else i=2;									// should never happen
				_itoa(i,buf,10);							// make it a string
				s=_strcata(s,",",1);						// append comma					
				s=_strcata(s,buf,1);						// and object size
				pMacro->AppendLine(s);						// append to macro
				free(s);
			}
			if(pLab1)
				s=_strcata(" CTE DATA RTOR:",pLab1->m_pClass->m_Name);	// RTOR:classname
			else if(pLab2)
				s=_strcata(" CTE DATA RTOR:",pLab2->m_pClass->m_Name);	// RTOR:classname
			pMacro->AppendLine(s);							// write to macro
			free(s);
			size1=size2=0;									// trick to skip checks, temp registers and copy loop
			pLab1=NULL;
			type1=type2=0;
		}
	}

	// Compatibility checks
	
	if(castedsize>0)										// size forced by cast
		size=castedsize;
	else if(castedsize==0)									// 0 means accept all
		size=min(size1,size2);								// calculate minimum size
	else													// no cast:check sizes
	{	
		if(size1>size2)
		{
			if(command==1) return 1;						// error if PASSPARAM
			g_Log.Error("Source is bigger than destination, truncated by MOVE",ERR_WARNING,1);
		}
		size=min(size1,size2);								// calculate minimum size
	}
	if(size==99999) size=2;									// in case both unlimited
	if(size==1) grain=1;									// will be only 1 byte
	if(grain==1)											// decide if bytewise or wordwise
		opcode=_strdup(" MOVB ");
	else
		opcode=_strdup(" MOV ");

	if(pLab1&&pLab2&&!pType&&!pClass)						// from label to label, no cast
	{
		if((res=pLab2->Compat(pLab1,0))>0)					//  check compatibility between types of variables (not size, already done)
		{
			if(res<0x04)									// tolerable, keep going
			{
				g_Log.Error("Variable types do not fully match,MOVEd anyway",ERR_WARNING,1);
			}
			else											// problematic, end line
			{
				g_Log.Error("Incompatible variable types, illegal MOVE",ERR_ENDLINE,1);
				return 1;
			}
		}
	}

	// Prepare temporary registers for object access

	if((type1==8)||(type2==8))							// temporary registers needed
	{	
		pLab=g_Symbols.FindLabel("TEMPR1");					// is first temp register defined ?
		if(pLab&&(pLab->m_Value&0x000F))					// and not R0 ?
		{													// then use it without saving it
			_itoa(pLab->m_Value&0x000F,buf,10);			
			tempR2=tempR1=strdup(buf);
		}
		else												// use default
		{
			tempR2=tempR1=strdup(defR1);
			saveR1=1;										// must retore it afterwards
			if((pFlags==NULL)||((*pFlags&0x01)==0))			// unless already done for previous parameter
			{
				s=_strcata(" MOV ",tempR1);					// issue MOV R1,@SAVR1
				s=_strcata(s,",@SAVR1",1);
				pMacro->AppendLine(s);
				free(s);
				if(pFlags) *pFlags|=0x01;					// set flag not to do it again
			}
		}

		if(type1==type2)									// both source and dest need registers
		{
			pLab=g_Symbols.FindLabel("TEMPR2");				// need a second temp register	
			if(pLab&&(pLab->m_Value&0x000F))						
			{													
				_itoa(pLab->m_Value&0x000F,buf,10);			
				tempR2=strdup(buf);
			}
			else											// use default
			{
				tempR2=strdup(defR2);
				saveR2=1;
				if((pFlags==NULL)||((*pFlags&0x02)==0))		// unless already done for previous parameter
				{
					s=_strcata(" MOV ",tempR2);				// issue MOV R2,@SAVR2
					s=_strcata(s,",@SAVR2",1); 
					pMacro->AppendLine(s);
					free(s);
					if(pFlags) *pFlags|=0x02;				// set flag not to do it again
				}
			}
		}

		if(type1==8)
		{
			s=_strcata(" MOV @",pointer1);					// issue  MOV @pointer1,R1
			s=_strcata(s,",",1);
			s=_strcata(s,tempR1,1);
			pMacro->AppendLine(s);							// write it to macro
			free(s);
			for(;indir1;indir1--)							// multiple indirections (**ptr notation)
			{
				s=_strcata(" MOV *",tempR1);				// issue  MOV *R1,R1
				s=_strcata(s,",",1);
				s=_strcata(s,tempR1,1);
				pMacro->AppendLine(s);						// write it to macro
				free(s);
			}
		}
		if(type2==8)
		{
			s=_strcata(" MOV @",pointer2);					// issue  MOV @pointer2,R2
			s=_strcata(s,",",1);
			if(type1==type2)								// pointer to pointer
				s=_strcata(s,tempR2,1);						// must use R2
			else
				s=_strcata(s,tempR1,1);						// else can recycle R1
			pMacro->AppendLine(s);							// write it to macro
			free(s);
		}
	} // temp registers


	// Copy source into destination

	for(offset=0;offset<size;offset+=grain)					// copy word by word or byte by byte
	{
		switch(type1)										// source
		{
		case 0:												// @var+offset
			s=_strcata(opcode,"@");
			s=_strcata(s,var1,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			break;
		case 1:												// Rx
			s=_strcata(opcode,reg1);
			break;
		case 2:												// *Rx
			s=_strcata(opcode,"*");
			s=_strcata(s,reg1,1);
			break;
		case 3:												// *Rx+
			s=_strcata(opcode,"*");
			s=_strcata(s,reg1,1);
			s=_strcata(s,"+",1);
			break;
		case 4:												// @var+offset(Rx)
			s=_strcata(opcode,"@");
			s=_strcata(s,var1,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,reg1,1);							// add (Rx)
			break;
		case 5:												// "quoted string"
			if((offset<size-1)||(grain!=1))					// all except last char if uneven number (immed is word-aligned)
			{
				_itoa(immed,buf,10);
				s=_strcata(" MOV @IMD+",buf);				// issue one MOV to copy data from ImmedData macro (always word-aligned)
			}
			else											// uneven number of bytes
			{											
				_itoa(immed,buf,10);
				s=_strcata(" MOVB @IMD+",buf);				// issue MOVB statement for last byte
			}
			immed+=2;			
			break;
		case 6:												// immediate expression
			s=_strcata(opcode,"@IMD+");
			_itoa(immed,buf,10);							
			s=_strcata(s,buf,1);							// issue one MOV or MOVB to copy data from ImmedData macro
			immed+=2;			
			break;
		case 7:												// @object.member
			s=_strcata(opcode,"@");
			s=_strcata(s,object1);							// encoded as @object+member:class+offset
			s=_strcata(s,"+",1);
			s=_strcata(s,member1,1);
			s=_strcata(s,":",1);
			s=_strcata(s,class1,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			break;
		case 8:												// *pointer or *pointer->member
			s=_strcata(opcode,"@");
			s=_strcata(s,var1,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,"(",1);
			s=_strcata(s,tempR1,1);							// pointer is in R1
			s=_strcata(s,")",1);
				break;
		case 9:												// *Rx->class:member
			s=_strcata(opcode,"@");
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,"(",1);
			s=_strcata(s,pointer1,1);						// pointer is in R1
			s=_strcata(s,")",1);
			break;
		} // switch

		switch(type2)										// destination
		{
		case 0:												// @var+offset
			s=_strcata(s,",@",1);						
			s=_strcata(s,var2,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,indexreg,1);						// add register index, if any
			break;
		case 1:												// Rx
			s=_strcata(s,",",1);						
			s=_strcata(s,reg2,1);
			break;
		case 2:												// *Rx
			s=_strcata(s,",*",1);			
			s=_strcata(s,reg2,1);
			break;
		case 3:												// *Rx+
			s=_strcata(s,",*",1);			
			s=_strcata(s,reg2,1);
			s=_strcata(s,"+",1);
			break;
		case 4:												// @var+offset(Rx)
			s=_strcata(s,",@",1);						
			s=_strcata(s,var2,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,reg2,1);
			break;
		case 7:												// @object.member
			s=_strcata(s,",@",1);												
			s=_strcata(s,object2);							// encoded as @object+member:class+offset
			s=_strcata(s,"+",1);
			s=_strcata(s,member2);
			s=_strcata(s,":",1);
			s=_strcata(s,class2,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			break;
		case 8:												// *pointer->member
			s=_strcata(s,",@",1);							// encoded as member:class+offset(R2)
			s=_strcata(s,var2,1);
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,"(",1);
			s=_strcata(s,tempR2,1);							// pointer is in R2
			s=_strcata(s,")",1);
				break;
		case 9:												// *Rx->class:member
			s=_strcata(s,",@",1);							// encoded as @member:class+offset(Ry)					
			s=_strcata(s,var2,1);							// encoded as @:type->member etc
			if(offset)
			{
				_itoa(offset,buf,10);						// add offset
				s=_strcata(s,"+",1);
				s=_strcata(s,buf,1);
			}
			s=_strcata(s,"(",1);							// add register index (Rx) provided in *Rx:type expression
			s=_strcata(s,pointer2,1);
			s=_strcata(s,")",1);
			break;
		} // switch

		pMacro->AppendLine(s);								// write to macro
		free(s);
		s=NULL;
	} // for	

	// Restore temporary registers
	
	if(command==1)											// for PASSPARAMS only
	{
		if(pImmed) *pImmed=immed;							// save current offset in IMMEDATA							
	}
	else
	{
		if(saveR1||saveR2)	
		{													// restore R1
			pMacro->AppendLine(" MOV @SAVR1,1");
		}
		if(saveR2&&tempR1)
		{													// restore R2
			pMacro->AppendLine(" MOV @SAVR2,2");
		}
		if(immed>0)											// immed data was issued, add it to macro
		{									
			pMacro->AppendLine(" JMP OVERIM");				// jump over it
			pMacro->AppendLine("IMD IMMEDATA");				// issue immediate data
			pMacro->AppendLine("OVERIM");
		}
	}

	// Invoke macro

	if(object1) free(object1);								// clean up string constants
	if(member1) free(member1);
	if(pointer1) free(pointer1);
	if(var1) free(var1);
	if(reg1) free(reg1);
	if(class1) free(class1);
	if(object2) free(object2);
	if(member2) free(member2);
	if(pointer2) free(pointer2);
	if(class2) free(class2);
	if(var2) free(var2);
	if(reg2) free(reg2);
	if(opcode) free(opcode);
	if(tempR1) free(tempR1);
	if(tempR2&&(tempR2!=tempR1)) free(tempR2);

	if(command==1) return 0;								// don't invoke macro yet for passparams (there may be more)

	if(pMacro->Invoke(NULL,*pLine)>0)						// invoke macro
	{														// an error occured
		g_Log.Error("MOVE macro invocation error",ERR_ENDLINE,1);
		return 1;
	}
	return Parse(pMacro,NULL);								// recursive call to process the (undeclared) macro body

	return 0;
}

// PROBLEM: how to init objects placed on stack (i.e. declared as variables in a stacked proc) ? Make it illegal ?

// TODO: data labels. Check value at pass 2 won't work for stacked variables

// TODO: rearrange label flags so user can have private flags in call type (or add user-defined flag word?)
// TODO: Calltype flags: NEAR/FAR, GLOBAL/MEMBER/STATIC, VIRTUAL/FINAL, ADDRESS/REG/REGINC/INDEXED/OFFSET/INDIRECT/OBJECT/PTR, # of arguments?
// TODO: finer distribution of error codes, restrict to pass 1 as parameter

// DECIDE: decide if non-virtual BL proc should be in v-table. Ditto for BLWP with global workspace.


// Debugger BUG99 tasks tab in project window: TODO, BUG, FEATURE/WISH, PROBLEM, DECIDE, CHECK





