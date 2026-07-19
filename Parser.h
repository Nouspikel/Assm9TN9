#define STR char*
#define CSTR const char*
class CParser
{
public:
	int _strcmp(CSTR str1, CSTR str2);
	CValue GetNumber(STR* pLine, int digits=4);
	virtual CValue ResolveName(STR* pLine, int digits=4);
	void SkipSeps(STR* pLine, STR seps);
	void SkipSepsEol(STR* pLine);
	void SkipSpaces(STR* pLine);
	void FindSeps(STR* pLine, STR seps);
	STR GrabLabel(STR* pLine, STR extra=NULL, int noempty=0);
	STR GrabString(STR* pLine, int quoted=1);
	STR ParseString(STR* pLine, char quote=0);
	CValue EvalTerm(STR* pLine, int digits);
	CValue EvalExpression(STR* pLine, int digits=4, int level=99);
	
	long GetBinary(STR* pLine);
	STR _strndup(CSTR str, int n);
	STR _strclip(CSTR str, CSTR end);
	STR _strcata(CSTR str1, CSTR str2, int del=0);
	STR _strcatap(CSTR str1, CSTR str2, CSTR str3);
	int EvalCondition(STR* pLine, int level);
	int EvalComparison(STR* pLine, int term1=-1);
	int GetClause(STR* pLine);
	int EvalTxtComp(STR* pLine, STR s1=NULL);
	STR GetTxtClause(STR* pLine);
};
