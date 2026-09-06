#include <iostream.h>
#include <fstream.h>
#include <string.h>
#include <malloc.h>
#include <stdio.h>
#include <process.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"
#include "Logfile.h"
#include "Listfile.h"
#include "Objectfile.h"
#include "Engine.h"
#include "Script.h"

extern CLogfile g_Log;
extern CSymbols g_Symbols;
extern CObjectfile g_Output;
extern CEngine g_Engine;
extern CListfile g_List;

/////////////////////////////////////////////////////////////////////////////////////
// CSourcefile class. Handles the script file
/////////////////////////////////////////////////////////////////////////////////////
//----------------------------------------------------------------------------------
// Default constructor
//----------------------------------------------------------------------------------
CScript::CScript()
{

}

//----------------------------------------------------------------------------------
// Constructor, with file name
//----------------------------------------------------------------------------------
CScript::CScript(STR filename)
{
	m_File.open(filename,ios::nocreate);
	if(!m_File)
	{
        g_Log.Error("Cannot open script file",ERR_FATAL);
	}
}

//----------------------------------------------------------------------------------
// Opens the file (if created with default constructor)
//----------------------------------------------------------------------------------
int CScript::Open(STR filename)
{
	m_File.open(filename,ios::nocreate);
	if(!m_File)
	{
        g_Log.Error("Cannot open script file",ERR_FATAL);
		return 1;
	}
    return 0;
}

//----------------------------------------------------------------------------------
// Parse and execute script commands
//----------------------------------------------------------------------------------
int CScript::Run()
{
    STR cmd=NULL;

    char line[1001];
	STR pLine;
	int res=0;
             
	if(!m_File) return 0;										// safety check

	while(!m_File.eof())
	{
		try
		{
			m_File.getline(line,1000);							// get line from file, strips the endmark
			pLine=line;											// current character pointer
			g_Log.Comment(line);								// log command line

			if(line[0]=='*') continue;							// comment line
			if(cmd) free(cmd);
			cmd=GrabLabel(&pLine);								// get command
			if((!cmd)||(!cmd[0]))continue;                      // empty line

			if(strcmp(cmd,"ASSM")==0) res=Assm(&pLine);
			else if(strcmp(cmd,"COMP")==0) Comp(&pLine);
			else if(strcmp(cmd,"CMD")==0) Cmd(&pLine);
			else
			{
				g_Log.Error("Unknown script command",ERR_ENDLINE);
			}
			if(cmd) free(cmd);
			cmd=NULL;
		}
		catch(int level)										// catch script error, not caught by assembler
		{
			if(level<7) continue;								// only ERR_FATAL aborts script
			return -1;
		}
	}
	return res;
}                                                  

//----------------------------------------------------------------------------------
// Assemble a file
//----------------------------------------------------------------------------------
int CScript::Assm(STR* pLine)
{
    STR source=NULL;
    STR object=NULL;
    STR logfile=NULL;
    STR listfile=NULL;
    STR temp=NULL;
	int errs;

    if(**pLine) source=GrabString(pLine);					// get filenames
    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) object=GrabString(pLine);    
    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) logfile=GrabString(pLine);    
    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) listfile=GrabLabel(pLine);

    if((!source)||(source[0]==0))							// safety check
    {
        g_Log.Error("Script ASSM: Source file name (quoted string) missing",ERR_ENDLINE);
        return 1;
    }
    if((!object)||(object[0]==0))							// no output file provided
    {														// coin one from source filename
        if(object) free(object);
        temp=_strndup(source,strchr(source,'.')-source);
        object=_strcata(temp,".o");							// change sourcefile.xxx into sourcefile.o
        free(temp);
    }

	g_Symbols.Init();										// reset existing tables
  	g_Engine.Init();										// init syntax engine		
	if(logfile)												// use dedicated log file
    {
      	g_Log.Open(logfile);								// this also closes the default log file  
    }
	if(listfile)											// use dedicated list file
    {
      	g_List.Open(listfile);								// this also closes previous file, if any 
    }
	g_Output.Open(object);									// this also closes previous file, if any

	g_Engine.Parse(NULL,source);							// do pass 1
	g_Engine.Reset();										// prepare for pass 2
	g_Symbols.SetPass(2);

	g_Output.Header();										// output object file header (segment table)
	g_Engine.Parse(NULL,source);							// do pass 2
	g_Output.Footer();										// output symbol table and final line
	g_Output.Close();										// done
	errs=g_Log.Report();									// report # of errors

    if(source) free(source);								// housekeeping
    if(object) free(object);
    if(listfile) free(logfile);
    if(logfile)
	{
		free(logfile);
		g_Log.Open("Errors.log",1);							// back to default log file in append mode
	}

    return errs;
}

