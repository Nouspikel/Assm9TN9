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
#include "Macros.h"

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
	pLabel=NULL;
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
	m_pClass=NULL;
	m_pMembers=NULL;
	m_pSegment=NULL;
	m_pCalltype=NULL;
	m_Value=m_Flags=m_Size=0;
	m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
}

//--------------------------------------------------------
// Constructor with name and type
//--------------------------------------------------------
CLabel::CLabel(STR name, CType* pType, CSegment* pSegment)
{
	m_Name=_strdup(name);									// save name and other info
	m_pType=pType;
	m_pClass=NULL;
	m_Value=0;
	m_Flags=0;	
	m_pCalltype=NULL;
	m_pSegment=pSegment;
	m_pMembers=NULL;
	if(pType)
	{
		m_Size=pType->m_Size;
		m_Dim[0]=pType->m_Dim[0];
		m_Dim[1]=pType->m_Dim[1];
		m_Dim[2]=pType->m_Dim[2];
		m_Dim[3]=pType->m_Dim[3];
		if(pType->m_pMembers)
			m_pMembers=new CChain(pType->m_pMembers);
	}
	else
	{
		m_Size=0;
		m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
	}
}

//--------------------------------------------------------
// Constructor with name and class (for objects)
//--------------------------------------------------------
CLabel::CLabel(STR name, CClass* pClass, CSegment* pSegment)
{
	m_Name=_strdup(name);									// save name and other info
	m_pType=NULL;
	m_pClass=pClass;
	m_Size=0;
	m_Value=0;
	m_Flags=LF_OBJECT;	
	m_pCalltype=NULL;
	m_pMembers=NULL;
	m_pSegment=pSegment;
	m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
}


