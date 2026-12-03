/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#include "plugin.h"

clPtr<FS> Plugin_OpenFS(
    clPtr<FS> Fs
    ,FSPath Path
    ,const char* Name
    ,NCDialogParent* parent)
{
    return PluginHost_OpenFS( Fs, Path, Name, parent );
}

void Plugin_Init( const char* pluginDirUtf8 )
{
    PluginHost_Init( pluginDirUtf8 );
}

void Plugin_Shutdown()
{
    PluginHost_Shutdown();
}