//----------------------------------------------------------------------------------
// Compare 2 files
//----------------------------------------------------------------------------------
int CScript::Comp(STR* pLine)
{
    STR filename1=NULL;
    STR filename2=NULL;
    STR mode=NULL;
    STR options=NULL;
	STR exclude=NULL;
    int compmode=0,line=0;
	ifstream file1,file2;									// file objects
    char buf1[1001],buf2[1001],msg[256];                    // buffers
    int b1,b2,nbytes;

    if(**pLine) filename1=GrabString(pLine);
    if((!filename1)||(filename1[0]==0))						// safety check
    {
        g_Log.Error("Script COMP: Filename 1 (quoted string) missing",ERR_WARNING);
        return 1;
    }
    
    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) filename2=GrabString(pLine);  
    if((!filename2)||(filename2[0]==0))               
    {
        g_Log.Error("Script COMP: Filename 2 (quoted string) missing",ERR_WARNING);
        free(filename1);
        return 1;
    }

    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) mode=GrabLabel(pLine); 
    if((!mode)||(mode[0]==0)) compmode=0;
    else if(strcmp(mode,"BIN")==0) compmode=1;
    else if(strcmp(mode,"TEXT")==0) compmode=2;
    else if(strcmp(mode,"DF80")==0) compmode=3;
    else if(strcmp(mode,"TAGS")==0) compmode=4;
    else
    {
        g_Log.Error("Script COMP: Illegal comparison mode",ERR_WARNING);
        free(filename1);
        free(filename2);
        return 1;  
    }
    
    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) options=GrabString(pLine,0);
    if(**pLine) SkipSeps(pLine,", \t");
    if(**pLine) exclude=GrabString(pLine,0);

	file1.open(filename1,ios::nocreate);
	if(!file1)
	{
        g_Log.Error("Script COMP: Cannot open file 1",ERR_ENDLINE);
        if(filename1) free(filename1);                
        if(filename2) free(filename2);
        free(mode);
        if(options) free(options);
    	return 1;
    }

	file2.open(filename2,ios::nocreate);
	if(!file2)
	{
        g_Log.Error("Script COMP: Cannot open file 2",ERR_ENDLINE);
        if(filename1) free(filename1);                
        if(filename2) free(filename2);
        free(mode);
        if(options) free(options);
    	return 1;
    }

    switch(compmode)
    {
        case 1:												// binary
            for(nbytes=1;(!file1.eof())&&(!file2.eof());nbytes++)
            {
                b1=file1.get();							    // get byte from file
                b2=file2.get();
                if(b1==b2) continue;
                sprintf(msg,"Mismatch at byte %04X: %02X vs %02X",nbytes,b1,b2);           
                g_Log.Comment(msg);          
            }
            if((file1.eof())&&(!file2.eof()))
                g_Log.Comment("File 2 is longer than file 1");
            else if((file2.eof())&&(!file1.eof()))
                g_Log.Comment("File 1 is longer than file 2");
           break;
        case 2:												// text
            for(line=1;(!file1.eof())&&(!file2.eof());line++)
            {
                file1.getline(buf1,1000);					// get line from file, strips the end of line mark
                file2.getline(buf2,1000);
                if(strcmp(buf1,buf2)==0) continue;
                sprintf(msg,"Mismatch at line %d:\n%s\n%s\n\n",line,buf1,buf2);
                g_Log.Comment(msg);          
            }
            if((file1.eof())&&(!file2.eof()))
                g_Log.Comment("File 2 is longer than file 1");
            else if((file2.eof())&&(!file1.eof()))
                g_Log.Comment("File 1 is longer than file 2");
            break;
        case 3:												// DF80
            for(line=1;(!file1.eof())&&(!file2.eof());line++)
            {
                file1.getline(buf1,81);						// get line from file upto 80 chars, strips the end of line mark if any
                file2.getline(buf2,81);
                if(strcmp(buf1,buf2)==0) continue;
                sprintf(msg,"Mismatch at line %d:\n%s\n%s\n\n",line,buf1,buf2);
                g_Log.Comment(msg);          
            }
            if((file1.eof())&&(!file2.eof()))
                g_Log.Comment("File 2 is longer than file 1");
            else if((file2.eof())&&(!file1.eof()))
                g_Log.Comment("File 1 is longer than file 2");            
            break;
        case 4:												// tag by tag
			CheckTags(&file1,&file2,options,exclude);
            break;
    }

    file1.close();
    file2.close();

    free(filename1);										// housekeeping
    free(filename2);
    free(mode);
    if(options) free(options);

	return 0;
}

