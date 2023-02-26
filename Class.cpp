#include <string.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"

//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CClass::CClass()
{
	m_Name=NULL;
	m_Flags=0;
	m_Heritance=0;
	m_pBaseClass=NULL;
}


//--------------------------------------------------------
// Constructor with name
//--------------------------------------------------------
CClass::CClass(STR name)
{
	m_Name=_strdup(name);									// save name
	m_Flags=0;
	m_Heritance=0;
	m_pBaseClass=NULL;
}
