#include <iostream.h>
#include <stdio.h>
#include <fstream.h>
#include <string.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Class.h"
#include "Source.h"
#include "Parser.h"
#include "Macros.h"
#include "Symbols.h"
#include "Logfile.h"

extern CSymbols g_Symbols;

//////////////////////////////////////////////////////////
// CLogfile class. Handles the log file
//////////////////////////////////////////////////////////
//--------------------------------------------------------
// Default constructor
//--------------------------------------------------------
CLogfile::CLogfile()
{
	m_ErrLevel=ERR_ENDLINE;
	m_WarnLevel=ERR_BENIGN;
	m_FatalLevel=ERR_FATAL;
	m_ErrCount=0;
	m_ErrMax=100;
}

//--------------------------------------------------------
// Constructor, with file name
//--------------------------------------------------------
CLogfile::CLogfile(char* filename)
{
	m_ErrLevel=ERR_ENDLINE;
	m_WarnLevel=ERR_BENIGN;
	m_ErrCount=0;
	m_ErrMax=100;

	if((m_File)&&(m_File.is_open())) m_File.close();

	m_File.open(filename,ios::out);
	if(!m_File)
	{
		cout << "Cannot open log file:" << filename << "\n";
		return;
	}
}


//--------------------------------------------------------
// Opens the file (if created with default constructor)
//--------------------------------------------------------
int CLogfile::Open(char* filename,int append)
{
	if((m_File)&&(m_File.is_open())) m_File.close();

	if(append)
		m_File.open(filename,ios::app);								// open in append mode
	else
		m_File.open(filename,ios::out);								// open afresh

	if(!m_File)
	{
		cout << "Cannot open log file:" << filename << "\n";
		return 1;
	}
	return 0;
}

//--------------------------------------------------------
// Issues error message
//--------------------------------------------------------
void CLogfile::Error(STR message, int level, int pass)
{
	char buffer[80];
	CChain* pChain;

	if((level>m_WarnLevel)&&(((pass&0x01)&&(g_Symbols.Pass<2))||((pass&0x02)&&(g_Symbols.Pass>1))))
	{
		for(pChain=&m_Ignored;pChain!=NULL;pChain=pChain->m_pNext)	// checked if message was suppressed
		{
			if((pChain->m_Name)&&(strstr(message,pChain->m_Name))) return;
		}
		if(level>m_ErrLevel)										// announce either error or warning
		{
			m_File.write("Error: ",7);
			m_ErrCount++;											// count total errors
		}
		else
		{
			m_File.write("Warning: ",9);
			m_WarnCount++;											// count total warnings
		}
		m_File.write(message,strlen(message));						// error message

		if(g_Symbols.pSource)
		{
			m_File.write("\nIn file '",10);							// position in file
			m_File.write(g_Symbols.pSource->m_Filename,strlen(g_Symbols.pSource->m_Filename));	// file name
			m_File.write("' line",6);
			sprintf(buffer," %d ",g_Symbols.pSource->m_LineNb);		// encode line number
			m_File.write(buffer,strlen(buffer));
			cout << g_Symbols.pSource->m_Filename << ":@" << buffer << ":";	// on screen
		}

		if(g_Symbols.pCurMacro)										// if inside a macro
		{
			m_File.write(" in macro '",11);
			m_File.write(g_Symbols.pCurMacro->m_Name,strlen(g_Symbols.pCurMacro->m_Name)); // macro name
			m_File.write("' line",6);
			sprintf(buffer," %d",g_Symbols.pCurMacro->m_LineNb);
			m_File.write(buffer,strlen(buffer));					// macro body line
		}

		m_File.put('\n');
		cout << message << "\n";

		if(g_Symbols.CurLine)
		{
			m_File.write(g_Symbols.CurLine,strlen(g_Symbols.CurLine));	// the offending line
			m_File.put('\n');
			m_File.put('\n');
			cout << g_Symbols.CurLine << "\n\n";
		}
	}

	if(level>m_FatalLevel)											// fatal error: abort
		throw level;

	if(m_ErrCount>m_ErrMax)											// abort if too many errors
	{
		m_File.write("Too many errors, aborting",25);
		m_File.put('\n');
		cout << "Too many error, aborting\n";
	//	m_ErrCount=0;												// so it won't happen again
		throw m_FatalLevel;
	}
}

//--------------------------------------------------------
// Issues comment
//--------------------------------------------------------
void CLogfile::Comment(STR message)
{		
		m_File.write(message,strlen(message));						// error message
		m_File.put('\n');
		cout << message << "\n";
}

//--------------------------------------------------------
// Final reports
//--------------------------------------------------------
int CLogfile::Report()
{
	char buffer[80];

	sprintf(buffer,"Completed with %d warnings and %d errors",m_WarnCount,m_ErrCount);		// encode number of errors
	m_File.write(buffer,strlen(buffer));							// message
	m_File.put('\n');
	cout << buffer << "\n";

	m_File.write("(c) 2025 Thierry Nouspikel\n",27);

	return m_ErrCount;
}
