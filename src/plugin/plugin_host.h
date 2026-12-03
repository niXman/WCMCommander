/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "wcm_plugin_abi.h"

#include <string>
#include <vector>

struct wcm_command_entry
{
    std::string id;
    std::string title_utf8;
};

void PluginHost_Init( const char* pluginDirUtf8 );
void PluginHost_Shutdown();

void PluginHost_RegisterVfs( std::string id, wcm_vfs_open_fn openFn );

clPtr<FS> PluginHost_OpenFS(
    clPtr<FS> fs
    ,FSPath path
    ,const char* name
    ,NCDialogParent* parent);

wcm_view_result PluginHost_TryView( clPtr<FS> fs, FSPath path );
wcm_edit_result PluginHost_TryEdit( clPtr<FS> fs, FSPath path );

std::vector<wcm_command_entry> PluginHost_ListCommands();
int PluginHost_RunCommand( const std::string& id );

std::vector<wcm_protocol_desc> PluginHost_ListProtocols();
wcm_protocol_connect_result PluginHost_ConnectProtocol(
    const std::string& id
    ,NCDialogParent* parent);
clPtr<FS> PluginHost_ParseUri(
    const unicode_t* uri
    ,FSPath& path
    ,const std::vector<clPtr<FS>>& checkFS);
clPtr<FS> PluginHost_LoadPathList(
    const char* type
    ,StrConfig& cfg
    ,const char* pathUtf8
    ,FSPath& path);
bool PluginHost_SavePathList( FS* fs, FSPath& path, StrConfig& cfg );
