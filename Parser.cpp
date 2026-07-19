#include <malloc.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream.h>
#include <fstream.h>
#include "Defines.h"
#include "Trees.h"
#include "Labels.h"
#include "Logfile.h"
#include "Parser.h"
#include "Macros.h"
#include "Source.h"
#include "Symbols.h"

extern CSymbols g_Symbols;
extern CLogfile g_Log;

//--------------------------------------------------------
// Skip separators, updating ptr
//--------------------------------------------------------
void CParser::SkipSeps(STR* pLine, STR seps)
{
	while(strchr(seps,**pLine)&&(**pLine))
		(*pLine)++;											// skip any char in separators
}

//--------------------------------------------------------
// Skip blanks and eol, updating ptr
//--------------------------------------------------------
void CParser::SkipSpaces(STR* pLine)
{
	char seps[]=" \t";										// trick to prevent compiler optimization bug in Release version

	SkipSeps(pLine,seps);
}

//--------------------------------------------------------
// Skip blanks and eol, updating ptr
//--------------------------------------------------------
void CParser::SkipSepsEol(STR* pLine)
{
	char seps[]=" \t\n";									// trick to prevent compiler optimization bug in Release version

	SkipSeps(pLine,seps);
}

//--------------------------------------------------------
// Skip until separator found, updating ptr
//--------------------------------------------------------
void CParser::FindSeps(STR* pLine, STR seps)
{
	while((!strchr(seps,**pLine))&&(**pLine)) (*pLine)++;	// find any char in separators (or end of string)
}

//--------------------------------------------------------
// Extract a label name, updating ptr
//--------------------------------------------------------
STR CParser::GrabLabel(STR* pLine, STR extra, int noempty)
{
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters
	STR line=*pLine;										// remember start point
	STR valid;
	char blankeol[]=" \t\n"; 

	if(strchr(blankeol,**pLine))
	{
		if(noempty) return NULL;							// return null ptr
		else return _strndup(line,0);						// return empty string			
	}

	if(extra)
		valid=_strcata(Valid,extra);
	else
		valid=Valid;

	if(!strchr(valid+10,**pLine))							// invalid first char (must be A-Z or _ or extra)
	{
		g_Log.Error("Invalid character in label name",ERR_ENDLINE);
		**pLine=0;											// force stop
		return _strndup(line,0);							// return empty string			
	}
	
	for((*pLine)++;(**pLine)&&(strchr(valid,**pLine));(*pLine)++);	// scan string, including all valid chars
	if(line==*pLine)
	{
		g_Log.Error("Missing label",ERR_ENDLINE);
		if(noempty) return NULL;							// return null ptr
		else return _strndup(line,0);						// return empty string			
	}

	return _strndup(line,*pLine-line);						// return valid string (pLine now points to first invalid char)					
}
	
//--------------------------------------------------------
// Extract a string, quoted or not
//--------------------------------------------------------
STR CParser::GrabString(STR* pLine,int quoted)
{
	STR delimiter = "\t \n";								// default delimiter is whitespace
	STR old;

	if(quoted)
	{
		FindSeps(pLine,"\"'`");								// find a delimiter
		if(**pLine==0) return NULL;							// not found
		delimiter[0]=**pLine;								// memorize it
		old=++(*pLine);										// skip it
	}
	else
		old=*pLine;											// no delimiter

	FindSeps(pLine,delimiter);								// find the next delimiter
	(*pLine)++;												// skip it

	return _strndup(old,*pLine-old-1);						// return unquoted string (possibly empty)	
}

//--------------------------------------------------------
// Parse a quoted string
//--------------------------------------------------------
STR CParser::ParseString(STR* pLine, char quote)
{
	int count,i,x;
	char buf[256];
	STR	s=NULL;
	STR	s1=NULL;
	STR	s2=NULL;
	STR s3=NULL;
	CValue val;

	if(quote==0)											// no delimiter provided
	{
		quote=**pLine;										// get it from source
		(*pLine)++;											// skip it
	}

	for(count=i=0;**pLine&&(**pLine!=quote);count++)
	{
		buf[i]=**pLine;										// grab next char
		(*pLine)++;											// skip it
		if(buf[i]=='\\')									// handle escape sequences
		{
			switch(**pLine)
			{
				case 't':									// \t is tab
					buf[i++]=0x09;
					(*pLine)++;								// skip t
					break;
				case 'n':									// \n is newline
					buf[i++]==0x0A;
					(*pLine)++;								
					break;
				case 'r':									// \c is CR
					buf[i++]==0x0D;
					(*pLine)++;			
					break;
				case '\\':									// \\ is regular \
					buf[i++]=**pLine;
					(*pLine)++;					
					break;
				case 'x':
				case '>':									// \>nn or \xnn is hex byte (2 digits)
					(*pLine)++;								// skip the > mark
					x=(int)**pLine;
					if((x<0x30)||((x>0x39)&&(x<0x41))||(x>0x4F))
						g_Log.Error("Illegal hexadecimal value",ERR_MISCODE);
					else if(x>0x39)
						x-=0x37;							// A through F
					else
						x-=0x30;							// 0 through 9
					buf[i]=x<<4;
					(*pLine)++;								// skip the first digit
					x=(int)**pLine;							// repeat for second digit
					if((x<0x30)||((x>0x39)&&(x<0x41))||(x>0x4F))
						g_Log.Error("Illegal hexadecimal value",ERR_MISCODE);
					else if(x>0x39)
						x-=0x37;
					else
						x-=0x30;
					buf[i]+=x;
					if(buf[i++]==0)							// safety check
					{
						g_Log.Error("Can't have hex >00 inside a string. Replaced with char 0",ERR_MISCODE);
						buf[i]='0';
					}
					(*pLine)++;								// skip the second digit
					break;
				case '{':									// \(string[first,count]) is assembly-time string
					(*pLine)++;								// skip the ( parenthesis
					s3=s1=GetTxtClause(pLine);				// grab string variable
					s2=ParseString(&s3,'}');				// recursively parse it (s3 will change)
					buf[i]=0;								// insert endmark
					s=_strcata(s,buf,1);					// append what we read before
					s=_strcata(s,s2);						// append parsed string
					count+=strlen(s2)-1;					// account for it (-1 since incremented in loop)
					i=0;									// reset buffer index
					if(**pLine!='}')
						g_Log.Error("Expected escape sequence: \\(text_variable)",ERR_MISCODE);
					else
						(*pLine)++;							// skip the ) parenthesis
					if(s1) free(s1);						// housekeeping
					if(s2) free(s2);
					s1=NULL;
					s2=NULL;
					break;
				case '(':									// \(cte_expression) encodes a number
					val=GetNumber(pLine,8);					// grab a number
					_itoa(val.Value,buf+i,10);				// make it a decimal number
					i=strlen(buf);
					break;
				default:
					g_Log.Error("Invalid escape sequence, \\ char ignored",ERR_MISCODE);
					buf[i]=**pLine;
					break;
			} // switch
		} // escape
		else i++;
		if(i>245)											// buffer nearly full
		{
			buf[i]=0;										// insert endmark
			s=_strcata(s,buf,1);							// append what we read so far
			i=0;											// reset buffer ptr
		}
	} // for loop
	if(i>0)													// append last chunk
	{
		buf[i]=0;											// insert endmark
		s=_strcata(s,buf,1);								// append last chunk
	}
	if(**pLine==quote) (*pLine)++;							// skip end quotemark
	return s;
}

