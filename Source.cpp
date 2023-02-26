#include <iostream.h>
#include <fstream.h>
#include <string.h>
#include <malloc.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Source.h"


/////////////////////////////////////////////////////////////////////////////////////
// CSourcefile class. Handles the source file
/////////////////////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------------
// Default constructor
//----------------------------------------------------------------------------------
CSourcefile::CSourcefile()
{
	m_Filename=NULL;
	m_LineNb=0;
}

//----------------------------------------------------------------------------------
// Constructor, with file name
//----------------------------------------------------------------------------------
CSourcefile::CSourcefile(char* filename)
{
	m_File.open(filename,ios::nocreate);
	if(!m_File)
	{
		cout << "Cannot open source file:" << filename << "\n";
		return;
	}
	m_Filename=_strdup(filename);
}


//----------------------------------------------------------------------------------
// Destructor
//----------------------------------------------------------------------------------
CSourcefile::~CSourcefile()
{
	if(m_Filename) free(m_Filename);
}

//----------------------------------------------------------------------------------
// Opens the file (if created with default constructor)
//----------------------------------------------------------------------------------
int CSourcefile::Open(char* filename)
{
	m_File.open(filename,ios::nocreate);
	if(!m_File)
	{
		cout << "Cannot open script file:" << filename << "\n";
		return 0;
	}
	m_Filename=_strdup(filename);
	return 1;
}


//--------------------------------------------------------
// Return one line at a time (without the final \n)
//--------------------------------------------------------
STR CSourcefile::NextLine()
{
	char buffer[1001];

	if(m_File.eof()) return NULL;							// done with file

	m_File.getline(buffer,1000);							// get line from file, strips the ;
	m_LineNb++;

	return _strdup(buffer);
}