//----------------------------------------------------------------------------------
// Compare 2 files tag by tag	
//----------------------------------------------------------------------------------
void CScript::CheckTags(ifstream* pFile1, ifstream* pFile2, STR tocheck, STR skipped)
{
    int line1,line2,val1,val2,seg1,seg2,nbytes1=0,nbytes2=0,i,j,j1,j2,j3,where1,where2;
    int comp1=0,comp2=0;
    int psize1,psize2,check;
    char tag1,tag2;
	CAVLnode* pNode;
    char label1[] = "12345678";
    char label2[] = "12345678";
    char standard[] = "0123456789ABCDEFIMNPSTUVWXYZ:";
    char catchall[] = "9A";
	char skipdef[] = "F9AS:/#";
	char symtab[]= "3456VWXYZ";
    char address[]= "ASP";
    char stop[] = "ASP3456VWXYZ:";
    char msg[256];
	int segnb[129];

    if(!tocheck)												// grab default values
        tocheck=standard;
	if(!skipped)
		skipped=skipdef;

	for(i=0;i<129;i++)											// init segment number correspondance
		segnb[i]=-1;

    for(line1=line2=1;(!pFile1->eof())&&(!pFile2->eof());)
    {
        tag1=pFile1->get();							            // get tags
        tag2=pFile2->get();
		if((tag1<0)||(tag2<0)) break;
		where1=nbytes1++;										// remember tag position
		where2=nbytes2++;

		// Tag mismatch
		if((tag1!=tag2)&&(tag1!='0')&&(tag2!='0'))				// tag mismatch
        {		
			while((tag1=='M')&&(strchr(skipped,'/')))			// skip segment table in file 1
			{
				line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
				tag1=pFile1->get();							    // get next tag
				nbytes1++;
				if(pFile1->eof()) break;
			}
			while((tag2=='M')&&(strchr(skipped,'/')))			// skip segment table in file 2
			{
				line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
				tag2=pFile2->get();							    // get next tag
				nbytes2++;
				if(pFile2->eof()) break;
			}
			if((tag1!=tag2)&&(strchr(skipped,'/'))&&(strchr(symtab,tag1))&&(!strchr(symtab,tag2))) // file 1 reached symbol table before file 2
			{
				while(!strchr(symtab,tag2))						// skip file 2 until it reaches symbol table
				{
					line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
					tag2=pFile2->get();							   // get next tag
					nbytes2++;
					if(pFile2->eof()) break;
				}
			}
			if((tag1!=tag2)&&(strchr(skipped,'/'))&&(strchr(symtab,tag2))&&(!strchr(symtab,tag1))) // file 2 reached symbol table before file 1
			{
				while(!strchr(symtab,tag1))						// skip file 1 until it reaches symbol table
				{
					line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
					tag1=pFile1->get();							   // get next tag
					nbytes1++;
					if(pFile1->eof()) break;
				}
			}
			if((tag1!=tag2)&&(strchr(address,tag1))&&strchr(skipped,'#'))
			{
				if((tag1=='A')&&(psize2==0))					// file 2 has no PSEG
				{
					while((tag1=='A')||(!strchr(stop,tag1)))	// skip PSEG section in file 1
					{
						line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
						tag1=pFile1->get();							    // get next tag
						nbytes1++;
						if(pFile1->eof()) break;				// eof
					}
					pFile1->putback(tag1);						// we need to recheck these
					pFile2->putback(tag2);
					continue;									// check again, from beginning
				}
				else if((tag1=='S')&&(segnb[0]<0))				// file 2 has no $DATA
				{
					while((tag1=='S')||(!strchr(stop,tag1)))	// skip $DATA segment in file 1
					{
						line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
						tag1=pFile1->get();							    // get next tag
						nbytes1++;
						if(pFile1->eof()) break;				// eof
					}
					pFile1->putback(tag1);						
					pFile2->putback(tag2);
					continue;									
				}
				else if(tag1=='P')
				{
					while(tag1=='P')
					{
						val1=GetValue(pFile1,comp1);			// skip value
						seg1=GetValue(pFile1,comp1)&0x7F;		// get segment number
						if(segnb[seg1]>=0) break;				// this segment is present in file 2 
						tag1=pFile1->get();						// get next tag
						nbytes1++;
						if(pFile1->eof()) break;
						while(!strchr(stop,tag1))				// skip segment in file 1
						{
							line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
							tag1=pFile1->get();					// get next tag
							nbytes1++;
							if(pFile1->eof()) break;
						}
					}
					pFile1->putback(tag1);						
					pFile2->putback(tag2);
					continue;									
				}
			}
			else if((tag1!=tag2)&&(strchr(address,tag2))&&strchr(skipped,'#'))
			{
				if((tag2=='A')&&(psize1==0))					// file 1 has no PSEG
				{
					while((tag2=='A')||(!strchr(stop,tag2)))	// skip PSEG section in file 2
					{
						line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
						tag2=pFile2->get();							    // get next tag
						nbytes2++;
						if(pFile2->eof()) break;
					}
					pFile1->putback(tag1);						
					pFile2->putback(tag2);
					continue;									
				}
				else if((tag2=='S')&&(segnb[0]<0))				// file 1 has no $DATA
				{
					while((tag2=='S')||(!strchr(stop,tag2)))	// skip $DATA segment in file 2
					{
						line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
						tag2=pFile1->get();							    // get next tag
						nbytes2++;
						if(pFile2->eof()) break;
					}
					pFile1->putback(tag1);						
					pFile2->putback(tag2);
					continue;									
				}
				else if(tag2=='P')
				{
					while(tag2=='P')
					{
						val2=GetValue(pFile2,comp2);			// skip value
						seg2=GetValue(pFile2,comp2)&0x7F;		// get segment number
						for(i=0;(i<129)&&(segnb[i]!=seg2);i++);	// see if this segment is in file 1
						if(i<129) break;						// this segment is present in file 1 
						tag2=pFile2->get();						// get next tag
						nbytes2++;
						if(pFile2->eof()) break;
						while(!strchr(stop,tag2))				// skip segment in file 2
						{
							line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
							tag2=pFile2->get();					// get next tag
							nbytes2++;
							if(pFile2->eof()) break;
						}
					}
					pFile1->putback(tag1);						
					pFile2->putback(tag2);
					continue;									
				}
			}

			if(tag1!=tag2)										// must recheck as skipping may have fixed it
			{
				sprintf(msg,"Tag mismatch: %c vs %c\nLine %d, byte %d | line %d, byte %d\n",tag1,tag2,line1,where1,line2,where2);
				if(strchr(skipped,tag1))								// tags to skip in case of mismatch
				{
					line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
					if(strchr(skipped,tag2))						// skip both ?
						line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
					else
					{
						pFile2->putback(tag2);						// no: use this one next time
						nbytes2--;
					}
				}
				else if(strchr(skipped,tag2))
				{
					line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
					if(strchr(skipped,tag1))
						line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
					else
					{
						pFile1->putback(tag1);
						nbytes1--;
					}
				}
				else												// if neither is skipped, skip both
				{
					line1+=SkipTag(tag1,pFile1,&comp1,&nbytes1,1);
					line2+=SkipTag(tag2,pFile2,&comp2,&nbytes2,2);
					g_Log.Comment(msg);								// announce mismatch
				}
				continue;											// next tag
			}
        }

		// Check tag contents
        switch(tag1)
        {
	        case 0x00:											// compressed mode
                comp1=comp2=1;									// set it
			case '0':											// uncompressed mode
				psize1=val1=GetValue(pFile1,comp1);				// compare 2 values and 2 strings of 8 chars
                psize2=val2=GetValue(pFile2,comp2);
                GetLabel(pFile1,label1,8);
                GetLabel(pFile2,label2,8);     
				if(comp1) nbytes1+=10; else nbytes1+=12;			// count bytes in line
				if(comp2) nbytes2+=10; else nbytes2+=12;
                if((strcmp(label1,label2)==0)&&(val1==val2)) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X '%s'\n      %04X '%s'\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,label1,val2,label2,line1,where1,line2,where2);
                g_Log.Comment(msg);
				break;
			case 'M':											// segment declaration	
                val1=GetValue(pFile1,comp1);			// compare 2 values 2 labels and 2 segments
                val2=GetValue(pFile2,comp2);
                GetLabel(pFile1,label1,6);
                GetLabel(pFile2,label2,6);               
                seg1=GetValue(pFile1,comp1)&0xFF;
                seg2=GetValue(pFile2,comp2)&0xFF;
				pNode=m_Segments.find(label1);
				if(!pNode)										// not found
				{
					if(strcmp(label1,label2)==0)				// same segment in both files
					{
						m_Segments.insert(label1,(PTR)((seg1<<16)+seg2));	// insert it
						segnb[seg2]=seg1;						// register correspondance
					}
					else										// different names
					{
						m_Segments.insert(label1,(PTR)((seg1<<16)+0x00FF));	// insert that of file 1
						pNode=m_Segments.find(label2);			// check for that of file 2
						if(!pNode)								// does not exist either
						{
							m_Segments.insert(label2,(PTR)(0xFF0000+(seg2<<16)));	// create that of file 2
						}
						else if((((int)(pNode->payload))&0xFF0000)==0xFF0000)	// already declared in file 1
						{
							pNode->payload=(PTR)(((int)(pNode->payload)&0x00FF)+(seg2<<16));	// add segment number for file 2
							segnb[seg2]=(int)(pNode->payload)&0x00FF;	// register correspondance
						}
						else
						{
							sprintf(msg,"Segment '%s' declared twice in file 2",label2);
							g_Log.Comment(msg);
						}
					}
				}
				else											// already exists
				{
					if(((int)(pNode->payload)&0x00FF)==0x00FF)			// was declared in file 2
					{
						pNode->payload=(PTR)(((int)(pNode->payload)&0xFFFF0000)+seg1);	// add segment number from file 1
						segnb[((int)(pNode->payload)&0xFF0000)>>16]=seg1;
					}
					else if(((int)(pNode->payload)&0xFF000)==0xFF0000)	// wsa declared in file 1
					{
							sprintf(msg,"Segment '%s' declared twice in file 1",label1);
							g_Log.Comment(msg);
					}
					else
					{
							sprintf(msg,"Segment '%s' declared twice in both files",label1);
							g_Log.Comment(msg);
					}
					if(strcmp(label1,label2)!=0)				// different segment name in file 2
					{
						pNode=m_Segments.find(label2);			// check for that of file 2
						if(!pNode)								// does not exist either
						{
							m_Segments.insert(label2,(PTR)(0xFF0000+(seg2<<16)));	// create that of file 2
						}
						else if(((int)(pNode->payload)&0xFF0000)==0xFF0000)	// already declared in file 1
						{
							pNode->payload=(PTR)(((int)(pNode->payload)&0x00FF)+(seg2<<16));	// add segment number for file 2
							segnb[seg2]=(int)(pNode->payload)&0x00FF;	// register correspondance
						}
						else
						{
							sprintf(msg,"Segment '%s' declared twice in file 2",label2);
							g_Log.Comment(msg);
						}
					}
				}
 				if(comp1) nbytes1+=10; else nbytes1+=14;
				if(comp2) nbytes2+=10; else nbytes2+=14;
				if((strcmp(label1,label2)==0)&&(val1==val2)&&(seg1==seg2)) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X %s %04X\n    %c %04X %s %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,label1,seg1,tag2,val2,label2,seg2,line1,where1,line2,where2);
                g_Log.Comment(msg);                
			case 'B':											// load data      
            case 'C':											// load PSEG data
            case 'T':											// load DSEG data
            case '1':											// auto-start AORG
            case '2':											// auto-start PSEG
            case '7':											// checksum
            case '8':											// skip checksum
            case 'D':											// change loading offset
				val1=GetValue(pFile1,comp1);            // compare 2 values
                val2=GetValue(pFile2,comp2);
 				if(comp1) nbytes1+=2; else nbytes1+=4;
				if(comp2) nbytes2+=2; else nbytes2+=4;
				if(val1==val2) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X\n      %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,val2,line1,where1,line2,where2);                
                g_Log.Comment(msg);
                break;
            case '3':											// REF PSEG
            case '4':											// REF AORG
            case '5':											// DEF PSEG
            case '6':											// DEF AORG
            case 'V':											// SREF PSEG
            case 'Y':											// SREF AORG
				val1=GetValue(pFile1,comp1);            // compare 2 values and 2 labels
                val2=GetValue(pFile2,comp2);
				if(comp1) nbytes1+=8; else nbytes1+=10;
				if(comp2) nbytes2+=8; else nbytes2+=10;
                GetLabel(pFile1,label1,6);
                GetLabel(pFile2,label2,6);
				check=(strchr(tocheck,tag1)!=NULL);
				MakeLabel(tag1,label1,val1,1,check);		// create entries in symbol tree
				MakeLabel(tag2,label2,val2,2,check);
                if(!check) continue;
                if((strcmp(label1,label2)==0)&&(val1==val2)) continue;
				sprintf(msg,"Tag %c %04X %s\n      %04X %s\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,label1,val2,label2,line1,where1,line2,where2);
                g_Log.Comment(msg);
            case 'G':											// symbol table dump PSEG
            case 'H':											// symbol table dump AORG	
			case 'K':											// external macro ref
			case 'U':											// LOAD instruction
				val1=GetValue(pFile1,comp1);            // compare 2 values and 2 labels
                val2=GetValue(pFile2,comp2);
				if(comp1) nbytes1+=8; else nbytes1+=10;
				if(comp2) nbytes2+=8; else nbytes2+=10;
                GetLabel(pFile1,label1,6);
                GetLabel(pFile2,label2,6);               
                if((strcmp(label1,label2)==0)&&(val1==val2)) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X %s\n      %04X %s\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,label1,val2,label2,line1,where1,line2,where2);
                g_Log.Comment(msg);
                break;
            case '9':											// address AORG
            case 'A':											// offset PSEG
            case 'S':											// offset DSEG
				val1=GetValue(pFile1,comp1);			// compare 2 values
                val2=GetValue(pFile2,comp2);
				if(comp1) nbytes1+=2; else nbytes1+=4;
				if(comp2) nbytes2+=2; else nbytes2+=4;
                if(val1==val2) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X\n    %c %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,val2,line1,where1,line2,where2);
                g_Log.Comment(msg);
                break;
            case 'I':											// program ID
                GetLabel(pFile1,label1,8);				// compare 2 strings of 8 chars
                GetLabel(pFile2,label2,8);               
				nbytes1+=8;
				nbytes2+=8;
                if(strcmp(label1,label2)==0) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %s\n    %c %s\nLine %d, byte %d | line %d, byte %d\n",tag1,label1,label2,line1,where1,line2,where2);
                g_Log.Comment(msg);
               break;
            case 'P':											// loading address, segment
				val1=GetValue(pFile1,comp1);			// compare 2 values and 2 segments, catchup if needed
                val2=GetValue(pFile2,comp2);
                seg1=GetValue(pFile1,comp1);
                seg2=GetValue(pFile2,comp2);
				if(comp1) nbytes1+=4; else nbytes1+=8;
				if(comp2) nbytes2+=4; else nbytes2+=8;
				if((val1==val2)&&(seg1==seg2)) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X\n      %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,val2,line1,where1,line2,where2);
                g_Log.Comment(msg);
                break;
            case 'N':											// load data, segment
            case 'E':											// add offset to a REF
			case 'Q':											// cobol segment ref
            case 'R':											// repeat count
				val1=GetValue(pFile1,comp1);			// compare 4 values
                val2=GetValue(pFile2,comp2);
                seg1=GetValue(pFile1,comp1);
                seg2=GetValue(pFile2,comp2);
				if(comp1) nbytes1+=4; else nbytes1+=8;
				if(comp2) nbytes2+=4; else nbytes2+=8;
				if((val1==val2)&&(seg1==seg2)) continue;
                if(!strchr(tocheck,tag1)) continue;
                sprintf(msg,"Tag %c %04X\n      %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,val2,line1,where1,line2,where2);
                g_Log.Comment(msg);
                break;
            case 'J':											// symbol table dump segment
                val1=GetValue(pFile1,comp1);			// compare 2 values 2 labels and 2 segments
                val2=GetValue(pFile2,comp2);
                GetLabel(pFile1,label1,6);
                GetLabel(pFile2,label2,6);               
                seg1=GetValue(pFile1,comp1);
                seg2=GetValue(pFile2,comp2);
 				if(comp1) nbytes1+=10; else nbytes1+=14;
				if(comp2) nbytes2+=10; else nbytes2+=14;
                if(!strchr(tocheck,tag1)) continue;
				if((strcmp(label1,label2)==0)&&(val1==val2)&&(seg1==seg2)) continue;
                sprintf(msg,"Tag %c %04X %s %04X\n    %c %04X %s %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,label1,seg1,val2,label2,seg2,line1,where1,line2,where2);
                g_Log.Comment(msg);                
			case 'W':											// DEF segment
            case 'X':											// REF segment
            case 'Z':											// SREF segment
                val1=GetValue(pFile1,comp1);			// compare 2 values 2 labels and 2 segments
                val2=GetValue(pFile2,comp2);
                GetLabel(pFile1,label1,6);
                GetLabel(pFile2,label2,6);               
                seg1=GetValue(pFile1,comp1);
                seg2=GetValue(pFile2,comp2);
 				if(comp1) nbytes1+=10; else nbytes1+=14;
				if(comp2) nbytes2+=10; else nbytes2+=14;
				check=(strchr(tocheck,tag1)!=NULL);
				MakeLabel(tag1,label1,val1,1,check);		// create entries in symbol tree
				MakeLabel(tag2,label2,val2,2,check);
                if(!check) continue;
				if((strcmp(label1,label2)==0)&&(val1==val2)&&(seg1==seg2)) continue;
                sprintf(msg,"Tag %c %04X %s %04X\n    %c %04X %s %04X\nLine %d, byte %d | line %d, byte %d\n",tag1,val1,label1,seg1,val2,label2,seg2,line1,where1,line2,where2);
                g_Log.Comment(msg);                
                break;
		    case 'F':											// end of record
				sprintf(msg,"Tag F end of record mismatch, line %d | line %d\n",line1,line2);				
				for(i=nbytes1,j1=j=strlen(msg);(i<80)&&(j<253);i++,j++) // compare to end of line
				{
					msg[j]=pFile1->get();							// read the rest of the line in file 1
					if(msg[j]==0x0a)								// detect end of line (get() replaces 0x0d0a with 0x0a)
					{ 
						j++;										// skip it
						break;
					}
				}
				if(msg[j-1]!=0x0a) msg[j++]=0x0a;					// next line if not already there
				for(i=nbytes2,j2=j;(i<80)&&(j<253);i++,j++)
				{
					msg[j]=pFile2->get();							// read the rest of the line in file 2
					if(msg[j]==0x0a)								
					{ 
						j++;
						break;
					}
				}
				if(msg[j-1]!=0x0a) msg[j++]=0x0a;					// next line if not already there
				j3=j;												// remember end of line 2
				msg[j++]=0x00;										// end of message
                if(strchr(tocheck,tag1))
				{
					for(i=j1,j=j2;(i<j2)&&(j<j3);i++,j++)			// comparison loop
					{
						if(msg[i]!=msg[j]) break;					// mismatch
					}
					if((i<j2)||(j<j3))								// loop wasn't finished
						g_Log.Comment(msg);							// print message
				}
				line1++;
				line2++;
				nbytes1=nbytes2=0;
                break;
			case ':':											// end of program
                if(!strchr(tocheck,tag1)) return;		// don't compare anything
				for(;(!pFile1->eof())&&(!pFile2->eof());nbytes1++,nbytes2++)	// compare to end of file
				{
					if(pFile1->get()!=pFile2->get()) break;			// stop at first mismatch
				}
				sprintf(msg,"Tag : end of file mismatch\nLine %d, byte %d | line %d, byte %d\n",line1,nbytes1+1,line2,nbytes2+1);				
				if((!pFile1->eof())||(!pFile2->eof()))
					g_Log.Comment(msg);
					return;									
                break;								
            case 'L':											// unknown tags
            case 'O':
			default:											// all other tags
                sprintf(msg,"Unknown tag: %c\nLine %d, byte %d | line %d, byte %d\n",tag1,line1,where1,line2,where2);
                g_Log.Comment(msg);                
                break;
        }
    }
	   if((pFile1->eof())&&(!pFile2->eof()))
        g_Log.Comment("File 2 is longer than file 1");
    else if((pFile2->eof())&&(!pFile1->eof()))
        g_Log.Comment("File 1 is longer than file 2");            
}

