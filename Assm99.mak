# Microsoft Developer Studio Generated NMAKE File, Format Version 40001
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Console Application" 0x0103

!IF "$(CFG)" == ""
CFG=Assm99 - Win32 Debug
!MESSAGE No configuration specified.  Defaulting to Assm99 - Win32 Debug.
!ENDIF 

!IF "$(CFG)" != "Assm99 - Win32 Release" && "$(CFG)" != "Assm99 - Win32 Debug"
!MESSAGE Invalid configuration "$(CFG)" specified.
!MESSAGE You can specify a configuration when running NMAKE on this makefile
!MESSAGE by defining the macro CFG on the command line.  For example:
!MESSAGE 
!MESSAGE NMAKE /f "Assm99.mak" CFG="Assm99 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Assm99 - Win32 Release" (based on "Win32 (x86) Console Application")
!MESSAGE "Assm99 - Win32 Debug" (based on "Win32 (x86) Console Application")
!MESSAGE 
!ERROR An invalid configuration is specified.
!ENDIF 

!IF "$(OS)" == "Windows_NT"
NULL=
!ELSE 
NULL=nul
!ENDIF 
################################################################################
# Begin Project
# PROP Target_Last_Scanned "Assm99 - Win32 Debug"
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Assm99 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
OUTDIR=.\Release
INTDIR=.\Release

ALL : "$(OUTDIR)\Assm99.exe"

CLEAN : 
	-@erase ".\Release\Assm99.exe"
	-@erase ".\Release\Labels.obj"
	-@erase ".\Release\ObjectFile.obj"
	-@erase ".\Release\Symbols.obj"
	-@erase ".\Release\Trees.obj"
	-@erase ".\Release\Class.obj"
	-@erase ".\Release\Logfile.obj"
	-@erase ".\Release\Engine.obj"
	-@erase ".\Release\Macros.obj"
	-@erase ".\Release\main.obj"
	-@erase ".\Release\Parser.obj"
	-@erase ".\Release\TMS9900.obj"
	-@erase ".\Release\Source.obj"
	-@erase ".\Release\Script.obj"
	-@erase ".\Release\Strings.obj"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /YX /c
# ADD CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /YX /c
CPP_PROJ=/nologo /ML /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE"\
 /Fp"$(INTDIR)/Assm99.pch" /YX /Fo"$(INTDIR)/" /c 
CPP_OBJS=.\Release/
CPP_SBRS=
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
BSC32_FLAGS=/nologo /o"$(OUTDIR)/Assm99.bsc" 
BSC32_SBRS=
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386
LINK32_FLAGS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib\
 advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib\
 odbccp32.lib /nologo /subsystem:console /incremental:no\
 /pdb:"$(OUTDIR)/Assm99.pdb" /machine:I386 /out:"$(OUTDIR)/Assm99.exe" 
LINK32_OBJS= \
	"$(INTDIR)/Labels.obj" \
	"$(INTDIR)/ObjectFile.obj" \
	"$(INTDIR)/Symbols.obj" \
	"$(INTDIR)/Trees.obj" \
	"$(INTDIR)/Class.obj" \
	"$(INTDIR)/Logfile.obj" \
	"$(INTDIR)/Engine.obj" \
	"$(INTDIR)/Macros.obj" \
	"$(INTDIR)/main.obj" \
	"$(INTDIR)/Parser.obj" \
	"$(INTDIR)/TMS9900.obj" \
	"$(INTDIR)/Source.obj" \
	"$(INTDIR)/Script.obj" \
	"$(INTDIR)/Strings.obj"

"$(OUTDIR)\Assm99.exe" : "$(OUTDIR)" $(DEF_FILE) $(LINK32_OBJS)
    $(LINK32) @<<
  $(LINK32_FLAGS) $(LINK32_OBJS)
<<

!ELSEIF  "$(CFG)" == "Assm99 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
OUTDIR=.\Debug
INTDIR=.\Debug

ALL : "$(OUTDIR)\Assm99.exe"

