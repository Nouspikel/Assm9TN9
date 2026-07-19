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
#include "Logfile.h"
#include "Symbols.h"

extern CSymbols g_Symbols;
extern CLogfile g_Log;

//--------------------------------------------------------
// Constructor
//--------------------------------------------------------
CSymbols::CSymbols()
{
    pCurSeg=NULL;
    pCurProc=NULL;
	pCurMacro=NULL;
	pCurTypedef=NULL;
	m_pLastRef=NULL;
	pSource=NULL;
	CurNamespace=NULL;
	pUsing=NULL;
	SegNb=2;
	m_LastAnon=1;
	Pass=1;
	isLocal=0;
	CurFlags=0;
	SourceNb=0;
}

//--------------------------------------------------------
// Initialize default symbols
//--------------------------------------------------------
void CSymbols::Init()
{
	CType* pType;
	CLabel* pLabel;
	CSegment* pSeg;	

	Labels.TravelTree(DeleteLabel);							// in case we reset: destroy existing tables
	Types.TravelTree(DeleteType);
	Segments.TravelTree(DeleteSegment);
	Aliases.destroy((CAVLnode*)TREE_ROOT);
	Labels.destroy((CAVLnode*)TREE_ROOT);	
	Types.destroy((CAVLnode*)TREE_ROOT);
	Segments.destroy((CAVLnode*)TREE_ROOT);
	Strings.TravelTree(DeleteString);
										
	pPSEG=pCurSeg=pSeg=new CSegment("$PSEG",SF_PSEG,SN_PSEG);	// create default segments
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$DATA",SF_DSEG,SN_DATA);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$BLANK",SF_CSEG,SN_BLANK);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$AORG",SF_AORG,SN_AORG);
	Segments.insert(pSeg->m_Name,(PTR)pSeg);
	
	pType=new CType("PROC",2,2);							// create PROC type	
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("INTERNAL",2,2);						// special type	for A$$M
	Types.insert(pType->m_Name,(PTR)pType);
	m_pAssm=new CLabel("A$$M",0,pPSEG,pType);				// create A$$M label
	Labels.insert("A$$M",(PTR)m_pAssm);						// register it
	pLabel=new CLabel("$PASS",1,NULL,pType);					// create members
	m_pAssm->m_pMembers=CChain::Add(pLabel,m_pAssm->m_pMembers,-1);  // add at end of chain

	Pass=1;
	CurLine=NULL;
	pCurMacro=NULL;
	pSource=NULL;
	m_LastAnon=0;
	m_Initialized=0;										// not initialized yet
}

//--------------------------------------------------------
// Optional initialization
//--------------------------------------------------------
void CSymbols::IsInit()
{
	if(m_Initialized!=0) return;

    // Create default aliases
	STR Aliasnames[]={"NOP","R0","R1","R10","R11","R12","R13","R14","R15","R2","R3","R4","R5","R6","R7","R8","R9","RT"};
	STR Aliasvals[]={"CTE DATA >1000","0","1","10","11","12","13","14","15","2","3","4","5","6","7","8","9","B *11"};

	Aliases.create_balanced((STR*)&Aliasnames,(PTR*)&Aliasvals,0,16);

	// Create default data types
	CType* pType;
	pType=new CType("DATA",2,2,0,0,0,0xFFFF);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("BYTE",1,1,0,0,0,0xFFFF);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("TEXT",0,1,TF_TEXT,TF_TEXT,TF_NUM);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("CHAR",1,1,TF_TEXT,TF_TEXT,TF_NUM);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("WORD",2,2,TF_NUM,TF_NUM,TF_SIGNED|TF_TEXT);
	Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("INT",2,2,TF_NUM|TF_SIGNED,TF_NUM|TF_SIGNED,TF_TEXT);
	Types.insert(pType->m_Name,(PTR)pType);

	m_Initialized=1;										// don't do it again
}