//----------------------------------------------------------------------------------
// Skip a tag without comparing it
//----------------------------------------------------------------------------------
int CScript::SkipTag(char tag, ifstream* pFile, int* pComp, int* pBytes, int nFile)
{
	char label1[9];
	int val,seg,i;
	CAVLnode* pNode;
    char msg[80];

    switch(tag)
    {
        case 'B':											// load data      
        case 'C':											// load PSEG data
        case 'T':											// load DSEG data
        case '1':											// auto-start AORG
        case '2':											// auto-start PSEG
        case '7':											// checksum
        case '8':											// skip checksum
        case 'D':											// change loading offset
			GetValue(pFile,*pComp);							// skip 1 value
			if(*pComp) (*pBytes)+=2; else (*pBytes)+=4;		// decount bytes
            break;
        case '3':											// REF PSEG
        case '4':											// REF AORG
        case '5':											// DEF PSEG
        case '6':											// DEF AORG
        case 'V':											// SREF PSEG
        case 'Y':											// SREF AORG
			val=GetValue(pFile,*pComp);						// skip	1 and 1 label
            GetLabel(pFile,label1,6);
 			if(*pComp) (*pBytes)+=8; else (*pBytes)+=10;		// decount bytes
			MakeLabel(tag,label1,val,nFile);					// add label to symbol table
           break;
        case 0x00:											// compressed mode
            *pComp=1;										// set it
		case '0':											// uncompressed mode
        case 'G':											// symbol table dump PSEG
        case 'H':											// symbol table dump AORG	
		case 'K':											// external macro ref
		case 'U':											// LOAD instruction
			GetValue(pFile,*pComp);							// skip	1 and 1 label
            GetLabel(pFile,label1,6);
 			if(*pComp) (*pBytes)+=8; else (*pBytes)+=10;	// decount bytes
           break;
        case '9':											// address AORG
        case 'A':											// offset PSEG
        case 'S':											// offset DSEG
			GetValue(pFile,*pComp);							// skip	1 and 1 label
			if(*pComp) (*pBytes)+=2; else (*pBytes)+=4;		// decount bytes
            break;
        case 'I':											// program ID
            GetLabel(pFile,label1,8);						// skip 8 chars
			(*pBytes)+=8;
           break;
        case 'P':											// loading address, segment
			GetValue(pFile,*pComp);							// skip 1 value and  1 segment
            GetValue(pFile,*pComp);
			if(*pComp) (*pBytes)+=4; else (*pBytes)+=8;		// decount bytes
            break;
        case 'N':											// load data, segment
            (*pComp)+=2;									// update current addresses  
        case 'E':											// add offset to a REF
		case 'Q':											// cobol segment ref
        case 'R':											// repeat count
			GetValue(pFile,*pComp);							// skip 2 values
			GetValue(pFile,*pComp);				
			if(*pComp) (*pBytes)+=4; else (*pBytes)+=8;		// decount bytes
            break;
		case 'M':											// segment declaration	
                val=GetValue(pFile,*pComp);					// skip 2 values 2 labels and 2 segments
                GetLabel(pFile,label1,6);
                seg=GetValue(pFile,*pComp)&0xFF;
				pNode=m_Segments.find(label1);
				if(!pNode)									// not found
				{
					if(nFile==1)
						m_Segments.insert(label1,(PTR)(seg<<16));	// insert it as file 1
					else
 						m_Segments.insert(label1,(PTR)seg);	// insert it as file 2
				}
				else if(nFile==1)
				{
					pNode->payload=(PTR)(((int)(pNode->payload)&0x0000FFFF)|(seg<<16));	// set segment number for file 1 (overwrite if exists)
				}
				else										// file 2
				{
					pNode->payload=(PTR)(((int)(pNode->payload)&0xFFFF0000)|seg);	// set segment number for file 2
				}
				if(*pComp) (*pBytes)+=10; else (*pBytes)+=14;	// decount bytes
				break;
       case 'J':											// symbol table dump segment
            GetValue(pFile,*pComp);							// skip 1 value, 1 label and 1 segment
            GetLabel(pFile,label1,6);
            GetValue(pFile,*pComp);
			if(*pComp) (*pBytes)+=10; else (*pBytes)+=14;	// decount bytes
            break;
		case 'W':											// DEF segment
        case 'X':											// REF segment
        case 'Z':											// SREF segment
            val=GetValue(pFile,*pComp);						// skip 1 value, 1 label and 1 segment
            GetLabel(pFile,label1,6);
            GetValue(pFile,*pComp);
			if(*pComp) (*pBytes)+=10; else (*pBytes)+=14;	// decount bytes
			MakeLabel(tag,label1,val,nFile);				// add label to symbol table
            break;
		case 'F':											// end of record
		case ':':											// end of program
			for(i=*pBytes;i<80;i++)							// skip to end of line mark or 80 chars
			{
				if(pFile->get()==0x0a) break;
			}
			*pBytes=0;										// reset counter
            return 1;										// add line
        case 'L':											// unknown tags
        case 'O':
		default:											// all other tags
            sprintf(msg,"Unknown tag: %c\n\n",tag);
            g_Log.Comment(msg);                
            break;
	}
	return 0;
}

