#include <iostream.h>
#include <fstream.h>
#include <malloc.h>
#include <string.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Class.h"
#include "Macros.h"
#include "Source.h"
#include "TMS9900.h"
#include "Engine.h"
#include "Objectfile.h"
#include "Logfile.h"
#include "Listfile.h"
#include "Symbols.h"
#include "Script.h"


// Globals
			
CSymbols g_Symbols;				// Symbol repository (must appear before g_Engine)
CEngine g_Engine;				// Command handler
CTMS9900 g_Assm99;				// TMS9900 language 
CObjectfile g_Output;			// Output tagged-object file 
CLogfile g_Log;					// Output log file
CListfile g_List;				// Output list file

//--------------------------------------------------------
// Main entry point from command line
//--------------------------------------------------------
main(int argc, char* argv[])
{
	int errs;

		
/*/ Simulate command line for debug purposes
// ----------------------------------------
	char s0[]="testlinker.s";
	char s1[]="testlinker.o";
	char s2[]="Page3.spt";
	char s3[]="-l";
	char s4[]="Memory.o";
	char s5[]="-o";
	char s6[]="Memory.ea5";

	argv[1]=s0;											
	argv[2]=s1;
	//argv[3]=s5;
	//argv[4]=s6;
	//argv[5]=s5;
	//argv[6]=s6;

	argc=2;
/*/

	g_Log.Open("Errors.log");								// open default log file

	if(argc<2)												// called from debugger
	{
		cout << "Syntax: assm9tn9.exe sourcefile outputfile (logfile) (listfile)";
		cout << "Or: assm9tn9.exe -s scriptfile";
		g_List.Open("Test.lst");							// TEST MODE
		CScript Script("Test.spt");
		Script.Run();
		cout << "Exit test mode";
		return 0;
	}

	if(argc<2)
	{
		g_Log.Error("Command line: not enough arguments",ERR_FATAL);
		cout << "Syntax: assm9tn9.exe sourcefile (outputfile) (logfile) (listfile)";
		cout << "Or: assm9tn9.exe -s scriptfile";
		return 1;
	}

	if(strcmp(argv[1],"-s")==0)								// script file provided
	{			
		CScript Script(argv[2]);							// open script file
		Script.Run();										// execute
		cout << "Done with script\n";
		return 0;											// done
	}

	// No script, get filenames from command line

	g_Symbols.Init();										// reset existing tables
  	g_Engine.Init();										// init syntax engine		
	if(argc>3)												// use dedicated log file
    {
      	g_Log.Open(argv[3]);								// this also closes the default log file opened above
    }
	if(argc>4)												// use dedicated list file
    {
      	g_List.Open(argv[4]);								// open list file
    }
	if(argc>2)
		g_Output.Open(argv[2]);								// open tagged-object output file
	else
		g_Output.Open("Output.o");							// default name

	g_Engine.Parse(NULL,argv[1]);							// do pass 1
	g_Engine.Reset();										// prepare for pass 2
	g_Symbols.SetPass(2);

	g_Output.Header();										// output object file header (segment table)
	g_Engine.Parse(NULL,argv[1]);							// do pass 2
	g_Output.Footer();										// output symbol table and final line
	g_Output.Close();										// done
	errs=g_Log.Report();									// report # of errors

    if(argc>3)
	{
		g_Log.Open("Errors.log",1);							// back to default log file in append mode
	}
	cout << "Done with assembly\n";

	return errs;
}

// TODO: VSBW   DATA WREG2,VSBW1   Warning: Incompatible data types, cannot initialize when BYTE[32] instead of DATA[16]. Not when called from Bug99 !