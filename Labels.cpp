////////////////////////////////////////////////////////////////////////////////////////////
// Implementation file for labels and data types
// ---------------------------------------------
// Implements the label and type objects
// 
///////////////////////////////////////////////////////////////////////////////////////////
#include <malloc.h>
#include <string.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"

///////////////////////////////////////////////////////////
// CValue class
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CValue::CValue()
{
	Value=0;
	Flags=VF_SEGMASK&SN_NONE;
}

///////////////////////////////////////////////////////////
// CLabel class
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CLabel::CLabel()
{
	m_Name=NULL;											// init ptrs to NULL
	m_pType=NULL;
	m_pMembers=NULL;
	m_pSegment=NULL;
	m_Value=m_Flags=m_Size=0;	
}

//--------------------------------------------------------
// Constructor with name and type
//--------------------------------------------------------
CLabel::CLabel(STR name, CType* pType, CSegment* pSegment)
{
	m_Name=_strdup(name);									// save name and other info
	m_pType=pType;
	m_Size=1;
	m_Value=0;
	m_Flags=0;	
	m_pMembers=NULL;
	m_pSegment=pSegment;
}

//--------------------------------------------------------
// Constructor with name, value and segment (code label)
//--------------------------------------------------------
CLabel::CLabel(STR name, int value, CSegment* pSegment)
{
	m_Name=_strdup(name);									// save name and other info
	m_Value=value;
	m_pSegment=pSegment;
	m_pType=NULL;
	m_Size=0;
	m_Flags=0;
	m_pMembers=NULL;
}

//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CLabel::~CLabel()
{
	if(m_Name) free(m_Name);								// delete name, if it exists
}

//--------------------------------------------------------
// Create new label
//--------------------------------------------------------
void CLabel::Create(STR name, CType* pType, int size, int flags, CSegment* pSegment)
{
	if(m_Name) free(m_Name);								// in case recreated
	m_Name=_strdup(name);									// save name and other info
	m_pType=pType;
	m_Size=size;
	m_Flags=flags;
	m_pSegment=pSegment;
}

///////////////////////////////////////////////////////////
// CProc class, derived from CLabel
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Constructor with name and calling mode
//--------------------------------------------------------
CProc::CProc(STR name, int mode, int value)
{
	m_Name=_strdup(name);									// save name and flags
	m_Flags=mode;
	m_Value=value;
	m_Uses=0xFFFF;											// all registers are usable by default
}	


///////////////////////////////////////////////////////////
// CType class
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CType::CType()
{
	m_Name=NULL;
	m_Size=0;
	m_Align=2;
	m_Demand=m_Forbid=m_Allow=0;
	m_pMembers=NULL;
}

//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CType::CType(STR name)
{
	m_Name=_strdup(name);									// save name 
	m_Size=0;												// rest is default
	m_Align=2;
	m_Demand=m_Forbid=m_Allow=0;
	m_pMembers=NULL;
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
	m_pPrologs=NULL;
	m_pEpilogs=NULL;
	m_pCallers=NULL;
}

//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CCalltype::CCalltype(STR name)
{
	m_Name=_strdup(name);									// save name 
	m_Name=NULL;
	m_pPrologs=NULL;
	m_pEpilogs=NULL;
	m_pCallers=NULL;
}

//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CCalltype::~CCalltype()
{
	if(m_Name) free(m_Name);
}

//--------------------------------------------------------
// Constructor with full info
//--------------------------------------------------------
CType::CType(STR name, int size, int align, int demand, int forbid, int allow)
{
	m_Name=_strdup(name);									// save name 
	m_Size=size;											// init the rest
	m_Align=2;
	m_Demand=demand;
	m_Forbid=forbid;
	m_Allow=allow;
	m_pMembers=NULL;											// except members (basic type)
}

//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CType::~CType()
{
	if(m_Name) free(m_Name);						// delete name (members will be deleted when label tree is destroyed)
}