//----------------------------------------------------------------------------------
// Get compressed or uncompressed value
//----------------------------------------------------------------------------------
int CScript::GetValue(ifstream* pFile, int comp)
{
    int i,val=0;
    char c;

    if(comp)
        val=(pFile->get()<<8)+pFile->get();
    else
    {
        for(i=0;i<4;i++)
        {
            c=pFile->get();
            if(c>'9') c-=55;
            else c-=48;
            val=(val<<4)+c;
        }
	}
    return val;
}

//----------------------------------------------------------------------------------
// Create label entry in label tree
//----------------------------------------------------------------------------------
int CScript::MakeLabel(char tag, STR label, short value, int nFile, int check)
{
	CAVLnode* pNode;
	int payload=-1;
	char msg[256];

	pNode=m_Labels.find(label);															// check if label already exists

	if(!pNode)																			// no: create it
	{
		if(nFile==1)
			m_Labels.insert(label,(PTR)((tag<<24)|0x00FF0000|value));					// from file 1
		else
			m_Labels.insert(label,(PTR)((tag<<16)|0xFF000000|value));					// from file 2
	}
	else if(nFile==1)																	// already exists
	{
		payload=(int)pNode->payload;													// get payload to avoid constant type casting

		if((payload&0xFF000000)==0xFF000000)											// declared in file 1 ?
		{																				// not yet
			pNode->payload=(PTR)((payload&0x00FFFFFF)|(tag<<24));						// add type 1
			if(check&((payload&0x0000FFFF)!=value))
			{
				sprintf(msg,"Tag %c label %s has different value in file 1: %d vs file 2: %d\n",tag,label,value,(payload&0x0000FFFF));
				g_Log.Comment(msg);
			}
		}
		else if(check)
		{
			sprintf(msg,"Tag %c label %s already declared in file 1 (with tag %c)\n",tag,label,(payload>>24)&0x7F);
			g_Log.Comment(msg);
		}
	}
	else																				// file 2
	{
		payload=(int)pNode->payload;													// get payload to avoid constant type casting

		if((payload&0x00FF0000)==0x00FF0000)											// declared in file 1 ?
		{																				// not yet
			pNode->payload=(PTR)((payload&0xFF00FFFF)|(tag<<16));						// add type 1
			if(check&((payload&0x0000FFFF)!=value))
			{
				sprintf(msg,"Tag %c. Label %s has different value in file 2: %d vs file 1: %d\n",tag,label,value,(payload&0x0000FFFF));
				g_Log.Comment(msg);
			}
		}
		else if(check)
		{
			sprintf(msg,"Tag %c. Label %s already declared in file 2 (with tag %c)\n",tag,label,(payload>>16)&0x7F);
			g_Log.Comment(msg);
		}
	}
	return payload;
}

//----------------------------------------------------------------------------------
// Get label (6 or 8 chars)
//----------------------------------------------------------------------------------
void CScript::GetLabel(ifstream* pFile, STR label1, int Size)
{
    int i;

    for(i=0;i<Size;i++)
    {
        label1[i]=pFile->get();
    }
    label1[i]=0;

}

//----------------------------------------------------------------------------------
// Execute a command line
//----------------------------------------------------------------------------------
int CScript::Cmd(STR* pLine)
{
    char msg[80];
    int res;

    res=system(*pLine);
    sprintf (msg,"Command returned completion code: %d.\n",res);
    g_Log.Comment(msg);

	return res;
}

