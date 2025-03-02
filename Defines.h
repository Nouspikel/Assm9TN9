#define NULL 0
#define TREE_ROOT 1
#define PTR int*
#define STR char*
#define max(a, b)  (((a) > (b)) ? (a) : (b)) 
#define min(a, b)  (((a) < (b)) ? (a) : (b))

// Data type flags
#define TF_TEXT 1
#define TF_NUM 2
#define TF_SIGNED 4
#define TF_CODE 8

// Label flags
#define LF_LOCAL 0x00040000
#define LF_CONST 0x00008000

#define LF_DEF 0x00010000
#define LF_REF 0x00020000
#define LF_SREF 0x00400000
#define LF_PTR 0x00080000
#define LF_STRUCT 0x00100000
#define	LF_PARAM 0x00200000
#define LF_FORWARD 0x04000000

// Label flags for procs
#define LF_PROC 0x00002000
#define LF_BL 0x00000001
#define LF_BLWP	0x00000002
#define LF_STACKRT 0x00000004
#define LF_STACKVAR 0x00000008

// Object-oriented label flags
#define LF_PUBLIC 0x00000010
#define LF_PROTECTED 0x00000020	
#define LF_PRIVATE 0x00000040
#define LF_MEMBER 0x00000080
#define LF_ABSTRACT 0x00000100
#define LF_VIRTUAL 0x00000200
#define LF_FINAL 0x00000400
#define LF_STATIC 0x00000800
#define LF_MBWS 0x00001000
#define LF_FIRSTV 0x08000000

#define LF_OBJECT 0x00004000
#define LF_CLASS 0x00800000
#define LF_INTERFACE 0x01000000
#define LF_INITCTOR 0x02000000

#define LF_TYPEMASK 0x0FFF

// Value flags
#define VF_CONST 0x80000000
#define VF_REF 0x40000000
#define VF_RELOC 0x20000000
#define VF_ELEMENT 0x10000000
#define VF_MEMBER 0x08000000
#define VF_REGISTER 0x00000000
#define VF_INDIRECT 0x00001000
#define	VF_SYMBOLIC 0x00002000
#define VF_INCREMENTED 0x00003000
#define VF_SEGMASK 0x0000007F
#define VF_MODEMASK 0x00003000
#define VF_REGMASK 0x00000F00
#define VF_LABELNAME 0x04000000
#define VF_CLASSNAME 0x02000000
#define VF_TYPENAME 0x01000000
#define VF_SEGNAME 0x00800000
#define VF_CALLNAME 0x00400000
#define VF_LONGNAME 0x00200000
#define VF_PROCNAME 0x00100000
#define VF_PROCLONGNAME 0x00080000
#define VF_MACRONAME 0x00040000
#define VF_NAMEMASK 0x07FC0000

// Segment flags
#define SF_PSEG 1
#define SF_CSEG 2
#define SF_DSEG 3
#define SF_AORG 0
#define SF_LOCAL 0x4000
#define SF_GLOBAL 0x8000

// Segment numbers
#define SN_NONE 0x7D
#define SN_AORG 0x7E
#define SN_PSEG 0x7F
#define SN_DATA 0
#define SN_BLANK 1

// Command flags
#define CF_VAR 0x0001
#define CF_CTE 0x0002
#define CF_CONST 0x0004
#define CF_PARAM 0x0008
#define CF_PUBLIC 0x0010
#define CF_PROTECTED 0x0020
#define CF_PRIVATE 0x0040
#define CF_ABSTRACT 0x0080
#define CF_STATIC 0x0100
#define CF_VAR1 0x0200
#define CF_CTE1 0x0400
#define CF_CONST1 0x0800
#define CF_PARAM1 0x1000
#define CF_PUBLIC1 0x2000
#define CF_PRIVATE1 0x4000
#define CF_PROTECTED1 0x8000
#define CF_ABSTRACT1 0x10000
#define CF_STATIC1 0x20000
#define CF_LOCAL1  0x40000
#define CF_GLOBAL1 0x80000
#define CF_LOCAL 0x100000
#define CF_GLOBAL 0x200000
#define CF_FINAL 0x400000
#define CF_FINAL1 0x800000
#define CF_MUTABLE 0x1000000
#define CF_MUTABLE1 0x2000000
#define CF_ALL 0x01FFF
#define CF_ALLCL 0xC3FFFF


// Error levels
#define ERR_FATAL 7
#define ERR_CRITICAL 6
#define ERR_ENDLINE 5
#define ERR_MISCODE 4
#define ERR_WARNING 3
#define ERR_BENIGN 2
#define ERR_COMMENT 1

// Call types
#define CT_SYMBOLIC 0
#define CT_INDIRECT 1
#define CT_OBJECT 2
#define CT_PTR 3
#define CT_REGISTER 4
#define CT_REGPTR 5
#define CT_TYPEMASK 0x0007
#define CT_FAR 0x0010
#define CT_RETVAL 0x0020

// Assembler options
#define MAXLOOPS 100
#define MACRODEPTH 10