CLEAN : 
	-@erase ".\Debug\vc40.pdb"
	-@erase ".\Debug\vc40.idb"
	-@erase ".\Debug\Assm99.exe"
	-@erase ".\Debug\Macros.obj"
	-@erase ".\Debug\TMS9900.obj"
	-@erase ".\Debug\Trees.obj"
	-@erase ".\Debug\Class.obj"
	-@erase ".\Debug\ObjectFile.obj"
	-@erase ".\Debug\Parser.obj"
	-@erase ".\Debug\Symbols.obj"
	-@erase ".\Debug\Source.obj"
	-@erase ".\Debug\Script.obj"
	-@erase ".\Debug\Labels.obj"
	-@erase ".\Debug\Engine.obj"
	-@erase ".\Debug\Logfile.obj"
	-@erase ".\Debug\main.obj"
	-@erase ".\Debug\Strings.obj"
	-@erase ".\Debug\Assm99.ilk"
	-@erase ".\Debug\Assm99.pdb"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

# ADD BASE CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /YX /c
# ADD CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /YX /c
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE"\
 /Fp"$(INTDIR)/Assm99.pch" /YX /Fo"$(INTDIR)/" /Fd"$(INTDIR)/" /c 
CPP_OBJS=.\Debug/
CPP_SBRS=
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
BSC32_FLAGS=/nologo /o"$(OUTDIR)/Assm99.bsc" 
BSC32_SBRS=
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386
LINK32_FLAGS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib\
 advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib\
 odbccp32.lib /nologo /subsystem:console /incremental:yes\
 /pdb:"$(OUTDIR)/Assm99.pdb" /debug /machine:I386 /out:"$(OUTDIR)/Assm99.exe" 
LINK32_OBJS= \
	"$(INTDIR)/Macros.obj" \
	"$(INTDIR)/TMS9900.obj" \
	"$(INTDIR)/Trees.obj" \
	"$(INTDIR)/Class.obj" \
	"$(INTDIR)/ObjectFile.obj" \
	"$(INTDIR)/Parser.obj" \
	"$(INTDIR)/Symbols.obj" \
	"$(INTDIR)/Source.obj" \
	"$(INTDIR)/Script.obj" \
	"$(INTDIR)/Labels.obj" \
	"$(INTDIR)/Engine.obj" \
	"$(INTDIR)/Logfile.obj" \
	"$(INTDIR)/main.obj" \
	"$(INTDIR)/Strings.obj"

"$(OUTDIR)\Assm99.exe" : "$(OUTDIR)" $(DEF_FILE) $(LINK32_OBJS)
    $(LINK32) @<<
  $(LINK32_FLAGS) $(LINK32_OBJS)
<<

!ENDIF 

.c{$(CPP_OBJS)}.obj:
   $(CPP) $(CPP_PROJ) $<  

.cpp{$(CPP_OBJS)}.obj:
   $(CPP) $(CPP_PROJ) $<  

.cxx{$(CPP_OBJS)}.obj:
   $(CPP) $(CPP_PROJ) $<  

.c{$(CPP_SBRS)}.sbr:
   $(CPP) $(CPP_PROJ) $<  

.cpp{$(CPP_SBRS)}.sbr:
   $(CPP) $(CPP_PROJ) $<  

.cxx{$(CPP_SBRS)}.sbr:
   $(CPP) $(CPP_PROJ) $<  

################################################################################
# Begin Target

# Name "Assm99 - Win32 Release"
# Name "Assm99 - Win32 Debug"

!IF  "$(CFG)" == "Assm99 - Win32 Release"

!ELSEIF  "$(CFG)" == "Assm99 - Win32 Debug"

!ENDIF 

################################################################################
# Begin Source File

SOURCE=.\main.cpp
DEP_CPP_MAIN_=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\TMS9900.h"\
	".\Engine.h"\
	".\Objectfile.h"\
	".\Logfile.h"\
	".\Symbols.h"\
	".\Script.h"\
	".\Class.h"\
	

