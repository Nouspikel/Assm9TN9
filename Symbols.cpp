////////////////////////////////////////////////////////////////////////////////////////////
// Implementation file for the CSymbols class
// ------------------------------------------
// This class regroups most symbols use throughout the program: labels, datatypes, segments, etc.
// It's mainly used to pack everything into a single global object
//
///////////////////////////////////////////////////////////////////////////////////////////
#include <malloc.h>
#include <string.h>
#include <iostream.h>
#include <fstream.h>
#include <stdio.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"

extern CSymbols g_Symbols;

//--------------------------------------------------------
// Constructor
//--------------------------------------------------------
CSymbols::CSymbols()
{
    pCurSeg=NULL;
    pCurProc=NULL;
	pCurMacro=NULL;
	m_pLastRef=NULL;
	SegNb=2;
	m_LastAnon=1;
	Pass=1;
}

//--------------------------------------------------------
// Initialize default symbols
//--------------------------------------------------------
void CSymbols::Init()
{
    // Create default aliases
	STR Aliasnames[]={"NOP","R0","R1","R10","R11","R12","R13","R14","R15","R2","R3","R4","R5","R6","R7","R8","R9","RT","TEXT"};
	STR Aliasvals[]={"DATA >1000","0","1","10","11","12","13","14","15","2","3","4","5","6","7","8","9","DATA >045B","CHAR[]"};

	Labels.TravelTree(DeleteLabel);										// in case we reset: destroy existing tables
	Types.TravelTree(DeleteType);
	Segments.TravelTree(DeleteSegment);
	Aliases.destroy((CAVLnode*)TREE_ROOT);
	Labels.destroy((CAVLnode*)TREE_ROOT);	
	Types.destroy((CAVLnode*)TREE_ROOT);
	Segments.destroy((CAVLnode*)TREE_ROOT);

	// Create default aliases
	Aliases.create_balanced((STR*)&Aliasnames,(PTR*)&Aliasvals,0,16);

	// Create default data types
	CType* pType;
	pType=new CType("DATA",2,2);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("BYTE",1,1);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("TEXT",1,1,TF_TEXT,TF_NUM);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("WORD",2,2,TF_NUM,TF_SIGNED|TF_TEXT);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("INT",2,2,TF_NUM|TF_SIGNED,TF_TEXT);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("PROC",2,2);
	Types.insert(pType->m_Name,(PTR)pType);

	// Create default segments
	CSegment* pSeg;
	pCurSeg=pSeg=new CSegment("$PSEG",SF_PSEG,SN_PSEG);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$DATA",SF_DSEG,SN_DATA);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$BLANK",SF_CSEG,SN_BLANK);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$AORG",SF_AORG,SN_AORG);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);

	Pass=1;
	CurLine=NULL;
	pCurMacro=NULL;
	pSource=NULL;
	m_LastAnon=0;
}

//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CSymbols::~CSymbols()
{
	Labels.TravelTree(DeleteLabel);
	Types.TravelTree(DeleteType);
	Segments.TravelTree(DeleteSegment);
}

//--------------------------------------------------------
// Callback functions for destruction/modification of objects linked in a tree
//--------------------------------------------------------
void CSymbols::ResetPC(CAVLnode* pNode, int i)
{
	if(pNode->payload)
	{
		((CSegment*)(pNode->payload))->m_Size=((CSegment*)(pNode->payload))->m_PC;	// remember size
		((CSegment*)(pNode->payload))->m_PC=0;				// reset program counter
	}
}
void CSymbols::ResetMacro(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		((CMacro*)(pNode->payload))->m_Invocations=0;		// reset number of invocations
}
void CSymbols::ResetClass(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		((CClass*)(pNode->payload))->m_Size=2;				// reset offset
}
void CSymbols::DeleteLabel(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		delete (CLabel*)(pNode->payload);					// delete label object
}
void CSymbols::DeleteType(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		delete (CType*)(pNode->payload);					// delete type object
}
void CSymbols::DeleteSegment(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		delete (CSegment*)(pNode->payload);					// delete segment object
}
void CSymbols::ResetCalltype(CAVLnode* pNode, int i)
{
	CMacro* pMac;
	CCalltype* pType=(CCalltype*)pNode->payload;

	if(pType==NULL) return;

	if(pType->m_pProlog) pType->m_pProlog->m_Invocations=0;		// reset number of invocations for prolog macro

	for(pMac=pType->m_pEpilog;pMac!=NULL;pMac=pMac->m_pNext)	// ditto for list of epilog macros
		pMac->m_Invocations=0;

	for(pMac=pType->m_pCaller;pMac!=NULL;pMac=pMac->m_pNext)	// ditto for list of caller macros
		pMac->m_Invocations=0;
}

//--------------------------------------------------------
// Fix REF chain: each occurence points to the previous one
//--------------------------------------------------------
void CSymbols::FixRef()
{
	if(g_Symbols.Pass<2) return;									// only happens when issuing code
	if(!m_pLastRef) return;									// none
	
	m_pLastRef->m_Value=VF_REF+(pCurSeg->m_Number<<16)+pCurSeg->m_PC;	// new value is current offset in current segment
}

