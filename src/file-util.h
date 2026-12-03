/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "globals.h"


template <class T> class clPtr;
class NCDialogParent;
class FS;
class FSPath;
class PanelWin;


/// Removes WCM Temp directory by the given Id
void RemoveWcmTempDir( const int Id );

/// Removes all created WCM Temp directories
void RemoveAllWcmTempDirs();

/// System temp dir as FS + path (TMP/TMPDIR or /tmp).
bool GetSysTempDir( clPtr<FS>* fs, FSPath* path );

/// Creates WCM*.N under system temp; returns id (>0) or 0 on failure.
int CreateWcmTempDir( clPtr<FS>* fs, FSPath* path );

int LoadToTempFile( NCDialogParent* parent, clPtr<FS>* fs, FSPath* path );

/// Opens HOME dir in the given panel
void OpenHomeDir( PanelWin* p );

#ifdef _WIN32

/// Returns HOME dir URL on Win32
std::vector<unicode_t> GetHomeUriWin();

#endif