//--------------------------------------------------------
// Evaluate term (unary op + value)
//--------------------------------------------------------
CValue CParser::EvalTerm(STR* pLine, int digits)
{
	int	mask;
	char unary='+';
	CValue val;

	if(**pLine==0)
	{
		g_Log.Error("Premature end of line",ERR_WARNING);
		return val;											// arbitrarily return EQU 0
	}

	switch(**pLine)											// remember unary operator
	{
	case '+':
		(*pLine)++;											// skip the +
		break;
	case '-':
		unary='-';											// remember it
		(*pLine)++;											// skip the -
		break;
	case '~':
		unary='~';											// remember it
		(*pLine)++;											// skip the ~
		break;
	}

	if(**pLine=='(')										// sub expression
	{
		(*pLine)++;											// skip the (
		val=EvalExpression(pLine,digits,0);					// evaluate it
		if(**pLine!=')')
			g_Log.Error("Missing ) parenthesis in math expression",ERR_WARNING);
		else
			(*pLine)++;										// skip parenthesis	
	}

	else if(**pLine=='>')									// detect > hex mark
	{
		(*pLine)++;
		sscanf(*pLine,"%x",&val.Value);						// grab hex number
		SkipSeps(pLine,"0123456789ABCDEF");					// skip it
	}

	else if(**pLine=='0')									// 0x format (or decimal starting with 0)
	{
		if((*(*pLine+1)=='x')||(*(*pLine+1)=='h'))			// 0x or 0h
		{
			(*pLine)+=2;									// skip the 0x
			sscanf(*pLine,"%x",&val.Value);					// grab hexadecimal number
			SkipSeps(pLine,"0123456789ABCDEF");				// skip it
		}
		else if(*(*pLine+1)=='o')							// 0o
		{		
			(*pLine)+=2;									// skip the 0o
			sscanf(*pLine,"%o",&val.Value);					// grab octal number
			SkipSeps(pLine,"01234567");						// skip it
		}
		else if(*(*pLine+1)=='d')							// 0d
		{
			(*pLine)+=2;									// skip the 0d
			sscanf(*pLine,"%d",&val.Value);						// grab decimal number
			SkipSeps(pLine,"0123456789");					// skip it
		}
		else if(*(*pLine+1)=='b')							// 0b
		{
			(*pLine)+=2;									// skip the 0b
			GetBinary(pLine);								// not supported by sscanf
		}
		else 												// decimal number starting with 0
		{
			sscanf(*pLine,"%d",&val.Value);					// grab decimal number
			SkipSeps(pLine,"0123456789");					// skip it
		}
	}
	else if((**pLine>'0')&&(**pLine<='9'))					// decimal number not starting with 0
	{
			sscanf(*pLine,"%d",&val.Value);					// grab decimal number
			SkipSeps(pLine,"0123456789");					// skip it
	}

	else													// not a number
		val=ResolveName(pLine,digits);						// try to resolve it as an alias or a label


	switch(unary)											// apply unary operator
	{
	case '+':
		if((digits>0)&&(digits<8)&&((val.Value&0xFFFF)>(0x01<<(digits*4))))		// range checking
			g_Log.Error("Number too big",ERR_MISCODE);
			break;
	case '-':												// negation
		if(-(val.Value&0xFFFF)>(0x01<<(digits*4)))			// range checking
			g_Log.Error("Number too small",ERR_MISCODE);
		else if(val.Flags&VF_REF)
			g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
		else if(val.Flags&VF_RELOC)
			g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
		else
			val.Value=-val.Value;
		break;
	case '~':												// bitwise inversion
		if(val.Flags&VF_REF)
			g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
		else if(val.Flags&VF_RELOC)
			g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
		else
			val.Value=val.Value^0xFFFF;		
		break;
	}

	if((digits>0)&&(digits<8))								// size restriction set
	{
		mask=(0x0000FFFF>>(16-(digits*4)))|0xFFFF0000;		// build size mask
		val.Value&=mask;									// apply size mask
	}

	return val;
}


