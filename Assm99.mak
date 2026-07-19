# Microsoft Developer Studio Generated NMAKE File, Format Version 4.20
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
	-@erase "$(INTDIR)\Class.obj"
	-@erase "$(INTDIR)\Engine.obj"
	-@erase "$(INTDIR)\Labels.obj"
	-@erase "$(INTDIR)\Listfile.obj"
	-@erase "$(INTDIR)\Logfile.obj"
	-@erase "$(INTDIR)\Macros.obj"
	-@erase "$(INTDIR)\main.obj"
	-@erase "$(INTDIR)\ObjectFile.obj"
	-@erase "$(INTDIR)\Parser.obj"
	-@erase "$(INTDIR)\Script.obj"
	-@erase "$(INTDIR)\Source.obj"
	-@erase "$(INTDIR)\Symbols.obj"
	-@erase "$(INTDIR)\TMS9900.obj"
	-@erase "$(INTDIR)\Trees.obj"
	-@erase "$(INTDIR)\vc40.pdb"
	-@erase "$(OUTDIR)\Assm99.exe"
	-@erase "$(OUTDIR)\Assm99.pdb"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /YX /c
# ADD CPP /nologo /W3 /GX /Zi /O2 /Oy- /D "WIN32" /D "NDEBUG" /D "_CONSOLE" /YX /c
CPP_PROJ=/nologo /ML /W3 /GX /Zi /O2 /Oy- /D "WIN32" /D "NDEBUG" /D "_CONSOLE"\
 /Fp"$(INTDIR)/Assm99.pch" /YX /Fo"$(INTDIR)/" /Fd"$(INTDIR)/" /c 
CPP_OBJS=.\Release/
CPP_SBRS=.\.
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
BSC32_FLAGS=/nologo /o"$(OUTDIR)/Assm99.bsc" 
BSC32_SBRS= \
	
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386
LINK32_FLAGS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib\
 advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib\
 odbccp32.lib /nologo /subsystem:console /incremental:no\
 /pdb:"$(OUTDIR)/Assm99.pdb" /debug /machine:I386 /out:"$(OUTDIR)/Assm99.exe" 
LINK32_OBJS= \
	"$(INTDIR)\Class.obj" \
	"$(INTDIR)\Engine.obj" \
	"$(INTDIR)\Labels.obj" \
	"$(INTDIR)\Listfile.obj" \
	"$(INTDIR)\Logfile.obj" \
	"$(INTDIR)\Macros.obj" \
	"$(INTDIR)\main.obj" \
	"$(INTDIR)\ObjectFile.obj" \
	"$(INTDIR)\Parser.obj" \
	"$(INTDIR)\Script.obj" \
	"$(INTDIR)\Source.obj" \
	"$(INTDIR)\Symbols.obj" \
	"$(INTDIR)\TMS9900.obj" \
	"$(INTDIR)\Trees.obj"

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
	-@erase "$(INTDIR)\Class.obj"
	-@erase "$(INTDIR)\Engine.obj"
	-@erase "$(INTDIR)\Labels.obj"
	-@erase "$(INTDIR)\Listfile.obj"
	-@erase "$(INTDIR)\Logfile.obj"
	-@erase "$(INTDIR)\Macros.obj"
	-@erase "$(INTDIR)\main.obj"
	-@erase "$(INTDIR)\ObjectFile.obj"
	-@erase "$(INTDIR)\Parser.obj"
	-@erase "$(INTDIR)\Script.obj"
	-@erase "$(INTDIR)\Source.obj"
	-@erase "$(INTDIR)\Symbols.obj"
	-@erase "$(INTDIR)\TMS9900.obj"
	-@erase "$(INTDIR)\Trees.obj"
	-@erase "$(INTDIR)\vc40.idb"
	-@erase "$(INTDIR)\vc40.pdb"
	-@erase "$(OUTDIR)\Assm99.exe"
	-@erase "$(OUTDIR)\Assm99.ilk"
	-@erase "$(OUTDIR)\Assm99.pdb"

"$(OUTDIR)" :
    if not exist "$(OUTDIR)/$(NULL)" mkdir "$(OUTDIR)"

# ADD BASE CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /YX /c
# ADD CPP /nologo /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE" /YX /c
CPP_PROJ=/nologo /MLd /W3 /Gm /GX /Zi /Od /D "WIN32" /D "_DEBUG" /D "_CONSOLE"\
 /Fp"$(INTDIR)/Assm99.pch" /YX /Fo"$(INTDIR)/" /Fd"$(INTDIR)/" /c 
CPP_OBJS=.\Debug/
CPP_SBRS=.\.
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
BSC32_FLAGS=/nologo /o"$(OUTDIR)/Assm99.bsc" 
BSC32_SBRS= \
	
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /subsystem:console /debug /machine:I386
LINK32_FLAGS=kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib\
 advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib\
 odbccp32.lib /nologo /subsystem:console /incremental:yes\
 /pdb:"$(OUTDIR)/Assm99.pdb" /debug /machine:I386 /out:"$(OUTDIR)/Assm99.exe" 
