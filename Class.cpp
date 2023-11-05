#include <fstream.h>
#include <string.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Class.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"

extern CSymbols g_Symbols;
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CClass::CClass()
{
	m_Name=NULL;
	m_Flags=LF_CLASS;
//	m_Heritance=0;
	m_pBaseClass=NULL;
	m_pMembers=NULL;
	m_pImplements=NULL;
	m_pFriends=NULL;
	m_IniClass=0;
	m_Size=2;												// room to save R9
}


//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CClass::CClass(STR name)
{
	m_Name=_strdup(name);									// save name
	m_Flags=LF_CLASS;
//	m_Heritance=0;
	m_pBaseClass=NULL;
	m_pMembers=NULL;
	m_pImplements=NULL;
	m_pFriends=NULL;
	m_IniClass=0;
	m_Size=2;
}


/*/--------------------------------------------------------
// See if data label exists in base classes
//--------------------------------------------------------
CLabel* CClass::FindLabel(STR name)
{
	CLabel* pLab;

	if((pLab=g_Symbols.FindLabel(name,1,this)))				// find label in current class
		return pLab;										// found
	if(m_pBaseClass)										// if there is a base class
		return m_pBaseClass->FindLabel(name);				// try to find it there, recursively
	return NULL;											// else not found
} */

//--------------------------------------------------------
// See if class named is a base class of current one
//--------------------------------------------------------
CClass* CClass::FindBaseclass(STR classname)
{
	if(strcmp(m_Name,classname)==0) return this;			// match found to current class
	if(m_pBaseClass)										// if there is a base class
		return m_pBaseClass->FindBaseclass(classname);		// try to match it, recursively
	return NULL;											// else not found
}

//--------------------------------------------------------
// See if a function is a friend of the current class
//--------------------------------------------------------
int CClass::IsFriend(STR name)
{
	if(m_pFriends==NULL) return 0;							// this class has no friends

	return(m_pFriends->Find(name)!=NULL);					// return true if name is a friend
}

