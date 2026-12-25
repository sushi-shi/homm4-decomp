# Microsoft Developer Studio Project File - Name="zlib" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost.

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=zlib - Win32 Debug
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "zlib - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "zlib - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe
LIB32=link.exe -lib

!IF  "$(CFG)" == "zlib - Win32 Release"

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
# ADD BASE CPP /nologo /O2 /MT /Gr /c
# ADD CPP /nologo /O2 /MT /Gr /c
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "zlib - Win32 Debug"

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
# ADD BASE CPP /nologo /Od /MTd /Gr /c
# ADD CPP /nologo /Od /MTd /Gr /c
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "zlib - Win32 Release"
# Name "zlib - Win32 Debug"
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\deflate.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\crc32.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\inflate.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\uncompr.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\compress.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\zutil.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\adler32.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\trees.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\infblock.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\infcodes.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\inftrees.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\infutil.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\zlib-1.1.3\inffast.c
# End Source File
# End Target
# End Project
