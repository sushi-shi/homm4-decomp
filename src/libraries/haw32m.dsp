# Microsoft Developer Studio Project File - Name="haw32m" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# Written by `homm4 clean` on the branch decomp-complete-3.0; changes made here are lost.

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=haw32m - Win32 Debug
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "haw32m - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "haw32m - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe
LIB32=link.exe -lib

!IF  "$(CFG)" == "haw32m - Win32 Release"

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
# ADD BASE CPP /nologo /Ox /Gy /MT /c
# ADD CPP /nologo /Ox /Gy /MT /c
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ELSEIF  "$(CFG)" == "haw32m - Win32 Debug"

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
# ADD BASE CPP /nologo /Ox /Gy /MTd /c
# ADD CPP /nologo /Ox /Gy /MTd /c
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo

!ENDIF 

# Begin Target

# Name "haw32m - Win32 Release"
# Name "haw32m - Win32 Debug"
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\shmaljmp.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\shnew.cpp
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\defpool.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\heap.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\info.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\shmalloc.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\shi_new.cpp
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\syswin32.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\pool.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\defsizfs.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\defpagsz.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\defflags.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\task.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\error.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\region.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\shnewhnd.cpp
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\check.c
# End Source File
# Begin Source File

SOURCE=..\..\vendor\smartheap-6.01\iowinapi.c
# End Source File
# End Target
# End Project