//--------------------------------------------------------
// Evaluate math expression
//--------------------------------------------------------
CValue CParser::EvalExpression(STR* pLine, int digits, int level)
{
	CValue value1,value2;
	
	value1=EvalTerm(pLine,digits);

	while((**pLine)&&(digits>0))							// loop at this level of evaluation
	{
		switch(**pLine)										// operator
		{
		case ' ':											// space before comment
		case '\t':
			return value1;									// stop here
		case '*':											// mutiplication
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalTerm(pLine,digits);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value*=value2.Value;						// higer precedence: do it now
			continue;										// stay at this level		
		case '/':											// division
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalTerm(pLine,digits);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value/=value2.Value;						// higer precedence: do it now
			continue;
		case '%':											// modulo
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalTerm(pLine,digits);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value%=value2.Value;						// higer precedence: do it now
			continue;
		case '+':											// addition
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,2);			// eval next term at level 2
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value+=value2.Value;
			if(value2.Flags&VF_CONST) value1.Flags|=VF_CONST;	// to account for @OB1+MB1 when MB1 is CONST
			if(level<=2) continue;							// stay at level 2
			break;
		case '-':											// substraction
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,2);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if((value2.Flags&VF_RELOC)&&((value1.Flags&VF_RELOC)==0))
				g_Log.Error("No math allowed on relocatable labels except L1-L2",ERR_MISCODE);
			else if((value1.Flags&VF_RELOC)&&((value2.Flags&VF_RELOC)==0))
				g_Log.Error("No math allowed on relocatable labels except L1-L2",ERR_MISCODE);
			value1.Value-=value2.Value;
			if(level<=2) continue;							// stay at level 2
			break;
		case '>':											// shift right
			if(level<3) return value1;
			if((*pLine)[1]!='>') return value1;				// not a shift
			(*pLine)+=2;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,3);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			if((value2.Flags&0xFFFF)>=(0x01<<(digits*4)))
				g_Log.Error("Illegal shift value",ERR_MISCODE);
			value1.Value=value1.Value>>value2.Value;
			continue;
		case '<':											// shift left
			if(level<3) return value1;
			if((*pLine)[1]!='<') return value1;				// not a shift
			(*pLine)+=2;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,3);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			if((value2.Flags&0xFFFF)>=(0x01<<(digits*4)))
				g_Log.Error("Illegal shift value",ERR_MISCODE);
			value1.Value=value1.Value<<value2.Value;
			continue;
		case '&':											// bitwise and
			if(*(*pLine+1)=='&') return value1;				// && means logical and
			if(level<4) return value1;
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,4);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value&=value2.Value;
			continue;
		case '^':											// bitwise xor
			if(level<5) return value1;
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,5);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value^=value2.Value;
			break;
		case '|':											// bitwise or
			if(*(*pLine+1)=='|') return value1;				// || means logical or
			if(level<6) return value1;
			(*pLine)++;
			SkipSpaces(pLine);
			value2=EvalExpression(pLine,digits,6);
			if(value2.Flags&VF_REF)
				g_Log.Error("No math allowed on REF labels",ERR_MISCODE);
			else if(value2.Flags&VF_RELOC)
				g_Log.Error("No math allowed on relocatable labels",ERR_MISCODE);
			value1.Value|=value2.Value;
			break;
		default:											// any other char: stop here
			return value1;	
		} //switch **pLine
	} //while
	return value1;
}

//--------------------------------------------------------
// Get a number, fully defined at assembly time
//--------------------------------------------------------
CValue CParser::GetNumber(STR* pLine, int digits)
{
	CValue val;
	
	SkipSpaces(pLine);									// skip leading whitespaces
	val=EvalExpression(pLine,digits);						// get value

	if(val.Flags&VF_RELOC)									// make sure it's defined at assembly time
		g_Log.Error("Relocatable value not allowed here",ERR_ENDLINE);
	else if(val.Flags&VF_REF)
		g_Log.Error("REF or SREF values not allowed here",ERR_ENDLINE);
		
	SkipSpaces(pLine);									// skip trailing whitespaces

	return val;
}

//--------------------------------------------------------
// Evaluate logical expression	Precedence: Unaqualities, == <>, &&, ||   
//--------------------------------------------------------
int CParser::EvalCondition(STR* pLine, int level)
{
	int comp1,comp2;
	int invert=0;

	if(**pLine=='!')										// unary operator, comparison inversion
	{
		invert=1;											// remember for later
		(*pLine)++;											// skip the !
		SkipSpaces(pLine);								// and any whitespace
	}

	if(**pLine=='(')										// nested clause
	{
		(*pLine)++;											// skip the (
		SkipSpaces(pLine);								// and any whitespace
		comp1=EvalCondition(pLine,1);						// recursive call, evaluate a condition
		SkipSpaces(pLine);
		if(**pLine==')')									// we expect closing )
		{
			(*pLine)++;										// skip it
			SkipSpaces(pLine);							// and any whitespace			
		}
		else
			g_Log.Error("Missing ) parenthesis in logical condition",ERR_WARNING);
	}
	else if(**pLine=='{')									// text comparison
	{
		(*pLine)++;											// skip the {
		SkipSpaces(pLine);								// and any whitespace
		comp1=EvalTxtComp(pLine);							// evaluate a text comparison
		SkipSpaces(pLine);
		if(**pLine=='}')									// we expect closing )
		{
			(*pLine)++;										// skip it
			SkipSpaces(pLine);							// and any whitespace			
		}
		else
			g_Log.Error("Missing } brace in text-based comparison",ERR_WARNING);
	}
	else
		comp1=EvalComparison(pLine);						// evaluate a comparison

	if(invert) comp1=!comp1;								// apply logical inversion

	while(**pLine)											// loop at this level of evaluation
	{
		SkipSpaces(pLine);								// skip whitespaces
		switch(**pLine)										// operator
		{
		case '&':											// && logical and
			if((*pLine)[1]!='&') break;						// single & (should never happen) 
			(*pLine)+=2;
			comp2=EvalComparison(pLine);					// evaluate next condition
			comp1=comp1&&comp2;								// apply logical and
			continue;										// chain all && 
		case '|':											// || logical or
			if((*pLine)[1]!='|') break;						// single | (should never happen)
//			if(level<2) return comp1;						// we met a || in a series of &&: return current result
			(*pLine)+=2;
			comp2=EvalCondition(pLine,level+1);					// evaluate next condition
			comp1=comp1||comp2;								// apply logical or
			continue;										// chain all operators
		case ')':
			return comp1;									// back to caller, will handle the )
		case '<':
		case '>':
		case '=':
		case '!':
			return EvalComparison(pLine,comp1);				// comparison of conditions 
		default:										
			return comp1;									// anything else: end of condition
		}
	}
	return comp1;
}

