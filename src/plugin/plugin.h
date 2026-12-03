/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "plugin_host.h"

template <class T> class clPtr;
class FS;
class FSPath;

class NCDialogParent;

clPtr<FS> Plugin_OpenFS(
    clPtr<FS> Fs
    ,FSPath Path
    ,const char* Name
    ,NCDialogParent* parent);
void Plugin_Init( const char* pluginDirUtf8 );
void Plugin_Shutdown();