LINK32_OBJS= \
	"$(INTDIR)\Class.obj" \
	"$(INTDIR)\Engine.obj" \
	"$(INTDIR)\Labels.obj" \
	"$(INTDIR)\Listfile.obj" \
	"$(INTDIR)\Logfile.obj" \
	"$(INTDIR)\Macros.obj" \
	"$(INTDIR)\main.obj" \
	"$(INTDIR)\ObjectFile.obj" \
	"$(INTDIR)\Parser.obj" \
	"$(INTDIR)\Script.obj" \
	"$(INTDIR)\Source.obj" \
	"$(INTDIR)\Symbols.obj" \
	"$(INTDIR)\TMS9900.obj" \
	"$(INTDIR)\Trees.obj"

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
	".\Class.h"\
	".\Defines.h"\
	".\Engine.h"\
	".\Labels.h"\
	".\Listfile.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Objectfile.h"\
	".\Parser.h"\
	".\Script.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\TMS9900.h"\
	".\Trees.h"\
	

"$(INTDIR)\main.obj" : $(SOURCE) $(DEP_CPP_MAIN_) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Trees.cpp
DEP_CPP_TREES=\
	".\Defines.h"\
	".\Labels.h"\
	".\Macros.h"\
	".\Parser.h"\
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
	".\Labels.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Trees.h"\
	

"$(INTDIR)\Source.obj" : $(SOURCE) $(DEP_CPP_SOURC) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Macros.cpp
DEP_CPP_MACRO=\
	".\Defines.h"\
	".\Labels.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Trees.h"\
	

"$(INTDIR)\Macros.obj" : $(SOURCE) $(DEP_CPP_MACRO) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\TMS9900.cpp
DEP_CPP_TMS99=\
	".\Defines.h"\
	".\Labels.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Objectfile.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\TMS9900.h"\
	".\Trees.h"\
	

"$(INTDIR)\TMS9900.obj" : $(SOURCE) $(DEP_CPP_TMS99) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Parser.cpp
DEP_CPP_PARSE=\
	".\Defines.h"\
	".\Labels.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Parser.obj" : $(SOURCE) $(DEP_CPP_PARSE) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Labels.cpp
DEP_CPP_LABEL=\
	".\Defines.h"\
	".\Labels.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Trees.h"\
	

"$(INTDIR)\Labels.obj" : $(SOURCE) $(DEP_CPP_LABEL) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\ObjectFile.cpp
DEP_CPP_OBJEC=\
	".\Defines.h"\
	".\Labels.h"\
	".\Listfile.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Objectfile.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\ObjectFile.obj" : $(SOURCE) $(DEP_CPP_OBJEC) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Engine.cpp
DEP_CPP_ENGIN=\
	".\Class.h"\
	".\Defines.h"\
	".\Engine.h"\
	".\Labels.h"\
	".\Listfile.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Objectfile.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\TMS9900.h"\
	".\Trees.h"\
	

"$(INTDIR)\Engine.obj" : $(SOURCE) $(DEP_CPP_ENGIN) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Symbols.cpp
DEP_CPP_SYMBO=\
	".\Defines.h"\
	".\Labels.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Symbols.obj" : $(SOURCE) $(DEP_CPP_SYMBO) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Logfile.cpp
DEP_CPP_LOGFI=\
	".\Class.h"\
	".\Defines.h"\
	".\Labels.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Logfile.obj" : $(SOURCE) $(DEP_CPP_LOGFI) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Script.cpp
DEP_CPP_SCRIP=\
	".\Defines.h"\
	".\Engine.h"\
	".\Labels.h"\
	".\Listfile.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Objectfile.h"\
	".\Parser.h"\
	".\Script.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Script.obj" : $(SOURCE) $(DEP_CPP_SCRIP) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Class.cpp
DEP_CPP_CLASS=\
	".\Class.h"\
	".\Defines.h"\
	".\Labels.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Class.obj" : $(SOURCE) $(DEP_CPP_CLASS) "$(INTDIR)"


# End Source File
################################################################################
# Begin Source File

SOURCE=.\Listfile.cpp
DEP_CPP_LISTF=\
	".\Class.h"\
	".\Defines.h"\
	".\Labels.h"\
	".\Listfile.h"\
	".\Logfile.h"\
	".\Macros.h"\
	".\Parser.h"\
	".\Source.h"\
	".\Symbols.h"\
	".\Trees.h"\
	

"$(INTDIR)\Listfile.obj" : $(SOURCE) $(DEP_CPP_LISTF) "$(INTDIR)"


# End Source File
# End Target
# End Project
################################################################################