//--------------------------------------------------------
// Evaluate logical comparison	
//--------------------------------------------------------
int CParser::EvalComparison(STR* pLine,int term1)
{
	int term2=0,res=0,invert=0;
	STR what=NULL;

	if(term1==-1)											// term1 not provided
	{
		if(**pLine=='!')									// unary operator, comparison inversion
		{
			invert=1;										// remember for later
			(*pLine)++;										// skip the !
			SkipSpaces(pLine);							// and any whitespace
		}

		if(**pLine=='(')									// nested clause
		{
			(*pLine)++;										// skip the (
			SkipSpaces(pLine);							// and any whitespace
			term1=EvalCondition(pLine,1);					// recursive call, evaluate a condition
			SkipSpaces(pLine);
			if(**pLine==')')								// we expect closing )
			{
				(*pLine)++;									// skip it
				SkipSpaces(pLine);						// and any whitespace			
			}
			else
				g_Log.Error("Missing ) parenthesis in logical condition",ERR_WARNING);
		}
		else
			term1=GetClause(pLine);							// get first term
	}

	if(invert) term1=!term1;								// apply logical inversion

	if((*pLine)[0]=='#')									// parse comparison operator
	{														// logical (unsigned) comparisons
		if((*pLine)[0]=='<')								
		{
			if((*pLine)[1]=='=')							// #< logically lower or equal
			{
				(*pLine)+=2;								// skip 2 chars
				term2=GetClause(pLine);						// get second term
				return ((term1&0xFFFF)<=(term2&0xFFFF));	// return comparison
			}
			else											// #<= logically lower or equal
			{
				(*pLine)++;									// skip one char
				term2=GetClause(pLine);
				return ((term1&0xFFFF)<=(term2&0xFFFF));
			}
		}
		else if((*pLine)[0]=='>')
		{
			if((*pLine)[1]!='=')							// #>= logically higher or equal	
			{
				(*pLine)+=2;
				term2=GetClause(pLine);
				return ((term1&0xFFFF)>(term2&0xFFFF));
			}
			else											// #> logically higher
			{
				(*pLine)++;
				term2=GetClause(pLine);	
				return ((term1&0xFFFF)>=(term2&0xFFFF));
			}
		}
		else												// #anything else
		{
			g_Log.Error("Illegal logical operator",ERR_ENDLINE);
			return 0;
		}
	}
	else if((*pLine)[0]=='<')								// mathematical comparison operator
	{
		if((*pLine)[1]=='=')								// <= smaller than or equal
		{
			(*pLine)+=2;									// skip 2 chars
			term2=GetClause(pLine);							// get second term
			return (term1<=term2);
		}
		else if((*pLine)[1]=='>')							// <> not equal
		{
			(*pLine)+=2;
			term2=GetClause(pLine);
			return (term1!=term2);
		}		
		else												// < smaller than
		{
			(*pLine)++;										// skip one char
			term2=GetClause(pLine);
			return (term1<term2);							// return comparison
		}
 	}
	else if((*pLine)[0]=='>')
	{
		if((*pLine)[1]=='=')								// >= greater than or equal	
		{
			(*pLine)+=2;
			term2=GetClause(pLine);
			return (term1>=term2);
		}
		else												// > greater than
		{
			(*pLine)++;
			term2=GetClause(pLine);	
			return (term1>term2);
		}
	}

	else if(((*pLine)[0]=='=')&&((*pLine)[1]=='='))			// == equal
	{
		(*pLine)+=2;
		term2=GetClause(pLine);
		return (term1==term2);
	}
	else													// only one term
	{
		SkipSpaces(pLine);
		return term1;										// return term as a comparison
	}
}

//--------------------------------------------------------
// Evaluate logical comparison	
//--------------------------------------------------------
int CParser::EvalTxtComp(STR* pLine, STR s0)
{
	STR	s1=NULL;
	STR	s2=NULL;
	int ret=0,invert=0;

	if(s0==NULL)											// string 1 not provided
	{
		s1=GetTxtClause(pLine);								// get first string
		SkipSpaces(pLine);
	}

	if((*pLine)[0]=='<')									// alphabetical comparison operator
	{
		if((*pLine)[1]=='=')								// <= smaller than or equal
		{
			(*pLine)+=2;									// skip 2 chars
			s2=GetTxtClause(pLine);							// get second string
			ret=(strcmp(s1,s2)<=0);
		}
		else if((*pLine)[1]=='>')							// <> not equal
		{
			(*pLine)+=2;
			s2=GetTxtClause(pLine);							// get second string
			ret=(strcmp(s1,s2)!=0);
		}		
		else												// < smaller than
		{
			(*pLine)++;										// skip one char
			s2=GetTxtClause(pLine);							// get second string
			ret=(strcmp(s1,s2)<0);
		}
 	}
	else if((*pLine)[0]=='>')
	{
		if((*pLine)[1]=='=')								// >= greater than or equal	
		{
			(*pLine)+=2;
			s2=GetTxtClause(pLine);							// get second string
			ret=(strcmp(s1,s2)>=0);
		}
		else												// > greater than
		{
			(*pLine)++;
			s2=GetTxtClause(pLine);							// get second string
			ret=(strcmp(s1,s2)>0);
		}
	}

	else if(((*pLine)[0]=='=')&&((*pLine)[1]=='='))			// == equal
	{
		(*pLine)+=2;
		s2=GetTxtClause(pLine);								// get second string
		ret=(_strcmp(s1,s2)==0);
	}
	else if(((**pLine=='=')||(**pLine=='!'))&&((*pLine)[1]=='@'))	// =@ means "is part of", !@ means "is not part of"
	{
		invert=(**pLine=='!');								// remeber if inclusive or exclusive
		(*pLine)+=2;
		SkipSpaces(pLine);
		if((**pLine=='A')&&((*pLine)[1]=='$')&&((*pLine)[2]=='$')&&((*pLine)[3]=='M')&&((*pLine)[4]=='.')&&((*pLine)[5]=='$')&&((*pLine)[6]=='_'))	// A$$M.$_setname check if name is part of a collection
		{
			(*pLine)+=7;									// skip the initial A$$M.$_
			s2=GrabLabel(pLine);							// grab set name
			if(strcmp(s2,"SYMBOLS_")==0)
				ret=(g_Symbols.FindLabel(s1,1)!=NULL);
			else if(strcmp(s2,"STRINGS_")==0)
				ret=(g_Symbols.Strings.find(s1)!=NULL);
			else if(strcmp(s2,"CLASSES_")==0)
				ret=(g_Symbols.FindClass(s1)!=NULL);
			else if(strcmp(s2,"SEGMENTS_")==0)
				ret=(g_Symbols.Segments.find(s1)!=NULL);
			else if(strcmp(s2,"MACROS_")==0)
				ret=(g_Symbols.Macros.find(s1)!=NULL);
			else if(strcmp(s2,"TYPES_")==0)
				ret=(g_Symbols.Types.find(s1)!=NULL);
			else if(strcmp(s2,"CALLTYPES_")==0)
				ret=(g_Symbols.Calltypes.find(s1)!=NULL);
			else if(strcmp(s2,"ALIASES_")==0)
				ret=(g_Symbols.Aliases.find(s1)!=NULL);
		}
		else												// compare two strings
		{
			s2=GetTxtClause(pLine);							// get second string
			if(s1&&(s1[0]==0)&&s2) ret=1;					// the empty string is part of any existing string
			else ret=(strstr(s2,s1)!=NULL);
		}
	}
	else													// only one term
	{
		SkipSpaces(pLine);
		return s1!=NULL;									// return term as a comparison
	}
	if(s2) free(s2);
	if(s1) free(s1);
	return ret;
}

	
//--------------------------------------------------------
// Parse a logical term
//--------------------------------------------------------
int CParser::GetClause(STR* pLine)
{
	CValue val;
	int invert=0;

	SkipSpaces(pLine);									// skip leading whitespace
	if(**pLine=='!')										// unary inversion ?
	{														// yes
		invert=1;											// remember for later
		(*pLine++);											// skip the ! operator
		SkipSpaces(pLine);								// and whitespace
	}
	val=EvalExpression(pLine,4);							// grab logical clause
	if(val.Flags&VF_REF)
		g_Log.Error("No comparison allowed on REF labels",ERR_MISCODE);
	else if(val.Flags&VF_RELOC)
		g_Log.Error("Comparison on relocatable labels may be meaningless",ERR_WARNING);	

	if(invert)
		val.Value=!val.Value;								// apply logical inversion
	SkipSeps(pLine,"\t \n");								// skip any whitespace

	return val.Value;										// return an integer
}