//--------------------------------------------------------
// Modify label name with scope (proc name / macro number)
//--------------------------------------------------------
STR CSymbols::ScopeLabel(STR name)
{
	STR s=NULL;
	char buf[6];

	if(strcmp(name,"$$")==0)								// anonymous label
	{
		sprintf(buf,"%04X",m_LastAnon++);					// append unique number
		s=_strcata(name,buf);								// format: $$01CA
		return s;											// done
	}

	s=_strdup(name);
	if(pCurClass)											// decorate with class name
	{
		s=_strcata(s,":",1);
		s=_strcata(s,g_Symbols.pCurClass->m_Name,1);		// label:class
	}

	if(pCurProc)											// decorate with procedure name
	{
		s=_strcata(s,"@",1);
		s=_strcata(s,g_Symbols.pCurProc->m_Name,1);			// label@procedure or label:class@procedure
	}

	if((pCurMacro)&&(name[0]!='_'))							// inside macro: decorate unless label starts with _
	{
		s=_strcata(s,"%",1);								// append %					
		s=_strcata(s,pCurMacro->m_Name,1);					// append macro name
		s=_strcata(s,"%",1);								// append another %					
		sprintf(buf,"%04X",pCurMacro->m_Invocations);		// append invocation number
		s=_strcata(s,buf,1);								// label%macroname%invocation or label@proc%macroname%invocation
	}
	return s;
}

//--------------------------------------------------------
// Find label giving a scope
//--------------------------------------------------------
CLabel* CSymbols::FindLabel(STR Name, int Scope, CClass* pClass)
{
	STR s;
	char buf[6];
	CAVLnode* pNode;
	CLabel* pLabel=NULL;


	if((Scope)&&(!strchr(Name,'@'))&&(!strchr(Name,'%')))	// scope allowed: try it first
	{
		s=_strdup(Name);
		if(pCurClass||pClass)								// inside a class
		{
			s=_strcata(s,":",1);							// modify label as name:class
			if(pClass)
				s=_strcata(s,pClass->m_Name,1);				// use provided class
			else
				s=_strcata(s,pCurClass->m_Name,1);			// use current class
		}

		if((pCurProc)&&(strcmp(pCurProc->m_Name,s)!=0))		// inside procedure, but not the procedure name
		{
			s=_strcata(s,"@",1);							// modify label as name@proc
			s=_strcata(s,pCurProc->m_Name,1);
		}

		pNode=g_Symbols.Labels.find(s);						// try to find it

		if((!pNode)&&(pCurMacro)&&(Name[0]!='_'))			// inside macro: decorate unless label starts with _
		{
			s=_strcata(s,"%",1);							// append %					
			s=_strcata(s,pCurMacro->m_Name,1);				// append macro name
			s=_strcata(s,"%",1);							// append another %					
			sprintf(buf,"%04X",pCurMacro->m_Invocations);	// append invocation number
			s=_strcata(s,buf,1);							// label%macroname%invocation or label@proc%macroname%invocation
			pNode=g_Symbols.Labels.find(s);					// try to find it
		}

		if(pNode)											// label found with scope
		{
			pLabel=(CLabel*)pNode->payload;					// get label object ptr
			if(pLabel->m_Flags&(LF_REF|LF_SREF))			// ref label
				m_pLastRef=pLabel;							// remember it (to fix chain)
			return pLabel;									// found label in scope
		}
	}

	if(pNode=g_Symbols.Labels.find(Name))					// scope not allowed or label not found with scope
	{
		pLabel=(CLabel*)pNode->payload;						// found without scope
		if(pLabel->m_Flags&(LF_REF|LF_SREF))				// ref label
			m_pLastRef=pLabel;								// remember it (to fix chain)
	}
	return pLabel;
}

//--------------------------------------------------------
// Concatenate string, allocating new space
//--------------------------------------------------------
char* CSymbols::_strcata(const STR str1, const STR str2, int del)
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

	if(del&0x01) free((void*)str1);						// delete objects if requested
	if(del&0x02) free((void*)str2);

	return str;											// return new copy
}

//--------------------------------------------------------
// Name of next anonymous label
//--------------------------------------------------------
STR CSymbols::NextAnonym()
{
	char buffer[10];

	sprintf(buffer,"$$%04X",m_LastAnon);					// generate name as "$$0123"

	return _strdup(buffer);									 
}

//--------------------------------------------------------
// Name of previous anonymous label
//--------------------------------------------------------
STR CSymbols::PrevAnonym()
{
	char buffer[10];

	sprintf(buffer,"$$%04X",m_LastAnon-1);					// generate name as "$$0123"

	return _strdup(buffer);									
}

//--------------------------------------------------------
// Set pass number (generally as 2)
//--------------------------------------------------------
void CSymbols::SetPass(int pass)
{
	Pass=pass;												// set pass number
	m_LastAnon=1;											// reset anonymous label #
	Segments.TravelTree(ResetPC);							// reset segment PC
	Macros.TravelTree(ResetMacro);							// reset macro invocation counter
	Calltypes.TravelTree(ResetCalltype);					// reset macro invocation counter inside call typedef
	Classes.TravelTree(ResetClass);							// reset member offset inside class
}

//--------------------------------------------------------
// Find a class member
//--------------------------------------------------------
CLabel* CSymbols::FindMember(STR member, STR classname)
{
	CClass* pClass;
	CAVLnode* pNode;
	CLabel* pLab;
	STR s;
	STR s2=NULL;
	
	pNode=Classes.find(classname);							// see if class exists 
	if(pNode==NULL) return NULL;							// nope
	pClass=(CClass*)pNode->payload;

	s=_strcata(member,":");

	for(pLab=NULL;(pLab==NULL)&&pClass;pClass=pClass->m_pBaseClass)
	{
		s2=_strcata(s,pClass->m_Name);						// variablename:classname
		pLab=g_Symbols.FindLabel(s2,0);						// find member variable
	}

	free(s);
	if(s2) free(s2);
	return pLab;
}
