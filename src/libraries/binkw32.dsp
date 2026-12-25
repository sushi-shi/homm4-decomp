# Microsoft Developer Studio Project File - Name="binkw32" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost.

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=binkw32 - Win32 Debug
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "binkw32 - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "binkw32 - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe
MTL=midl.exe
LINK32=link.exe

!IF  "$(CFG)" == "binkw32 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "binkw32_Release"
# PROP BASE Intermediate_Dir "binkw32_Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "binkw32_Release"
# PROP Intermediate_Dir "binkw32_Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /Zl /c
# ADD CPP /nologo /Zl /c
# ADD BASE LINK32 /nologo /dll /noentry /link50compat /machine:I386 /out:"..\..\retail\binkw32.dll" /implib:"..\..\retail\binkw32.lib"
# ADD LINK32 /nologo /dll /noentry /link50compat /machine:I386 /out:"..\..\retail\binkw32.dll" /implib:"..\..\retail\binkw32.lib"

!ELSEIF  "$(CFG)" == "binkw32 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "binkw32_Debug"
# PROP BASE Intermediate_Dir "binkw32_Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "binkw32_Debug"
# PROP Intermediate_Dir "binkw32_Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /Zl /c
# ADD CPP /nologo /Zl /c
# ADD BASE LINK32 /nologo /dll /noentry /link50compat /machine:I386 /out:"..\..\retail\binkw32.dll" /implib:"..\..\retail\binkw32.lib"
# ADD LINK32 /nologo /dll /noentry /link50compat /machine:I386 /out:"..\..\retail\binkw32.dll" /implib:"..\..\retail\binkw32.lib"

!ENDIF 

# Begin Target

# Name "binkw32 - Win32 Release"
# Name "binkw32 - Win32 Debug"
# Begin Source File

SOURCE=.\binkw32.c
# End Source File
# End Target
# End Project
