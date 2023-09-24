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
#include "Symbols.h"
#include "Script.h"



// Globals
			
CSymbols g_Symbols;				// Symbol repository (must appear before g_Engine)
CEngine g_Engine;				// Command handler
CTMS9900 g_Assm99;				// TMS9900 language 
CObjectfile g_Output;			// Output tagged-object file 
CLogfile g_Log;					// Output log file



/*
void DeleteLabel(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		delete (CLabel*)(pNode->payload);
}
void DeleteType(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		delete (CType*)(pNode->payload);
}
void DeleteSegment(CAVLnode* pNode, int i)
{
	if(pNode->payload)
		delete (CSegment*)(pNode->payload);
}
*/

main(int argc, char *argv[])
{
	char Line[257];
	CMacro Mac1;

/*	CAVLtree myTree(1);
	CAVLnode* pNode=0;

	int Test[]={0,1,2,3,4,5,6,7,8,9};
	char* t1="AB\000";	
	char* t2="AC\000";	
	char* t3="C\000";	
	char* t4="CA\000";	
	char* t5="CBB\000";	
	char* t6="Dfour\000";

	char* Test2[]={"Aone","Btwo","Cthree","Dfour","Efive","Fsix","gseven","height","inine","jten"};
	int Val2[]={0,1,2,3,4,5,6,7,8,9,10};

	myTree.create_balanced((PTR*)Test2,(PTR*)Val2,0,9);
	myTree.show();

	pNode=myTree.find((PTR)t6);
	if(pNode==NULL)
		cout << "\nnot found";
	else
		cout << "\nfound: " << pNode->payload << "=" << pNode->key;

	cin.getline(Line+1,255);					// grab one line
*/
	
/*	pRoot=myTree.insert((PTR)&t1,(PTR)1);
	pRoot=myTree.insert((PTR)&t2,(PTR)2);
	pRoot=myTree.insert((PTR)&t3,(PTR)3);
	pRoot=myTree.insert((PTR)&t4,(PTR)4);
	pRoot=myTree.insert((PTR)&t5,(PTR)5);
	pRoot=myTree.insert((PTR)&t6,(PTR)6);*/

//	myTree.create_balanced(Test,0,9);
/*	pRoot=myTree.insert(PTR)1);
	pRoot=myTree.insert((PTR)2);
	pRoot=myTree.insert((PTR)3);
	pRoot=myTree.insert((PTR)4);
	pRoot=myTree.insert((PTR)5);
	pRoot=myTree.insert((PTR)6);
	pRoot=myTree.insert((PTR)7);
	pRoot=myTree.insert((PTR)8);*/
/*	myTree.preorder();
		 cout << "\n";
	myTree.inorder();
		 cout << "\n";
	myTree.postorder();
		 cout << "\n";
	cout << myTree.height();
	cin.getline(Line+1,255);					// grab one line
*/
//	g_Symbols.Labels.insert((PTR)"TEST",(PTR)0x2000);
/*
	Mac1.Declare("TEST","2-5+ <R3,R4>");
	Mac1.AppendLine("     ALIAS @TEST  ;comment\n");
	Mac1.AppendLine("TEST TYPEDEF\n");
	Mac1.AppendLine("     SIZE 4\n");
	Mac1.AppendLine("     DEMAND 0x88\n");

	Mac1.Invoke("TEST","R1,R2");
*/
/*
	pLine=Mac1.NextLine();
	free(pLine);
	pLine=Mac1.NextLine();
	free(pLine);
	pLine=Mac1.NextLine();
	free(pLine);
	pLine=Mac1.NextLine();
	free(pLine);
*/
/*	// Create default aliases
	STR Aliases[]={"NOP","R0","R1","R10","R11","R12","R13","R14","R15","R2","R3","R4","R5","R6","R7","R8","R9","RT","TEXT"};
	STR Aliasvals[]={"DATA >1000","0","1","10","11","12","13","14","15","2","3","4","5","6","7","8","9","DATA >045B","CHAR[]"};
	g_Symbols.Aliases.m_KeyType=1;
	g_Symbols.Aliases.create_balanced((STR*)&Aliases,(PTR*)&Aliasvals,0,16);

	// Create default data types
	CType* pType;
	pType=new CType("DATA",2,2);
	g_Symbols.Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("BYTE",1,1);
	g_Symbols.Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("CHAR",1,1,TF_TEXT,TF_NUM);
	g_Symbols.Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("WORD",2,2,TF_NUM,TF_SIGNED|TF_TEXT);
	g_Symbols.Types.insert(pType->m_Name,(PTR)pType);
	pType=new CType("INT",2,2,TF_NUM|TF_SIGNED,TF_TEXT);
	g_Symbols.Types.insert(pType->m_Name,(PTR)pType);

	// Create default segments
	CSegment* pSeg;
	g_Symbols.pCurSeg=pSeg=new CSegment("$PSEG",SF_PSEG,SN_PSEG);
	g_Symbols.Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$DATA",SF_DSEG,SN_DATA);
	g_Symbols.Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$BLANK",SF_CSEG,SN_BLANK);
	g_Symbols.Segments.insert(pSeg->m_Name,(PTR)pSeg);
	pSeg=new CSegment("$AORG",SF_AORG,SN_AORG);
	g_Symbols.Segments.insert(pSeg->m_Name,(PTR)pSeg);
*/
//	g_Engine.Parse(&Mac1,NULL);

	g_Log.Open("Errors.log");
	g_Log.m_WarnLevel=-1;

	CScript Script("Test.spt");
	Script.Run();

	return 0;

	g_Symbols.Init();
	g_Output.Open("Test.o");				// TODO: grab file names from command line
	g_Log.Open("Test.txt");					// TODO: use default filename "Log.txt" if none provided

	g_Engine.Parse(NULL,"Test.s");				// pass 1
	g_Engine.Reset();		
	g_Symbols.SetPass(2);

	g_Output.Header();
	g_Engine.Parse(NULL,"Test.s");				// pass 2
	g_Output.Footer();

	cout << "Done";
//	g_Symbols.Labels.TravelTree(DeleteLabel,0);
//	g_Symbols.Types.TravelTree(DeleteType,0);
//	g_Symbols.Segments.TravelTree(DeleteSegment,0);

	cin.getline(Line+1,255);					// grab one line
	return 0;
}

/*
class CLabel
{
	STR m_Name;					// label name
	int m_Value;				// label value
	CType* m_pType;				// ptr to data type
	int m_Size;					// total size if union/structure/object
	int m_Flags;				// array/union/structure/object
	CLabel* m_pMembers;			// pointer to first member (which points to next till NULL)
};

class SType
{
	STR m_Name;					// data type name
	int m_Align;				// alignment 1,2,4,etc.
	int m_Size;					// size in bytes (0=variable)
	int m_Demand;				// flags required for type compatibility
	int m_Reject;				// incompatible flags
	int m_Tolerate;				// flags that generate warning
}

*/
// TODO: debug STRUCT
// TODO: structure declaration, complex types (recurrence?)