//--------------------------------------------------------
// Parse text term
//--------------------------------------------------------
STR CParser::GetTxtClause(STR* pLine)
{
	STR	s=NULL;
	STR s2=NULL;
	CValue val;
	CAVLnode* pNode;
	STR label=NULL;
	STR old;
	int i,first,len=0,cnt;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters
		
	SkipSpaces(pLine);
	if(strchr("\"'`",**pLine))								// is there a quote mark ?
	{
		return GrabString(pLine,1);							// grab quoted string
	}

	old=*pLine;												// save for later
	label=GrabLabel(pLine);									// grab label name
	pNode=g_Symbols.Strings.find(label);					// see if it's a text equate 
	if(pNode)
	{
		s=_strdup((STR)pNode->payload);						// copy string contents
	}
	else													// not a text equate
	{
		*pLine=old;											// restore ptr
		val=ResolveName(pLine,0);							// assume regular label
		if(val.pLabel==NULL)	return NULL;				// not found
		switch(val.Flags&VF_NAMEMASK)						// labelname.$something syntax
		{
		case VF_LABELNAME:									// label name
			for(s=val.pLabel->m_Name,i=0;(s[i])&&(strchr(Valid,s[i]));i++);	// scan string, including all valid chars
			s=_strndup(val.pLabel->m_Name,i);				// return truncated name
			break;
		case VF_LONGNAME:									// full label name
			s=_strdup(val.pLabel->m_Name);
			break;
		case VF_SEGNAME:									// segment name
			if(val.pLabel->m_pSegment) s=_strdup(val.pLabel->m_pSegment->m_Name);
			break;
		case VF_CLASSNAME:									// class name
			if(val.pLabel->m_pClass) s=_strdup(val.pLabel->m_pClass->m_Name);
			break;
		case VF_TYPENAME:									// type name
			if(val.pLabel==g_Symbols.m_pAssm)
			{
				if(g_Symbols.pCurTypedef) s=_strdup(g_Symbols.pCurTypedef->m_Name);
			}
			else if(val.pLabel->m_pType) s=_strdup(val.pLabel->m_pType->m_Name);
			break;
		case VF_CALLNAME:									// calltype name
			if(val.pLabel->m_pType) s=_strdup(val.pLabel->m_pCalltype->m_Name);
			break;
		case VF_PROCLONGNAME:								// current proc long name
			if(g_Symbols.pCurProc) s=_strdup(g_Symbols.pCurProc->m_Name);
			break;
		case VF_PROCNAME:									// current proc short name
			if(g_Symbols.pCurProc)	
			{
				for(s=g_Symbols.pCurProc->m_Name,i=0;(s[i])&&(strchr(Valid,s[i]));i++);	// scan string, including all valid chars
				s=_strndup(g_Symbols.pCurProc->m_Name,i);	// return truncated name
			}
			break;
		case VF_MACRONAME:									// current macro name
			if(g_Symbols.pCurMacro) s=_strdup(g_Symbols.pCurMacro->m_Name);
			break;
		}
	}

	if((s!=NULL)&&(**pLine=='['))							// substring syntax: name[first,count]
	{
		len=(int)strlen(s);									// string size
		(*pLine)++;											// skip the [ sign
		val=GetNumber(pLine);								// get first char index
		first=val.Value;
		if(**pLine==',')									// there's more
		{
			(*pLine)++;										// skip the comma
			val=GetNumber(pLine);							// get character count
			cnt=val.Value;
		}
		else cnt=1;											// default is 1 char

		if(first<0)											// negative means counting from end of string
		{
			first+=len;										// start point 
			first=max(first,0);								// but never before first char
		}
		if((first<len)&&(cnt>0))							// never past the end of string
		{
			cnt=min(cnt,len-first);							// maximum size
			s2=_strndup(s+first,cnt);						// get substring
			free(s);										// housekeeping
			s=s2;											// return substring											
		}
		else												// return no string
		{
			free(s);
			s=NULL;
		}

		if(**pLine!=']')
			g_Log.Error("Expected syntax: stringname[first,count]",ERR_BENIGN);
		else (*pLine)++;									// skip the ] sign
	}

	return s;												
}

//--------------------------------------------------------
// Parse binary number (not done by sscanf)
//--------------------------------------------------------
long CParser::GetBinary(STR* pLine)
{
	int value=0;
	char* old=*pLine;										// remember start point

	SkipSeps(pLine,"01");									// skips the number
	
	for(;old<*pLine;old++)									// for all characters skipped
	{
		value=value<<1;										// shift left
		if(*old=='1') value++;								// add 1 if needed
	}

	return value;
}				