//--------------------------------------------------------
// Copy other type
//--------------------------------------------------------
CType* CType::Create(CType* pSource)
{
	if(m_Name||m_pMembers)
		;													// error: Type redefinition
	if(pSource->m_Name)
		m_Name=_strdup(pSource->m_Name);					// duplicate name, so it can be freed upon destruction
	else
		m_Name=NULL;
	m_Size=pSource->m_Size;
	m_Align=pSource->m_Align;
	m_Demand=pSource->m_Demand;
	m_Forbid=pSource->m_Forbid;
	m_Allow=pSource->m_Allow;
	m_pMembers=pSource->m_pMembers;							// share list of members

	return this;
}

///////////////////////////////////////////////////////////
// CSegment class
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CSegment::CSegment()
{
	m_Name=NULL;
	m_Size=0;
	m_PC=0;
	m_Flags=0;
	m_Number=0;
	m_pDataseg=NULL;
}

//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CSegment::CSegment(STR name)
{
	m_Name=_strdup(name);									// save name 
	m_Size=0;
	m_PC=0;
	m_Flags=0;
	m_Number=0;
	m_pDataseg=NULL;
}

//--------------------------------------------------------
// Constructor with name and flags
//--------------------------------------------------------
CSegment::CSegment(STR name, int flags, int number)
{
	m_Name=_strdup(name);									// save name 
	m_Size=0;
	m_PC=0;
	m_Flags=flags;
	m_Number=number;
	m_pDataseg=NULL;
}


///////////////////////////////////////////////////////////
// CSegment class
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CChain::CChain()
{
	m_pNext=NULL;
	m_pLabel=NULL;
}

//--------------------------------------------------------
// Constructor inserting in front of (sub)chain
//--------------------------------------------------------
CChain::CChain(CLabel* pLab, CChain* pNxt)
{
	m_pNext=pNxt;
	m_pLabel=pLab;
}

//--------------------------------------------------------
// Add link to chain. Where: 0=at start, -1=at end, 1=alphabetic no duplicate, 2=alphabetic duplicate ok
//--------------------------------------------------------
CChain* CChain::Add(CLabel* pLab, int where)
{
	int b;

	if((pLab==NULL)||(pLab->m_Name==NULL)) return this;			// sanity check

	if(where==0)												// at start
	{
		return new CChain(pLab,this);							// return new start of chain
	}
	else if(where==-1)											// at end
	{
		if(m_pNext!=NULL)										// move to end
			m_pNext->Add(pLab,where);							// next link
		else
			m_pNext=new CChain(pLab);							// add here, with no more links
	}
	else if(where<=2)											// in aphanumric order
	{
		if(m_pLabel!=NULL)
		{
			b=strcmp(pLab->m_Name,m_pLabel->m_Name);			// compare with existing name

			if((b==0)&&(where==1)) return this;					// no duplicates allowed: do not insert
			
			if((m_pNext==NULL)||(b>=0))
				m_pNext=new CChain(pLab,m_pNext);				// insert here, keep rest of chain if any
			else	
				m_pNext->Add(pLab,where);						// keep walking the chain
		}
	}
	return this;												// return start of chain
}

//--------------------------------------------------------
// Static version that can be called with a NULL ptr
//--------------------------------------------------------
CChain* CChain::Add(CLabel* pLab, CChain* Ptr, int where)
{
	if(Ptr==NULL)												// empty chain
		return new CChain(pLab);								// create new chain
	else
		return Ptr->Add(pLab,where);							// add to existing chain
}

//--------------------------------------------------------
// Find a label by name in the chain
//--------------------------------------------------------
CLabel* CChain::Find(STR name)
{
	if((m_pLabel)&&(m_pLabel->m_Name==name)) return m_pLabel;	// found

	if(m_pNext) return m_pNext->Find(name);						// next one

	return  NULL;												// not found
}

