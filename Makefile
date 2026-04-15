# nmake Makefile for MyTrayApp
#
# Usage (Developer Command Prompt for VS):
#   nmake                 # Release build -> build\Release\tray.exe
#   nmake CFG=Debug       # Debug build   -> build\Debug\tray.exe
#   nmake clean

!IF "$(CFG)" == ""
CFG = Release
!ENDIF

OUTDIR = build\$(CFG)

!IF "$(CFG)" == "Debug"
CFG_CFLAGS = /Od /Zi /MDd /DDEBUG /D_DEBUG
CFG_LDFLAGS = /DEBUG
!ELSE
CFG_CFLAGS = /O2 /MD /DNDEBUG
CFG_LDFLAGS =
!ENDIF

CFLAGS = /nologo /W4 /WX /EHsc /DUNICODE /D_UNICODE $(CFG_CFLAGS) \
         /Fo"$(OUTDIR)\\" /Fd"$(OUTDIR)\tray.pdb" \
         /Fe"$(OUTDIR)\tray.exe"

LIBS = user32.lib shell32.lib
LDFLAGS = /link /SUBSYSTEM:WINDOWS $(CFG_LDFLAGS) $(LIBS)

ICON = src\app.ico
RES  = $(OUTDIR)\tray.res
EXE  = $(OUTDIR)\tray.exe

all: $(EXE)

$(OUTDIR):
	if not exist "$(OUTDIR)" mkdir "$(OUTDIR)"

$(ICON): tools\gen_icon.ps1
	powershell -NoProfile -ExecutionPolicy Bypass -File tools\gen_icon.ps1 -Out $(ICON)

$(RES): src\tray.rc src\resource.h $(ICON) $(OUTDIR)
	rc /nologo /fo $(RES) src\tray.rc

$(EXE): src\tray.c src\resource.h $(RES) $(OUTDIR)
	cl $(CFLAGS) src\tray.c $(RES) $(LDFLAGS)

clean:
	if exist build rmdir /s /q build
	if exist $(ICON) del $(ICON)

.PHONY: all clean
