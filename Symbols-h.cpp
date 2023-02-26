////////////////////////////////////////////////////////////////////////////////////////////
// Header file for the Symbols class
// ---------------------------------
// This class regroups most symbols use throughout the program: labels, datatypes, segments, etc.
// It's mainly used to pack everything into a single global object
///////////////////////////////////////////////////////////////////////////////////////////
class CSymbols
{
public:
    CSTRtree Aliases;
    CSTRtree Macros;
    CSTRtree Labels;
    CSTRtree Types;
    CSTRtree Segments;

    CSegment* pCurSeg;
    CProc* pCurProc;

    CSymbols();
    void Init();
    void DeleteLabel(CAVLnode* pNode, int i);
    void DeleteType(CAVLnode* pNode, int i);
    void DeleteSegment(CAVLnode* pNode, int i);
    };