//--------------------------------------------------------
// Constructor with name, value and segment (code label)
//--------------------------------------------------------
CLabel::CLabel(STR name, int value, CSegment* pSegment, CType* pType, CClass* pClass)
{
	m_Name=_strdup(name);									// save name and other info
	m_Value=value;
	m_pSegment=pSegment;
	m_pType=pType;
	m_pClass=pClass;
	m_pCalltype=NULL;
	m_pMembers=NULL;
	if(pType)												// init dimensions from type
	{
		m_Size=pType->m_Size;
		m_Dim[0]=pType->m_Dim[0];
		m_Dim[1]=pType->m_Dim[1];
		m_Dim[2]=pType->m_Dim[2];
		m_Dim[3]=pType->m_Dim[3];
		if(pType->m_pMembers)
			m_pMembers=new CChain(pType->m_pMembers);
	}
	else													// no type: init dimensions as 0
	{
		m_Size=0;
		m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
	}

	m_Flags=0;
	if(pClass)												// class specified
	{
		if(pType)											// type also: it's a member
			m_Flags|=LF_MEMBER;
		else
			m_Flags|=LF_OBJECT;								// no type: it's an object
	}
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

//--------------------------------------------------------
// Copy existing label (except name)
//--------------------------------------------------------
void CLabel::Copy(CLabel* pLab)
{
	CChain* pChain;

	m_Value=pLab->m_Value;		
	m_pType=pLab->m_pType;			
	m_pSegment=pLab->m_pSegment;
	m_Flags=pLab->m_Flags;		
	m_Size=pLab->m_Size;			
	m_Dim[0]=pLab->m_Dim[0];		
	m_Dim[1]=pLab->m_Dim[1];			
	m_Dim[2]=pLab->m_Dim[2];		
	m_Dim[3]=pLab->m_Dim[3];			
	m_pCalltype=pLab->m_pCalltype;
	m_pClass=pLab->m_pClass;
	for(pChain=pLab->m_pMembers;pChain;pChain=pChain->m_pNext)
	{
		m_pMembers=CChain::Add(pChain->m_pLabel,m_pMembers,-1);  // add at end of chain
	}
}

//--------------------------------------------------------
// Check if data labels are compatible (this label is recipient, pLab is source)
//--------------------------------------------------------
int CLabel::Compat(CLabel* pLab, int checksize)
{
	int flags;

	if((!m_pType)||(!pLab->m_pType)) return -1;					// can't tell

	flags=m_pType->Compat(pLab->m_pType);						// check if types are compatible
	if(!checksize) return flags;								// do not check size

	if(m_Size>pLab->m_Size) flags|=0x02;						// size too big
	else if(m_Size<pLab->m_Size) flags|=0x40;					// size too small

	return flags;
}

///////////////////////////////////////////////////////////
// CProc class, derived from CLabel
///////////////////////////////////////////////////////////
//--------------------------------------------------------
// Constructor with name and calling mode
//--------------------------------------------------------
CProc::CProc(STR name, int mode, CSegment* pSegment)
{
	m_Name=_strdup(name);									// save name and flags
	m_Flags=mode|LF_PROC;
	m_Value=pSegment->m_PC;
	m_Uses=0xFFFF;											// all registers are usable by default
	m_NestedUse=0;											// no BL by default
	m_pParams=NULL;
	m_pRetval=NULL;
	m_pSegment=pSegment;
	m_Address=m_Offset=0;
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
	m_Compat=m_Demand=m_Forbid=m_Allow=0;
	m_pMembers=NULL;
	m_Dimensions=0;
	m_Min=0;
	m_Max=0;
	m_Step=0;
	m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
}

//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CType::CType(STR name)
{
	m_Name=_strdup(name);									// save name 
	m_Size=0;												// rest is default
	m_Align=2;
	m_Compat=m_Demand=m_Forbid=m_Allow=0;
	m_pMembers=NULL;
	m_Dimensions=0;
	m_Min=0;
	m_Max=0;
	m_Step=0;
	m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
}

//--------------------------------------------------------
// Constructor with full info
//--------------------------------------------------------
CType::CType(STR name, int size, int align, int compat, int demand, int forbid, int allow)
{
	m_Name=_strdup(name);									// save name 
	m_Size=size;											// init the rest
	m_Align=2;
	m_Compat=compat;
	m_Demand=demand;
	m_Forbid=forbid;
	m_Allow=allow;
	m_pMembers=NULL;										// except members (basic type)
	m_Dimensions=0;											// and array info
	m_Min=0;
	m_Max=0;
	m_Step=0;
	m_Dim[0]=m_Dim[1]=m_Dim[2]=m_Dim[3]=0;
}

//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CType::~CType()
{
	if(m_Name) free(m_Name);								// delete name (members will be deleted when label tree is destroyed)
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
	m_Compat=pSource->m_Compat;
	m_Demand=pSource->m_Demand;
	m_Forbid=pSource->m_Forbid;
	m_Allow=pSource->m_Allow;
	m_pMembers=pSource->m_pMembers;							// share list of members
	m_Dimensions=pSource->m_Dimensions;
	m_Dim[0]=pSource->m_Dim[0];
	m_Dim[1]=pSource->m_Dim[1];
	m_Dim[2]=pSource->m_Dim[2];
	m_Dim[3]=pSource->m_Dim[3];
	m_Min=pSource->m_Min;
	m_Max=pSource->m_Max;
	m_Step=pSource->m_Step;
	
	return this;
}

//--------------------------------------------------------
// Check if type is compatible with another (this is destination, pType is source)
// ----------------------------------------
// Flag precedence: allow > forbid (source) > forbid (destination) > demand  
//
// -1 = cannot answer
// 00 = same type
// 01 = flag warning
// 02 = size too big
// 04 = alignment differs
// 08 = 
// 10 = demanded flags absent
// 20 = forbidden flags present
// 40 = size too small (data loss)
// 80 = array/struct mismatch
//--------------------------------------------------------
int CType::Compat(CType* pType)
{
	int flags=0;
	CChain *pDest,*pSource;

	if(pType==this) return 0;								// same type
	if(pType==NULL) return -1;								// no answer possible

	if(pType->m_Align!=m_Align) flags|=0x04;				// different alignment

//	if((pType->m_Compat)&&((pType->m_Compat&m_Allow)==0))	// no flags in source, or allowed flag set in source ?
	if((pType->m_Allow&m_Compat)==0)							// compat flag listed as allowed in source ?
	{														// no: check further
		if(pType->m_Compat&m_Forbid) flags|=0x20;			// forbidden flags are set in source
		if(pType->m_Forbid&m_Compat) flags|=0x20;			// forbidden flags are set in destination
		if((pType->m_Demand&m_Demand)!=m_Demand) flags|=0x10;	// demanded flags are not set
	}

	if((pType->m_Size>0)&&(pType->m_Size<m_Size)) flags|=0x02;	// recipient is bigger: warning
	if((m_Size>0)&&(pType->m_Size>m_Size)) flags|=0x40;		// recipient is smaller: data loss

	if((pType->m_pMembers&&!m_pMembers)||(!pType->m_pMembers&&m_pMembers)) flags|=0x80;	// structure mismatch
	if((pType->m_Dimensions&&!m_Dimensions)||(!pType->m_Dimensions&&m_Dimensions)) flags|=0x80; // array mismatch

	if(pType->m_pMembers&&m_pMembers)						// both are structure/union
	{
		for(pDest=m_pMembers,pSource=pType->m_pMembers;pDest&&pSource;pDest=pDest->m_pNext,pSource=pSource->m_pNext)
		{
			if((!pDest->m_pLabel)||(!pDest->m_pLabel->m_pType)||(!pSource->m_pLabel)||(!pSource->m_pLabel->m_pType)) continue; // cannot answer
			flags|=pDest->m_pLabel->m_pType->Compat(pSource->m_pLabel->m_pType);	// check member type compatibility
		}
		if(pDest||pSource) flags|=0x80;						// different number of members
	}
	return flags;
}

//--------------------------------------------------------
// Check compatibility with external flags (this is destination, flags are source)
//--------------------------------------------------------
int CType::Compat(int LabFlags, int LabSize, int Ignore)
{
	int flags=0;

	if(LabFlags&&((LabFlags&m_Allow)==0))					// no flags in source, or allowed flag set in source ?
	{														// no: check further
		if(LabFlags&m_Forbid) flags|=0x20;					// forbidden flags are set in source (cannot check reciprocity)
		if((LabFlags&(m_Demand&~Ignore))!=(m_Demand&~Ignore)) flags|=0x10;			// required flags are not set
	}

	if((LabSize>0)&&(LabSize<m_Size)) flags|=0x02;			// recipient is bigger: warning
	if((m_Size>0)&&(LabSize>m_Size)) flags|=0x40;			// recipient is smaller: data loss

	return flags;
}

//--------------------------------------------------------
// Check if value is in range
//--------------------------------------------------------
int CType::Validate(int val)
{
	if(m_Step==0) return 1;										// not checkable (limits not set)

	if(m_Step>0)												// check integer
	{
		if(m_Min<m_Max)
		{
			if((val<m_Min)||(val>=m_Max)) return 0;				// out of range
			if((val-m_Min)%m_Step!=0) return 0;					// not on a step
		}
		else
		{
			if((val<m_Max)||(val>=m_Min)) return 0;				// out of range
			if((m_Min-val)%m_Step!=0) return 0;					// not on a step
		}
	}
	else														// check flags
	{
		if(m_Min<m_Max)
		{
			if((val<m_Min)||(val>=m_Max)) return 0;				// out of range
		}
		else
		{
			if((val<m_Max)||(val>=m_Min)) return 0;				// out of range
		}
		if(val&~(-m_Step))	return 0;							// illegal bit set
	}
	return 1;													// ok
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
// CChain class
///////////////////////////////////////////////////////////
// Implements a chain of CChain objects. Each points to a label or to a string, depending on the type of chain
// It can also be a chain of chains, but the Find function does not search this type.
// Optionally, an interger value can be included in the payload

//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CChain::CChain()
{
	m_pNext=NULL;
	m_pLabel=NULL;
	m_Name=NULL;
	m_pChain=NULL;
	m_Option=0;
}

//--------------------------------------------------------
// Constructor inserting in front of (sub)chain
//--------------------------------------------------------
CChain::CChain(CLabel* pLab, CChain* pNxt, int optional)
{
	m_pNext=pNxt;
	m_pLabel=pLab;
	m_Name=NULL;
	m_pChain=NULL;
	m_Option=optional;
}

//--------------------------------------------------------
// Constructor with name instead of label
//--------------------------------------------------------
CChain::CChain(char* name, CChain* pNxt, int optional)
{
	m_pNext=pNxt;
	m_Name=name;
	m_pLabel=NULL;
	m_pChain=NULL;
	m_Option=optional;
}


//--------------------------------------------------------
// Copy an existing chain (of labels or strings)
//--------------------------------------------------------
CChain::CChain(CChain* pChain)
{
	CChain* pNew;
	CChain* pOld=this;

	m_pNext=NULL;
	m_pLabel=NULL;
	m_pChain=NULL;										// don't copy parallel chains		

	for(;pChain;pChain=pChain->m_pNext)
	{
		if(pChain->m_pLabel)
			pNew=new CChain(pChain->m_pLabel);
		else if(pChain->m_Name)
			pNew=new CChain(pChain->m_Name);
		else break;										// should never happen
		m_Option=pChain->m_Option;
		
		pOld->m_pNext=pNew;
		pOld=pNew;
	}
}

//--------------------------------------------------------
// Empty payload, prior to destruction	
//--------------------------------------------------------
void CChain::Purge(int what)							// what: flags. 0x01=delete names, 0x02=delete labels
{
	if(m_pNext) m_pNext->Purge(what);
	if(m_pChain) m_pChain->Purge(what);

	if((m_Name)&&(what&0x01)) free(m_Name);
	if((m_pLabel)&&(what&0x02)) free(m_pLabel);
}

//--------------------------------------------------------
// Destructor
//--------------------------------------------------------
CChain::~CChain()
{
	if(m_pNext) delete (m_pNext);
	if(m_pChain) delete (m_pChain);
}

//--------------------------------------------------------
// Add link to chain. Where: 0=at start, -1=at end, 1=alphabetic no duplicate, 2=alphabetic duplicate ok
//--------------------------------------------------------
CChain* CChain::Add(CLabel* pLab, int where, int optional)
{
	int b;

	if((pLab==NULL)||(pLab->m_Name==NULL)) return this;			// sanity check

	if(where==0)												// at start
	{
		return new CChain(pLab,this,optional);					// return new start of chain
	}
	else if(where==-1)											// at end
	{
		if(m_pNext!=NULL)										// move to end
			m_pNext->Add(pLab,where,optional);					// next link
		else
			m_pNext=new CChain(pLab,NULL,optional);				// add here, with no more links
	}
	else if(where<=2)											// in aphanumric order
	{
		if(m_pLabel!=NULL)
		{
			b=strcmp(pLab->m_Name,m_pLabel->m_Name);			// compare with existing name

			if((b==0)&&(where==1)) return this;					// no duplicates allowed: do not insert
			
			if((m_pNext==NULL)||(b>=0))
				m_pNext=new CChain(pLab,m_pNext,optional);		// insert here, keep rest of chain if any
			else	
				m_pNext->Add(pLab,where,optional);				// keep walking the chain
		}
	}
	return this;												// return start of chain
}

//--------------------------------------------------------
// Static version that can be called with a NULL ptr
//--------------------------------------------------------
CChain* CChain::Add(CLabel* pLab, CChain* Ptr, int where, int optional)
{
	if(Ptr==NULL)												// empty chain
		return new CChain(pLab);								// create new chain
	else
		return Ptr->Add(pLab,where,optional);					// add to existing chain
}

//--------------------------------------------------------
// Ditto with a string passed instead of a label
//--------------------------------------------------------
CChain* CChain::Add(char* name, int where, int optional)
{
	int b;

	if((name==NULL)||(name[0]==0)) return this;					// sanity check

	if(where==0)												// at start
	{
		return new CChain(name,this,optional);					// return new start of chain
	}
	else if(where==-1)											// at end
	{
		if(m_pNext!=NULL)										// move to end
			m_pNext->Add(name,where,optional);					// next link
		else
			m_pNext=new CChain(name,NULL,optional);				// add here, with no more links
	}
	else if(where<=2)											// in aphanumric order
	{
		if(m_Name!=NULL)
		{
			b=strcmp(name,m_Name);								// compare with existing name

			if((b==0)&&(where==1)) return this;					// no duplicates allowed: do not insert
			
			if((m_pNext==NULL)||(b>=0))
				m_pNext=new CChain(name,m_pNext,optional);		// insert here, keep rest of chain if any
			else	
				m_pNext->Add(name,where,optional);				// keep walking the chain
		}
		else
			m_Name=_strdup(name);								// save name 
	}
	return this;												// return start of chain
}

//--------------------------------------------------------
// Static version
//--------------------------------------------------------
CChain* CChain::Add(char* name, CChain* Ptr, int where, int optional)
{
	if(Ptr==NULL)												// empty chain
		return new CChain(name,NULL,optional);					// create new chain
	else
		return Ptr->Add(name,where,optional);					// add to existing chain
}

//--------------------------------------------------------
// Remove link from chain
//--------------------------------------------------------
void CChain::Remove(STR name, CChain** ppParent, int Purge, int Nb)
{
	if((name==NULL)||(ppParent==NULL)) return;					// sanity check

	if(m_pLabel&&(strcmp(m_pLabel->m_Name,name)==0))			// found matching label name	
	{
		if(Nb>0)												// occurence not reached
		{
			if(m_pNext) m_pNext->Remove(name,&m_pNext,Purge,Nb-1);	// keep looking
			return;
		}
		*ppParent=m_pNext;										// connect parent to child (skip this one)
		if((Nb<0)&&(m_pNext))									// flag: remove all occurence
			m_pNext->Remove(name,ppParent,Purge,Nb);			// recursive call
		m_pNext=NULL;											// so there is no cascade deletion
		if(Purge&0x02)											// if requested
		{
			delete (m_pLabel);									// delete payload
			m_pLabel=NULL;										// clear ptr
		}
		delete(this);											// delete current link
		return;
	}

	if(m_Name&&(strcmp(m_Name,name)==0)) 						// string found
	{
		if(Nb>0)												// occurence not reached
		{
			if(m_pNext) m_pNext->Remove(name,&m_pNext,Purge,Nb-1);	// keep looking
			return;
		}
		*ppParent=m_pNext;										// connect parent to child (skip this one)
		if((Nb<0)&&(m_pNext))									// flag: remove all occurence
			m_pNext->Remove(name,ppParent,Purge,Nb);			// recursive call
		m_pNext=NULL;											// so there is no cascade deletion
		if(Purge&0x01)											// if requested
		{
			delete (m_Name);									// delete payload
			m_Name=NULL;										// clear ptr
		}
		delete(this);											// delete current link
		return;
	}

	if(m_pNext) m_pNext->Remove(name,&m_pNext,Purge,Nb);		// keep looking
}


//--------------------------------------------------------
// Add a parallel chain
//--------------------------------------------------------
CChain* CChain::AddChain()
{
	CChain* pChain;

	for(pChain=this;pChain->m_pChain!=NULL;pChain=pChain->m_pChain);	// walk to end of chain

	pChain->m_pChain=new CChain();								// add new link

	return pChain->m_pChain;									// return start of new chain
}

//--------------------------------------------------------
// Static version
//--------------------------------------------------------
CChain* CChain::AddChain(CChain* Ptr)
{
	if(Ptr==NULL)												// no chain yet
		return new CChain();									// create new empty chain

	return Ptr->AddChain();										// add new chain to it
}

//--------------------------------------------------------
// Find a label by name in the chain
//--------------------------------------------------------
CLabel* CChain::Find(STR name)
{
	if(name==NULL) return NULL;

	if(m_pLabel&&(strcmp(m_pLabel->m_Name,name)==0)) return m_pLabel;	// found
	if(m_Name&&(strcmp(m_Name,name)==0)) return (CLabel*)0x0001;	// string found

	if(m_pNext) return m_pNext->Find(name);						// next one

	return  NULL;												// not found
}

//--------------------------------------------------------
// Static version that can be called with a NULL ptr
//--------------------------------------------------------
CLabel* CChain::Find(STR name, CChain* Ptr)
{
	if(Ptr==NULL) return NULL;
	else return Ptr->Find(name);
}

//--------------------------------------------------------
// Return chain length
//--------------------------------------------------------
int CChain::Length(int i)
{
	if(m_pNext) return m_pNext->Length(i+1);
	else return i+1;
}


