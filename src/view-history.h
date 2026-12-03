/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "ncdialogs.h"
#include "vfs.h"
#include "ncedit.h"


void LoadViewHistory();
void SaveViewHistory();

int GetCreateFileViewPosHistory( clPtr<FS>* Fs, FSPath* Path, bool savePos );
void UpdateFileViewPosHistory( const unicode_t* Name, const int Pos, bool savePos );

bool GetCreateFileEditPosHistory( clPtr<FS>* Fs, FSPath* Path, sEditorScrollCtx& Ctx, bool savePos );
void UpdateFileEditPosHistory( const unicode_t* Name, const sEditorScrollCtx& Ctx, bool savePos );

bool ViewHistoryDlg( NCDialogParent* Parent, clPtr<FS>* Fs, FSPath* Path, bool* IsEdit );