"$(INTDIR)\main.obj" : $(SOURCE) $(DEP_CPP_MAIN_) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Trees.cpp
DEP_CPP_TREES=\
	".\Defines.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Trees.obj" : $(SOURCE) $(DEP_CPP_TREES) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Source.cpp
DEP_CPP_SOURC=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Source.h"\
	

"$(INTDIR)\Source.obj" : $(SOURCE) $(DEP_CPP_SOURC) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Macros.cpp
DEP_CPP_MACRO=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Logfile.h"\
	".\Macros.h"\
	

"$(INTDIR)\Macros.obj" : $(SOURCE) $(DEP_CPP_MACRO) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\TMS9900.cpp
DEP_CPP_TMS99=\
	".\Defines.h"\
	".\Parser.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Macros.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Logfile.h"\
	".\Objectfile.h"\
	".\TMS9900.h"\
	

"$(INTDIR)\TMS9900.obj" : $(SOURCE) $(DEP_CPP_TMS99) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Parser.cpp
DEP_CPP_PARSE=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Logfile.h"\
	".\Parser.h"\
	

"$(INTDIR)\Parser.obj" : $(SOURCE) $(DEP_CPP_PARSE) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Labels.cpp
DEP_CPP_LABEL=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	

"$(INTDIR)\Labels.obj" : $(SOURCE) $(DEP_CPP_LABEL) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\ObjectFile.cpp
DEP_CPP_OBJEC=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Logfile.h"\
	".\Objectfile.h"\
	

"$(INTDIR)\ObjectFile.obj" : $(SOURCE) $(DEP_CPP_OBJEC) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Engine.cpp
DEP_CPP_ENGIN=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\TMS9900.h"\
	".\Objectfile.h"\
	".\Logfile.h"\
	".\Symbols.h"\
	".\Class.h"\
	".\Engine.h"\
	

"$(INTDIR)\Engine.obj" : $(SOURCE) $(DEP_CPP_ENGIN) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Symbols.cpp
DEP_CPP_SYMBO=\
	".\Defines.h"\
	".\Labels.h"\
	".\Trees.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\Symbols.h"\
	

"$(INTDIR)\Symbols.obj" : $(SOURCE) $(DEP_CPP_SYMBO) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Logfile.cpp
DEP_CPP_LOGFI=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Source.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Symbols.h"\
	".\Class.h"\
	".\Logfile.h"\
	

"$(INTDIR)\Logfile.obj" : $(SOURCE) $(DEP_CPP_LOGFI) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Script.cpp

!IF  "$(CFG)" == "Assm99 - Win32 Release"

DEP_CPP_SCRIP=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Logfile.h"\
	".\Objectfile.h"\
	".\Engine.h"\
	".\Script.h"\
	

"$(INTDIR)\Script.obj" : $(SOURCE) $(DEP_CPP_SCRIP) "$(INTDIR)"


!ELSEIF  "$(CFG)" == "Assm99 - Win32 Debug"

DEP_CPP_SCRIP=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	".\Parser.h"\
	".\Macros.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Logfile.h"\
	".\Objectfile.h"\
	".\Engine.h"\
	".\Script.h"\
	
NODEP_CPP_SCRIP=\
	".\if"\
	

"$(INTDIR)\Script.obj" : $(SOURCE) $(DEP_CPP_SCRIP) "$(INTDIR)"


!ENDIF 

# End Source File
################################################################################
# Begin Source File

SOURCE=.\Class.cpp
DEP_CPP_CLASS=\
	".\Defines.h"\
	".\Trees.h"\
	".\Labels.h"\
	

"$(INTDIR)\Class.obj" : $(SOURCE) $(DEP_CPP_CLASS) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Strings.cpp
DEP_CPP_STRIN=\
	".\Strings.h"\
	

"$(INTDIR)\Strings.obj" : $(SOURCE) $(DEP_CPP_STRIN) "$(INTDIR)"


# End Source File
# End Target
# End Project
################################################################################