//--------------------------------------------------------
// Duplicate string with a max number of characters
//--------------------------------------------------------
char* CParser::_strndup(const char *s, int n)
{ 
	char* s2;

	int len=strlen(s);										// get string length
	if(n<len) len=n;										// minimum

	s2=(char *)malloc(len+1);								// alloc enough space (including endmark)
	if (s2==NULL) return NULL;								// allocation error

	s2[len]='\0';											// install endmark
	memcpy(s2,s,len);										// duplicate original string content
	return s2;
} 

//--------------------------------------------------------
// Creates new string, from ptr to ptr
//--------------------------------------------------------
char* CParser::_strclip(const char *str, const char *end)
{
	if(end<str) return NULL;								// empty or negative size
	return _strndup(str,end-str);							// duplicate till ptr
}

//--------------------------------------------------------
// Concatenates string, allocating new space
//--------------------------------------------------------
char* CParser::_strcata(CSTR str1, CSTR str2, int del)
{
	STR str;
	size_t len=0;

	if((str1==NULL)&&(str2==NULL)) return NULL;				// safety check

	if(str1)len=strlen(str1);								// size of first string
	if(str2) len+=strlen(str2);								// size of second string
	
	str=(char *)malloc(len+1);								// allocate big enough buffer
	if (str==NULL) return NULL;								// allocation error
	
	str[0]=0;												// empty buffer
	if(str1) strcat(str,str1);								// concatenate both strings
	if(str2) strcat(str,str2);

	if((del&0x01)&&(str1)) free((void*)str1);				// delete objects if requested
	if((del&0x02)&&(str2)) free((void*)str2);

	return str;												// return new copy
}

//--------------------------------------------------------
// Concatenates string up to ptr, allocating new space
//--------------------------------------------------------
char* CParser::_strcatap(CSTR str1, CSTR str2, CSTR str3)
{
	STR str;
	int len;

	if(str2)
		len=strlen(str2);									// length to append
	if(str3)
		len=min(str3-str2,len);								// cut to maximum
	if(str1)
		len+=strlen(str1);									// size of first string
	
	str=(char *)malloc(len+1);								// allocate big enough buffer
	if (str==NULL) return NULL;								// allocation error
	
	str[0]=0;												// empty buffer
	if(str1) 
		strcat(str,str1);									// concatenate both strings
	if(str2&&str3) 
		strncat(str,str2,str3-str2);						// upto pointer
	else if(str2) 
		strcat(str,str2);									// in case no pointer

	return str;												// return new copy
}

//--------------------------------------------------------
// Compares strings allowing NULL pointers
//--------------------------------------------------------
int CParser::_strcmp(CSTR str1, CSTR str2)
{
	if(str1)												// str1 exists
	{
		if(str2) return strcmp(str1,str2);					// both strings exist
		else return 1;										// str2 does no exist (thus smaller than str1)
	}
	else													// str1 does not exist
	{
		if(str2) return -1;									// str2 exists (thus larger than str1)
		else return 0;										// str2 does not exist (thus NULL = NULL)
	}
}