//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CSymbols::~CSymbols()
{
	Labels.TravelTree(DeleteLabel);
	Types.TravelTree(DeleteType);
	Segments.TravelTree(DeleteSegment);
	Strings.TravelTree(DeleteString);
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
void CSymbols::DeleteString(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		free((STR)(pNode->payload));						// delete string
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
// Modify label name with scope (:classname@procname%macronumber%invocation#segment/namespace/hierarchy)
//--------------------------------------------------------
STR CSymbols::ScopeLabel(STR name, int what, int invar)		// what flag: 0x01=class, 0x02=proc, 0x04=macro, 0x08=local, 0x10=global
{
	STR s=NULL;
	char buf[6];

	if((name==NULL)||(name[0]==0)) return NULL;				// safety check

	if(strcmp(name,"$$")==0)								// anonymous label
	{
		sprintf(buf,"%04X",m_LastAnon++);					// append unique number
		s=_strcata(name,buf);								// format: $$01CA
		return s;											// done
	}

	s=_strdup(name);
	if(pCurClass&&(what&01))								// decorate with class name
	{
		s=_strcata(s,":",1);
		s=_strcata(s,g_Symbols.pCurClass->m_Name,1);		// label:class
	}

	if(pCurProc&&(what&0x02))								// decorate with procedure name
	{
		s=_strcata(s,"@",1);
		s=_strcata(s,g_Symbols.pCurProc->m_Name,1);			// label@procedure or label:class@procedure
	}

	if((pCurMacro)&&(!strchr(pCurMacro->m_Name,'#'))&&(name[0]!='_')&&(what&0x04))			// inside macro: decorate unless label starts with _ or cloned macro
	{
		s=_strcata(s,"%",1);								// append %					
		s=_strcata(s,pCurMacro->m_Name,1);					// append macro name
		s=_strcata(s,"%",1);								// append another %					
		sprintf(buf,"%04X",pCurMacro->m_Invocations);		// append invocation number
		s=_strcata(s,buf,1);								// label%macroname%invocation or label@proc%macroname%invocation
	}

	if((CurNamespace)&&(CurNamespace[0])&&!(what&0x18))		// there is a namespace, neither global or local is forced (local namespaces begin with #segname)
	{
		s=_strcata(s,CurNamespace,1);						// append namespace
	}
	else
	{
		if((pCurSeg)&&(!pCurProc)&&(!pCurClass)&&((what&0x08)||(isLocal&&((what&0x10)==0))))	// local: append code segment name
		{
			s=_strcata(s,"#",1);
			s=_strcata(s,pCurSeg->m_Name,1);
		}
		if(invar&&pCurSeg&&pCurSeg->m_pDataseg&&(pCurSeg->m_pDataseg->m_Flags&SF_LOCAL))	// local data segment
		{
			s=_strcata(s,"#",1);
			s=_strcata(s,pCurSeg->m_pDataseg->m_Name,1);	// append #datasegname
		}
	}

	return s;
}

//--------------------------------------------------------
// Find label giving a scope (1: add scope, 0: don't add, 2: don't check class, 3: SUPER class provided, 5: no inheritance)
//--------------------------------------------------------
CLabel* CSymbols::FindLabel(STR Name, int Scope, CClass* pClass, CAVLnode** ppNode)
{
	STR s=NULL;
	STR s1=NULL;
	STR s2=NULL;
	STR s3=NULL;
	STR s4=NULL;
	STR s5=NULL;
	STR p;
	STR p2;
	char buf[6];
	STR clname=NULL;
	STR clname2=NULL;
	STR member=NULL;
	CAVLnode* pNode=NULL;
	CLabel* pLabel=NULL;
	CProc* pProc;
	CChain* pChain;

	if((Scope==3)&&(pClass==NULL)) Scope=1;					// SUPER always passes class
	
	// Class name provided in label name

	if((Scope<2)&&(p=strchr(Name,':')))						// label:classname or label:classname@proc syntax (possibly :classname#segmentname)
	{
		if(strchr(Name,'%'))	return NULL;				// cannot be a macro label
		
		member=_strclip(Name,p);							// extract member name
		p++;												// skip the : sign
		if((p2=strchr(p,'@')))								// is proc name provided ?
		{
			clname=_strclip(p,p2);							// yes: isolate class name
			if(pCurSeg)										
			{
				clname2=strdup(clname);
				clname2=_strcata(clname2,"#",1);			// append #segmentname
				clname2=_strcata(clname2,pCurSeg->m_Name,1);		
			}
			p2++;											// skip the @ sign
			pProc=(CProc*)FindMember(p2,clname,NULL,LF_PUBLIC|LF_PROTECTED);			// see if proc is a class member
			if((pProc==NULL)||(pProc==(CProc*)0x0001)||((pProc->m_Flags&LF_PROC)==0))	// proc not found (or protected or not a proc)
			{
				if(clname2)								
					pProc=(CProc*)FindMember(p2,clname2,NULL,LF_PUBLIC|LF_PROTECTED);		// try with segment name	
				if((pProc==NULL)||(pProc==(CProc*)0x0001)||((pProc->m_Flags&LF_PROC)==0))	// still not found
				{
					if(clname) free(clname);
					if(clname2) free(clname2);
					if(member) free(member);
					return NULL;							// not found
				}
			}
			
			if(pProc->m_Flags&LF_PROTECTED)					// protected proc
			{
				if((pCurClass==NULL)||(pCurClass->FindBaseclass(p)==NULL)) // ok if current class is equal or derived from specified class
				{
					if(clname) free(clname);
					if(clname2) free(clname2);
					if(member) free(member);
					return NULL;							// pretend it wasn't found
				}
			}
		}
		else clname=_strdup(p);								// class name but no @proc

		if(pCurClass&&(pCurClass->FindBaseclass(clname)!=NULL))	// current class is derived from specified one 
			pLabel=FindMember(member,clname,p2,LF_PUBLIC|LF_PROTECTED);		// find in class or base classes
		else
			pLabel=FindMember(member,clname,p2,LF_PUBLIC);	// otherwise only public members allowed

		if((!pLabel)&&(pCurSeg)&&(pCurSeg->m_Flags&SF_LOCAL))	// not found, but we're in a local segment
		{ 
			if(clname2) free(clname2);
			clname2=strdup(clname);
			clname2=_strcata(clname2,"#",1);					// append #segmentname
			clname2=_strcata(clname2,pCurSeg->m_Name,1);		
			if(pCurClass&&(pCurClass->FindBaseclass(clname2)!=NULL))	// try again
				pLabel=FindMember(member,clname2,p2,LF_PUBLIC|LF_PROTECTED);		
			else
				pLabel=FindMember(member,clname2,p2,LF_PUBLIC);	
		}
		
		if(clname) free(clname);
		if(clname2) free(clname2);
		if(member) free(member);
		if(pLabel==(CLabel*)0x0001) return NULL;			// protection issues: pretend it wasn't found

		return pLabel;	
	}

	// Scope not included but allowed

	if((Scope&0x01)&&(!strchr(Name,'@'))&&(!strchr(Name,'%')))	// try adding scope decoration
	{
		s1=_strdup(Name);									// in case no class added
		if((pCurClass||pClass)&&(!strchr(Name,':')))		// inside a class, class name not provided
		{
			s1=_strcata(s1,":",1);							// modify label as name:class
			if(pClass)
				s1=_strcata(s1,pClass->m_Name,1);			// use provided class
			else if(pCurClass)
				s1=_strcata(s1,pCurClass->m_Name,1);		// use current class
		}

		if((pCurProc)&&(strcmp(pCurProc->m_Name,Name)!=0))	// inside procedure, but not the procedure name
		{
			s2=_strcata(s1,"@");							// modify label as label@proc (or label:class@proc)
			s2=_strcata(s2,pCurProc->m_Name,1);
		}

		if((pCurMacro)&&(Name[0]!='_'))						// inside macro: decorate unless label starts with _
		{
			s3=_strcata(s1,"%");							// append %					
			s3=_strcata(s3,pCurMacro->m_Name,1);			// append macro name
			s3=_strcata(s3,"%",1);							// append another %					
			sprintf(buf,"%04X",pCurMacro->m_Invocations);	// append invocation number
			s3=_strcata(s3,buf,1);							// label%macroname%invocation (or label:class%macroname%invocation)

			s4=_strcata(s2,"%");							// ditto with proc name					
			s4=_strcata(s4,pCurMacro->m_Name,1);			// append macro name
			s4=_strcata(s4,"%",1);							// append another %					
			s4=_strcata(s4,buf,1);							// label@proc%macroname%invocation (or label:class@proc%macroname%invocation)
		}

		if(CurNamespace&&CurNamespace[0])					// look in current namespace, if any
		{
			pLabel=SearchNamespace(CurNamespace,s1,s2,s3,s4,Name,Scope,pClass,ppNode); // try all syntaxes with /nested/name/space
		}

		if((!pLabel)&&(pCurSeg))							// if current segment exists
		{
			if(s) s5=strdup(s);								// save for later
			s=_strcata(s,"#",1);
			s=_strcata(s,pCurSeg->m_Name,1);				// try all syntaxes with #segment/nested/name/space
			pLabel=SearchNamespace(s,s1,s2,s3,s4,Name,Scope,pClass,ppNode);
			if((!pLabel)&&(pCurSeg->m_pDataseg))			// ditto with associated data segment, if any
			{
				s=_strcata(s,"#",1);						// #codeseg#dataseg syntax
				s=_strcata(s,pCurSeg->m_pDataseg->m_Name,1);
				pLabel=SearchNamespace(s,s1,s2,s3,s4,Name,Scope,pClass,ppNode);
			}
			if((!pLabel)&&(pCurSeg->m_pDataseg))			// try local dataseg and global segment
			{
				s5=_strcata(s5,"#",1);						// #codeseg#dataseg syntax
				s5=_strcata(s5,pCurSeg->m_pDataseg->m_Name,1);
				pLabel=SearchNamespace(s5,s1,s2,s3,s4,Name,Scope,pClass,ppNode);
			}
			if(s5) free(s5);
		}

		if((!pLabel)&&(g_Symbols.pUsing))					// if namespaces were specified with USING
		{
			for(pChain=g_Symbols.pUsing;pChain&&pChain->m_Name;pChain=pChain->m_pNext)	// search chain of used namespaces
			{
				pLabel=SearchNamespace(pChain->m_Name,s1,s2,s3,s4,Name,Scope,pClass,ppNode);
				if(pLabel) break;								// found
			}
		}

		if(!pLabel)											// try withough namespace
		{
			pLabel=SearchNamespace(NULL,s1,s2,s3,s4,Name,Scope,pClass,ppNode);
		}

		if(s1) free(s1);									// housekeeping
		if(s2) free(s2);
		if(s3) free(s3);
		if(s4) free(s4);
		if(s) free(s);
	}
	if(pLabel==(CLabel*)0x0001) return NULL;				// protection error

	// No scope specifier (or found above)

	if(!pLabel) pNode=g_Symbols.Labels.find(Name);			// try without decoration
	if(pNode)
	{
		pLabel=(CLabel*)pNode->payload;						// get label
		if(ppNode) *ppNode=pNode;
	}
	if(pLabel&&pLabel->m_Flags&(LF_REF|LF_SREF))			// ref label
		m_pLastRef=pLabel;									// remember it (to fix chain)

	return pLabel;
}

//--------------------------------------------------------
// Search a label within a namespace (private)
//--------------------------------------------------------
CLabel* CSymbols::SearchNamespace(STR nspace, STR s1, STR s2, STR s3, STR s4, STR Name, int Scope, CClass* pClass, CAVLnode** ppNode)
{
	CAVLnode* pNode;
	CLabel* pLabel=NULL;
	STR	s=NULL;

	if(s4)													// try to find label@proc%macroname%invocation/namespace
	{
		s=_strcata(s4,nspace);
		pNode=g_Symbols.Labels.find(s);						// try to find it in current namespace
		if(pNode) 
		{
			if(ppNode) *ppNode=pNode;	
			return (CLabel*)pNode->payload;					// found: return label
		}
	}

	if(s3)													// try to find label%macroname%invocation/namespace
	{
		if(s) free(s);
		s=_strcata(s3,nspace);
		pNode=g_Symbols.Labels.find(s);						// try to find it in current namespace
		if(pNode) 
		{
			if(ppNode) *ppNode=pNode;	
			return (CLabel*)pNode->payload;					// found: return label
		}
	}

	if(s2)													// try to find label@proc/namespace
	{
		if(s) free(s);
		s=_strcata(s2,nspace);
		pNode=g_Symbols.Labels.find(s);						// try to find it in current namespace
		if(pNode) 
		{
			if(ppNode) *ppNode=pNode;	
			return (CLabel*)pNode->payload;					// found: return label
		}
	}

	if(s2&&(Scope!=5))										// try to find proc param in base class
	{
		if(pClass)
			pLabel=FindMember(Name,pClass->m_Name,pCurProc->m_Name,LF_PUBLIC|LF_PROTECTED);
		else if(pCurClass&&pCurProc)
			pLabel=FindMember(Name,pCurClass->m_Name,pCurProc->m_Name,LF_PUBLIC|LF_PROTECTED);
		if(pLabel) return pLabel;							// found label
	}

	if(s1&&(Scope!=3))										// try to find label/namespace or label:class/namespace
	{
		if(s) free(s);
		s=_strcata(s1,nspace);
		pNode=g_Symbols.Labels.find(s);						// try to find it in current namespace
		if(pNode) 
		{
			if(ppNode) *ppNode=pNode;	
			return (CLabel*)pNode->payload;					// found: return label
		}
	}

	if(s1&&(Scope!=5))										// try to find member in class or base classes
	{
		if(pClass)
			pLabel=FindMember(Name,pClass->m_Name,NULL,LF_PUBLIC|LF_PROTECTED);
		else if(pCurClass)
			pLabel=FindMember(Name,pCurClass->m_Name,NULL,LF_PUBLIC|LF_PROTECTED);
		if(pLabel) return pLabel;							// found label
	}

	return NULL;											// not found
}

//--------------------------------------------------------
// Find a class name
//--------------------------------------------------------
CClass* CSymbols::FindClass(STR Name,STR Innerclass)
{
	STR s;
	STR name2;
	CAVLnode* pNode;
	CChain* pChain;

	if(Innerclass)											// inner class, called from CClass::FindInnerclass()
	{
		name2=_strcata(":",Innerclass);
		name2=_strcata(Name,name2,2);
	}
	else
		name2=strdup(Name);

	if(CurNamespace&&CurNamespace[0])						// look in current namespace, if any
	{
		s=_strcata(name2,CurNamespace);
		pNode=Classes.find(s);
		free(s);
		if(pNode) return (CClass*)pNode->payload;
	}

	if(pCurSeg)												// if current segment exists
	{
		s=_strcata(name2,"#");
		s=_strcata(s,pCurSeg->m_Name,1);
		pNode=Classes.find(s);
		free(s);
		if(pNode) return (CClass*)pNode->payload;
	}

	if(pUsing)												// if namespaces were specified with USING
	{
		for(pChain=g_Symbols.pUsing;pChain&&pChain->m_Name;pChain=pChain->m_pNext)	// search chain of used namespaces
		{
			s=_strcata(name2,pChain->m_Name);
			pNode=Classes.find(s);
			free(s);
			if(pNode) return (CClass*)pNode->payload;
		}
	}

	pNode=Classes.find(name2);								// try without decoration
	if(pNode) return (CClass*)pNode->payload;

	if((Innerclass==NULL)&&(pCurClass))						// try as an inner class of current class
		return pCurClass->FindInnerclass(Name);

	return NULL;											// not found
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
// Duplicate string with a max number of characters
//--------------------------------------------------------
char* CSymbols::_strndup(const char *s, int n)
{ 

	int len=strlen(s);									// get string length
	if(n<len) len=n;									// minimum

	char* s2=(char *)malloc(len+1);						// alloc enough space (including endmark)
	if (s2==NULL) return NULL;							// allocation error

	s2[len]='\0';										// install endmark
	return (char *)memcpy(s2,s,len);					// duplicate original string content
} 

//--------------------------------------------------------
// Creates new string, from ptr to ptr
//--------------------------------------------------------
char* CSymbols::_strclip(const char *str, const char *end)
{
	if(end<str) return NULL;							// empty or negative size
	return _strndup(str,end-str);						// duplicate till ptr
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
	m_pAssm->m_pMembers->m_pLabel->m_Value=pass;			// ditto in A$$M label
	m_LastAnon=0;											// reset anonymous label #
	SourceNb=0;												// reset source file number
	Segments.TravelTree(ResetPC);							// reset segment PC
	Macros.TravelTree(ResetMacro);							// reset macro invocation counter
	Calltypes.TravelTree(ResetCalltype);					// reset macro invocation counter inside call typedef
	Classes.TravelTree(ResetClass);							// reset member offset inside class
	if(CurNamespace) delete(CurNamespace);					// reset namespace
	CurNamespace=NULL;
	if(pUsing)												// reset chain of used namespaces
	{
		pUsing->Purge(0x01);								// delete all strings
		delete(pUsing);										// delete the chain
		pUsing=NULL;
	}
}

//--------------------------------------------------------
// Find a class member
//--------------------------------------------------------
CLabel* CSymbols::FindMember(STR member, STR classname, STR procname, int flags)
{
	CClass* pClass;
	CAVLnode* pNode;
	CLabel* pLab;
	STR s=NULL;
	
	pNode=Classes.find(classname);							// see if class exists 
	if(pNode==NULL) return NULL;							// nope
	pClass=(CClass*)pNode->payload;


	for(pLab=NULL;(pLab==NULL)&&pClass;pClass=pClass->m_pBaseClass)	// walk up chain of base classes
	{
		s=_strcata(member,":");
		s=_strcata(s,pClass->m_Name,1);						// coin member:classname
		if(procname)
		{
			s=_strcata(s,"@",1);							// coin member:classname@proc
			s=_strcata(s,procname,1);
		}
		if((pNode=g_Symbols.Labels.find(s)))				// find label with this name
		{
			pLab=(CLabel*)pNode->payload;					// found

			if((pLab->m_Flags&flags)==0)					// check if access mode ok
			{
				if((g_Symbols.pCurProc==NULL)||(g_Symbols.pCurClass==NULL)||((g_Symbols.pCurClass!=pClass)&&(!pClass->IsFriend(g_Symbols.pCurProc->m_Name))))
				{
					g_Log.Error("Accessing PROTECTED or PRIVATE member not allowed",ERR_WARNING);
					return (CLabel*)0x0001;					// return error
				}
			}
			if(pLab->m_Flags&(LF_REF|LF_SREF))				// ref label
				m_pLastRef=pLab;							// remember it (to fix chain)
			if(s) free(s);
			return pLab;									// found
		}
		if(s) free(s);
	}
	return NULL;											// not found
}



