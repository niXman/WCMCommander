/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#pragma once

#include "vfs.h"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

inline constexpr std::uint32_t WCM_PLUGIN_ABI_VERSION = 0;

class NCDialogParent;

using wcm_vfs_open_fn = std::function<clPtr<FS>(
    clPtr<FS> fs
    ,FSPath& path
    ,NCDialogParent* parent)>;
using wcm_command_fn = std::function<int( const std::string& id )>;

enum class wcm_view_action
{
    Decline
    ,OpenVfsInPanel
    ,OpenInViewer
    ,Handled
};

struct wcm_view_result
{
    wcm_view_action action = wcm_view_action::Decline;
    clPtr<FS> fs;
    FSPath path;
};

using wcm_viewer_fn = std::function<wcm_view_result( clPtr<FS> fs, FSPath& path )>;

enum class wcm_edit_action
{
    Decline
    ,OpenInEditor
    ,Handled
};

struct wcm_edit_result
{
    wcm_edit_action action = wcm_edit_action::Decline;
    clPtr<FS> fs;
    FSPath path;
};

using wcm_editor_fn = std::function<wcm_edit_result( clPtr<FS> fs, FSPath& path )>;

class NCDialogParent;
class StrConfig;

struct wcm_protocol_connect_result
{
    bool ok = false;
    clPtr<FS> fs;
    FSPath path;
};

using wcm_protocol_connect_fn = std::function<wcm_protocol_connect_result( NCDialogParent* parent )>;
using wcm_protocol_uri_fn = std::function<clPtr<FS>(
    const unicode_t* uri
    ,FSPath& path
    ,const std::vector<clPtr<FS>>& checkFS)>;
using wcm_protocol_load_fn = std::function<clPtr<FS>(
    StrConfig& cfg
    ,const char* pathUtf8
    ,FSPath& path)>;
using wcm_protocol_save_fn = std::function<bool( FS* fs, FSPath& path, StrConfig& cfg )>;

struct wcm_protocol_desc
{
    std::string id;
    std::string drive_title;
    std::string pathlist_type;
    std::string uri_prefix;
};

class wcm_host
{
public:
    virtual ~wcm_host() = default;

    virtual void register_vfs( std::string id, wcm_vfs_open_fn openFn ) = 0;
    virtual void unregister_vfs( const std::string& id ) = 0;
    virtual void register_command( std::string id, std::string titleUtf8, wcm_command_fn fn ) = 0;
    virtual void unregister_command( const std::string& id ) = 0;
    virtual void register_viewer( std::string id, wcm_viewer_fn fn ) = 0;
    virtual void unregister_viewer( const std::string& id ) = 0;
    virtual void register_editor( std::string id, wcm_editor_fn fn ) = 0;
    virtual void unregister_editor( const std::string& id ) = 0;
    virtual void register_protocol(
        wcm_protocol_desc desc
        ,wcm_protocol_connect_fn connectFn
        ,wcm_protocol_uri_fn uriFn
        ,wcm_protocol_load_fn loadFn
        ,wcm_protocol_save_fn saveFn) = 0;
    virtual void unregister_protocol( const std::string& id ) = 0;
    virtual void log( int level, const std::string& msgUtf8 ) = 0;
};

class wcm_plugin
{
public:
    virtual ~wcm_plugin() = default;

    virtual std::uint32_t abi_version() const { return WCM_PLUGIN_ABI_VERSION; }
    virtual const char* id() const = 0;
    virtual int init( wcm_host& host ) = 0;
    virtual void shutdown( wcm_host& host ) = 0;
};

using wcm_plugin_entry_fn = wcm_plugin* ( * )();

#define WCM_PLUGIN_ENTRY_NAME "wcm_plugin_entry"