//--------------------------------------------------------
// Resolve text when number expected
//--------------------------------------------------------
CValue CParser::ResolveName(STR* pLine, int digits)
{
	CAVLnode* pNode;
	CLabel* pLabel;
	CLabel Fake;
	CLabel* pMbr=NULL;
	CClass* pClass=NULL;
	STR label=NULL;
	STR line;
	STR old;
	STR member=NULL;
	STR type;
	CValue val,index;
	int len,i,j,topval=0;
	STR Valid = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ_$";	// valid label characters

	if(**pLine=='$')										// special $ label
	{
		(*pLine)++;											// skip the $
		if(**pLine=='>')									// $> means next $$ label
			label=g_Symbols.NextAnonym();					// get its name	
		else if(**pLine=='<')								// $< means previous $$ label
			label=g_Symbols.PrevAnonym();					// get its name	
		else if(**pLine &&strchr(Valid,**pLine))			// next char is a valid label char
		{
			(*pLine)--;										// back to $ char
			label=GrabLabel(pLine,"@:#");					// isolate label name
		}
		else												// $ alone
		{
			if(!g_Symbols.pCurTypedef)	
			{
				val.Value=g_Symbols.pCurSeg->m_PC;			// $ alone means current 
				val.Flags=(g_Symbols.pCurSeg->m_Number&VF_SEGMASK);	// segment it belongs to
			}
			else
				val.Value=g_Symbols.CurFlags;				// but inside Typedef it means current flags
			return val;
		}													// parse other $ names as labels or aliases
	}
	else if(**pLine==':')									// special syntax for *Rx:cast->member, starts with :
	{
		(*pLine)++;											// skip the :
		type=GrabLabel(pLine);								// grab type or classname
		if(pNode=g_Symbols.Types.find(type))				// find type
		{
			Fake.m_pType=(CType*)pNode->payload;			// dummy label of this type
			pLabel=&Fake;
		}
		else if(pNode=g_Symbols.Classes.find(type))			// if not type, try class
		{
			Fake.m_pClass=(CClass*)pNode->payload;			//  dummy label of this class
			pLabel=&Fake;
		}
		else												// otherwise : is illegal
		{
			g_Log.Error("Type or class not found",ERR_MISCODE,1);
			return val;
		}
	}
	else
	{
		label=GrabLabel(pLine,"@:#");						// isolate label name
		if((!label)||(*label==0)) return val;				// error: end of line (or malloc error)
	}

	// Resolve SUPER keyword

	if(label&&(strcmp(label,"SUPER")==0))					// check label in base class
	{
		if(g_Symbols.pCurClass==NULL)
		{
			g_Log.Error("SUPER is only valid within a class",ERR_ENDLINE,1);
			return val;
		}
		if(**pLine=='.')
			(*pLine)++;										// skip the dot
		else
		{
			g_Log.Error("Expected syntax: SUPER.labelname ",ERR_ENDLINE,1);
			return val;
		}
		if(g_Symbols.pCurClass->m_pBaseClass==NULL)
		{
			g_Log.Error("SUPER ignored within a base class",ERR_WARNING,1);
		}
		else
		{
			pClass=g_Symbols.pCurClass->m_pBaseClass;
			label=GrabLabel(pLine,"@:#");					// isolate label name
			if(!label) return val;							// error: end of line (or malloc error)
			if(strchr(label,':'))							// class provided
			{
				g_Log.Error("Cannot specify :class with SUPER",ERR_ENDLINE,1);
				return val;
			}
		}
	}

	pNode=g_Symbols.Aliases.find(label);					// check if matches a text alias
	if(pNode)												// alias found
	{
		line=_strdup((CSTR)pNode->payload);					// make a copy of text alias
		if(!line) return val;								// error: malloc
		len=strlen(line);									// remember text size
		old=line=_strcata(line,*pLine);						// add what's left on the line
		if(!line) return val;								// error: malloc
		val=EvalExpression(&line,digits,1);					// evaluate this (possibly recursive)
		(*pLine)+=(line)-(old)-len;							// adjust line ptr, how many chars were used up
		free(old);											// housekeeping
		free(label);
		return val;
	}

	if(label)
	{
		pLabel=g_Symbols.FindLabel(label,3,pClass);			// check labels
		free(label);										// housekeeping
		val.pLabel=pLabel;
		if(!pLabel)											// label not found										
		{
			if(g_Symbols.Pass>1)
			{
				g_Log.Error("Label not found on pass 2",ERR_ENDLINE,2);
				return val;
			}
			pLabel=&Fake;									// point to fake label for rest of routine
		}
		else val.Value=pLabel->m_Value;						// get value 
	}

	if(pLabel->m_pSegment)									// unless it's an EQU label
	{
		val.Flags=(pLabel->m_pSegment->m_Number&VF_SEGMASK);	// set segment number
		if((pLabel->m_pSegment->m_Number!=SN_AORG)&&(pLabel->m_pSegment->m_Number!=SN_NONE)&&!(pLabel->m_Flags&LF_VIRTUAL)&&!(pLabel->m_Flags&LF_MBWS))
			val.Flags|=VF_RELOC;							// add reloc flag unless it's AORG or EQUate or a proc member
		else
			val.Flags|=(SN_NONE&VF_SEGMASK);				// otherwise set "no segment" flag
		if((pLabel->m_Flags&LF_LOCAL)&&(g_Symbols.pCurSeg)&&(pLabel->m_pSegment!=g_Symbols.pCurSeg)&&(pLabel->m_pSegment!=g_Symbols.pCurSeg->m_pDataseg))
		{
			g_Log.Error("LOCAL label accessed from another segment",ERR_ENDLINE,1);
			return val;
		}
	}
	else val.Flags|=(SN_NONE&VF_SEGMASK);					// EQU label: set "no segment" 

	if(pLabel->m_Flags&(LF_REF|LF_SREF))
		val.Flags|=VF_REF;									// add REF flag
	if(pLabel->m_Flags&(LF_CONST))
		val.Flags|=VF_CONST;								// add read-only flag

	for(i=-1;1;)											// array[i] or .member or complex notation: [][] or []. or .[] or .. or even more complex
	{
		if(**pLine=='[')									// array syntax
		{
			val.Flags|=VF_ELEMENT;							// set array-element flag
			if(i>=3)
				g_Log.Error("Too many dimensions (maximum 4)",ERR_ENDLINE,1);
			else
				i++;
			(*pLine)++;										// skip the [
			index=EvalExpression(pLine,4);					// get the index
			if(**pLine==']')
				(*pLine)++;									// skip the ]
			else
				g_Log.Error("Missing ] in array notation",ERR_BENIGN,1);
			if(pLabel->m_Dim[i]==0)							// safety check
			{
				g_Log.Error("Size of array element is undefined",ERR_MISCODE,1);
				continue;									
			}
			for(j=0;j<i;j++) index.Value*=pLabel->m_Dim[j];	// size of previous elements 
			if(pLabel->m_pType)								// structure type
				val.Value+=(index.Value*pLabel->m_pType->m_Size)&0xFFFF;	// get offset of the requested element
			else if(pLabel->m_pClass)						// object
				val.Value+=(index.Value*pLabel->m_pClass->m_Size)&0xFFFF;	// get offset of the requested element
			continue;										// in case it's ar array of arrays, structures or unions
		}

		// name.member syntax

		if((**pLine=='.')||((**pLine=='-')&&((*pLine)[1]=='>'))) // member syntax
		{
			i=-1;											// reset dimension counter
			if(**pLine=='.')
				(*pLine)++;									// skip the dot
			else
			{
				(*pLine)+=2;								// skip the ->
				val.Value=0;								// reset ptr value (will be in register)
				val.Flags=(SN_NONE&VF_SEGMASK)|VF_MEMBER;	// set "no segment" and meber flag
			}
			member=GrabLabel(pLine);
			while(member[0]=='$')							// special syntax for metadata
			{
				if(strcmp(member,"$SIZE")==0)				// report label info
					val.Value=pLabel->m_Size;
				else if(strcmp(member,"$FLAGS")==0)
					val.Value=pLabel->m_Flags;
				else if(strcmp(member,"$NAME")==0)
					val.Flags|=VF_LABELNAME;				// flag for text variable
				else if(strcmp(member,"$LONGNAME")==0)
					val.Flags|=VF_LONGNAME;					// flag for text variable
				else if(strcmp(member,"$DIM1")==0)
					val.Value=pLabel->m_Dim[0];
				else if(strcmp(member,"$DIM2")==0)
					val.Value=pLabel->m_Dim[1];
				else if(strcmp(member,"$DIM3")==0)
					val.Value=pLabel->m_Dim[2];
				else if(strcmp(member,"$DIM4")==0)
					val.Value=pLabel->m_Dim[3];
				else if((strcmp(member,"$ACTUAL")==0)&&(pLabel->m_Flags&LF_VIRTUAL))	// de-virtualized proc
				{
					if(pLabel->m_Flags&LF_MBWS)				// member workspace: stay in v-table
					{
						val.Value=topval+((CProc*)pLabel)->m_Offset;	// non-virtual entry
					}
					else
					{
						val.Value=((CProc*)pLabel)->m_Address;	// code address
						if(((CProc*)pLabel)->m_pCodeSeg->m_Number)	// safety check
						{
							val.Flags&=~VF_SEGMASK;					// remove existing segment
							val.Flags|=(((CProc*)pLabel)->m_pCodeSeg->m_Number)&VF_SEGMASK;	// substitute code segment number
						}
					}
					return val;								// return a code label, not a constant
				}
				else if(strcmp(member,"$CODE")==0)
				{
					if(pLabel->m_Flags&LF_PROC)
					{
						val.Value=((CProc*)pLabel)->m_Address;	// code address
						if(((CProc*)pLabel)->m_pCodeSeg->m_Number)	// safety check
						{
							val.Flags&=~VF_SEGMASK;					// remove existing segment
							val.Flags|=(((CProc*)pLabel)->m_pCodeSeg->m_Number)&VF_SEGMASK;	// substitute code segment number
						}
						return val;								// return a code label, not a constant
					}
				}
				else if(strcmp(member,"$SEGNB")==0)
				{
					if(pLabel->m_pSegment)
						val.Value=pLabel->m_pSegment->m_Number;
					else 
						val.Value=SN_NONE;
				}					
				else if(strcmp(member,"$SEGFL")==0)
				{
					if(pLabel->m_pSegment)
						val.Value=pLabel->m_pSegment->m_Flags;
					else 
						val.Value=0;
				}				
				else if(strcmp(member,"$SEGNAME")==0)
				{
					if(pLabel->m_pSegment)
						val.Flags|=VF_SEGNAME;				// flag for text variable
				}				
				else if(strcmp(member,"$CLASSNAME")==0)
				{
					if(pLabel->m_pClass)
						val.Flags|=VF_CLASSNAME;			// flag for text variable
				}				
				else if(strcmp(member,"$CALLNAME")==0)
				{
					if(pLabel->m_pClass)
						val.Flags|=VF_CALLNAME;				// flag for text variable
				}				
				else if(strcmp(member,"$PROCNAME")==0)
						val.Flags|=VF_PROCNAME;				// flag for text variable
				else if(strcmp(member,"$PROCLONGNAME")==0)
						val.Flags|=VF_PROCLONGNAME;			// flag for text variable
				else if(strcmp(member,"$MACRONAME")==0)
				{
					if(g_Symbols.pCurMacro)
						val.Flags|=VF_MACRONAME;				// flag for text variable
				}				
				else if(strcmp(member,"$MACROREP")==0)
				{
					if(g_Symbols.pCurMacro)
						val.Value=g_Symbols.pCurMacro->m_Invocations;
				}				
				else if(strcmp(member,"$TYPE")==0)
				{
					if(**pLine!='.')
					{
						g_Log.Error(".$TYPE notation requires type member name (e.g. .$TYPE.$DEMAND)",ERR_WARNING,1);
						return val;
					}
					(*pLine)++;								// skip the second dot
					member=GrabLabel(pLine);				// grabs member name
					if(strcmp(member,"$SIZE")==0)			// report type info
						val.Value=pLabel->m_pType->m_Size;
					else if(strcmp(member,"$NAME")==0)
						val.Flags|=VF_TYPENAME;				// flag for text variable
					else if(strcmp(member,"$ALIGN")==0)
						val.Value=pLabel->m_pType->m_Align;
					else if(strcmp(member,"$COMPAT")==0)
						val.Value=pLabel->m_pType->m_Compat;
					else if(strcmp(member,"$DEMAND")==0)
						val.Value=pLabel->m_pType->m_Demand;
					else if(strcmp(member,"$FORBID")==0)
						val.Value=pLabel->m_pType->m_Forbid;
					else if(strcmp(member,"$ALLOW")==0)
						val.Value=pLabel->m_pType->m_Allow;
					else if(strcmp(member,"$DIM1")==0)
						val.Value=pLabel->m_pType->m_Dim[0];
					else if(strcmp(member,"$DIM2")==0)
						val.Value=pLabel->m_pType->m_Dim[1];
					else if(strcmp(member,"$DIM3")==0)
						val.Value=pLabel->m_pType->m_Dim[2];
					else if(strcmp(member,"$DIM4")==0)
						val.Value=pLabel->m_pType->m_Dim[3];
				}
				else break;									// fall through for all other $xxxx notation
				val.Flags&=~(VF_RELOC|VF_SEGMASK);			// remove reloc flag and segment number: we're returning an immediate value
				val.Flags|=(SN_NONE&VF_SEGMASK);			// not in a segment
				return val;
			} // .$xxx metadata

			if(topval==0) topval=val.Value;					// for $ACTUAL
			if(pLabel->m_pType&&(pLabel->m_pType->m_pMembers))	// structure type
				pMbr=pLabel->m_pType->m_pMembers->Find(member);			// search member list in type
			else if(pLabel->m_pMembers)
				pMbr=pLabel->m_pMembers->Find(member);		// search member list in structure/union
			else if(pLabel->m_pClass)						// object
			{
				pMbr=pLabel->m_pClass->FindMember(member,0x03);	// find member data or proc, including in baseclasses
				if(!pMbr)									// not found
				{
					g_Log.Error("Class member unknown",ERR_MISCODE);
					break;
				}
				if((pMbr->m_Flags&(LF_PRIVATE|LF_PROTECTED))&&((g_Symbols.pCurProc==NULL)||(g_Symbols.pCurClass==NULL)||((g_Symbols.pCurClass!=pClass)&&(!pClass->IsFriend(g_Symbols.pCurProc->m_Name)))))
				{
					g_Log.Error("Accessing PROTECTED or PRIVATE member not allowed",ERR_WARNING);
					break;
				}

				if(pMbr->m_pSegment)						// should always be the case
				{
					val.Flags&=~VF_SEGMASK;						// remove existing segment
					val.Flags|=pMbr->m_pSegment->m_Number&VF_SEGMASK;	// substitute segment number (e.g. for virtual procs)
				}
			} 			

			if(!pMbr)										// not found
			{
				g_Log.Error("Structure/union member unknown",ERR_MISCODE);
				break;										// exit complex name loop
			}
			if((pMbr->m_Flags&LF_STATIC)||((pMbr->m_Flags&LF_PROC)&&!(pMbr->m_Flags&LF_VIRTUAL)&&!(pMbr->m_Flags&LF_MBWS)))	// static class member
				val.Value=pMbr->m_Value;					// restart from its address/offset
			else
				val.Value+=pMbr->m_Value;					// non_static: add its offset
			val.pLabel=pMbr;								// remember last label
			pLabel=pMbr;									// in case member is itself an array, structure etc.
			continue;							
		} // .member
		break;												// done with complex notation
	} // for (complex)
	if(val.pLabel==&Fake) val.pLabel=NULL;					// no label found
	return val;
}



