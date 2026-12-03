/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#include "plugin_host.h"

#include <cstdio>
#include <cstring>
#include <mutex>
#include <vector>

#ifdef _WIN32
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  include <windows.h>
#else
#  include <dlfcn.h>
#  include <dirent.h>
#endif

namespace
{

struct VfsEntry
{
    std::string id;
    wcm_vfs_open_fn openFn;
};

struct CommandEntry
{
    std::string id;
    std::string title_utf8;
    wcm_command_fn fn;
};

struct ViewerEntry
{
    std::string id;
    wcm_viewer_fn fn;
};

struct EditorEntry
{
    std::string id;
    wcm_editor_fn fn;
};

struct ProtocolEntry
{
    wcm_protocol_desc desc;
    wcm_protocol_connect_fn connectFn;
    wcm_protocol_uri_fn uriFn;
    wcm_protocol_load_fn loadFn;
    wcm_protocol_save_fn saveFn;
};

struct LoadedPlugin
{
    std::string path;
#ifdef _WIN32
    HMODULE handle = nullptr;
#else
    void* handle = nullptr;
#endif
    wcm_plugin* plugin = nullptr;
};

class HostFinal: public wcm_host
{
public:
    void register_vfs( std::string id, wcm_vfs_open_fn openFn ) override
    {
        if ( id.empty() || !openFn ) {
            return;
        }

        std::lock_guard<std::mutex> lock( m_lock );
        m_vfs.push_back( VfsEntry{ std::move( id ), std::move( openFn ) } );
    }

    void unregister_vfs( const std::string& id ) override
    {
        std::lock_guard<std::mutex> lock( m_lock );

        for ( auto it = m_vfs.begin(); it != m_vfs.end(); ) {
            if ( it->id == id ) {
                it = m_vfs.erase( it );
            } else {
                ++it;
            }
        }
    }

    void register_command( std::string id, std::string titleUtf8, wcm_command_fn fn ) override
    {
        if ( id.empty() || !fn ) {
            return;
        }

        std::lock_guard<std::mutex> lock( m_lock );
        m_commands.push_back(
            CommandEntry{ std::move( id ), std::move( titleUtf8 ), std::move( fn ) }
        );
    }

    void unregister_command( const std::string& id ) override
    {
        std::lock_guard<std::mutex> lock( m_lock );

        for ( auto it = m_commands.begin(); it != m_commands.end(); ) {
            if ( it->id == id ) {
                it = m_commands.erase( it );
            } else {
                ++it;
            }
        }
    }

    void register_viewer( std::string id, wcm_viewer_fn fn ) override
    {
        if ( id.empty() || !fn ) {
            return;
        }

        std::lock_guard<std::mutex> lock( m_lock );
        m_viewers.push_back( ViewerEntry{ std::move( id ), std::move( fn ) } );
    }

    void unregister_viewer( const std::string& id ) override
    {
        std::lock_guard<std::mutex> lock( m_lock );

        for ( auto it = m_viewers.begin(); it != m_viewers.end(); ) {
            if ( it->id == id ) {
                it = m_viewers.erase( it );
            } else {
                ++it;
            }
        }
    }

    void register_editor( std::string id, wcm_editor_fn fn ) override
    {
        if ( id.empty() || !fn ) {
            return;
        }

        std::lock_guard<std::mutex> lock( m_lock );
        m_editors.push_back( EditorEntry{ std::move( id ), std::move( fn ) } );
    }

    void unregister_editor( const std::string& id ) override
    {
        std::lock_guard<std::mutex> lock( m_lock );

        for ( auto it = m_editors.begin(); it != m_editors.end(); ) {
            if ( it->id == id ) {
                it = m_editors.erase( it );
            } else {
                ++it;
            }
        }
    }

    void register_protocol(
        wcm_protocol_desc desc
        ,wcm_protocol_connect_fn connectFn
        ,wcm_protocol_uri_fn uriFn
        ,wcm_protocol_load_fn loadFn
        ,wcm_protocol_save_fn saveFn) override
    {

        if ( desc.id.empty() || !connectFn || !uriFn || !loadFn || !saveFn ) {
            return;
        }

        std::lock_guard<std::mutex> lock( m_lock );
        m_protocols.push_back(
            ProtocolEntry{
                std::move( desc )
                ,std::move( connectFn )
                ,std::move( uriFn )
                ,std::move( loadFn )
                ,std::move( saveFn )
            }
        );
    }

    void unregister_protocol( const std::string& id ) override
    {
        std::lock_guard<std::mutex> lock( m_lock );

        for ( auto it = m_protocols.begin(); it != m_protocols.end(); ) {
            if ( it->desc.id == id ) {
                it = m_protocols.erase( it );
            } else {
                ++it;
            }
        }
    }

    void log( int level, const std::string& msgUtf8 ) override
    {
        (void)level;
        std::fprintf( stderr, "wcm-plugin: %s\n", msgUtf8.c_str() );
    }

    std::mutex m_lock;
    std::vector<VfsEntry> m_vfs;
    std::vector<CommandEntry> m_commands;
    std::vector<ViewerEntry> m_viewers;
    std::vector<EditorEntry> m_editors;
    std::vector<ProtocolEntry> m_protocols;
    std::vector<LoadedPlugin> m_loaded;
};

HostFinal g_host;

#ifdef WCM_HAS_BUILTIN_SFTP
extern "C" wcm_plugin* wcm_builtin_plugin_sftp();
#endif
#ifdef WCM_HAS_BUILTIN_ARCHIVE
extern "C" wcm_plugin* wcm_builtin_plugin_archive();
#endif

bool load_builtin_plugin( wcm_plugin_entry_fn entry )
{
    if ( !entry ) {
        return false;
    }

    wcm_plugin* plugin = entry();

    if ( !plugin || plugin->abi_version() != WCM_PLUGIN_ABI_VERSION ) {
        return false;
    }

    if ( plugin->init( g_host ) != 0 ) {
        return false;
    }

    LoadedPlugin lp;
    lp.path = "<builtin>";
    lp.handle = nullptr;
    lp.plugin = plugin;
    g_host.m_loaded.push_back( lp );

    return true;
}

bool uri_starts_with( const unicode_t* uri, const std::string& prefixUtf8 )
{
    if ( !uri || prefixUtf8.empty() ) {
        return false;
    }

    for ( std::size_t i = 0; i < prefixUtf8.size(); ++i ) {
        if ( !uri[i] || uri[i] != static_cast<unicode_t>(
                static_cast<unsigned char>( prefixUtf8[i] )
            ) )
        {
            return false;
        }
    }

    return true;
}

bool load_one_plugin( const std::string& path )
{
#ifdef _WIN32
    HMODULE handle = ::LoadLibraryA( path.c_str() );

    if ( !handle ) {
        return false;
    }

    auto entry = reinterpret_cast<wcm_plugin_entry_fn>(
        ::GetProcAddress( handle, WCM_PLUGIN_ENTRY_NAME )
    );
#else
    void* handle = ::dlopen( path.c_str(), RTLD_NOW );

    if ( !handle ) {
        return false;
    }

    auto entry = reinterpret_cast<wcm_plugin_entry_fn>( ::dlsym( handle, WCM_PLUGIN_ENTRY_NAME ) );
#endif

    if ( !entry ) {
#ifdef _WIN32
        ::FreeLibrary( handle );
#else
        ::dlclose( handle );
#endif
        return false;
    }

    wcm_plugin* plugin = entry();

    if ( !plugin || plugin->abi_version() != WCM_PLUGIN_ABI_VERSION ) {
#ifdef _WIN32
        ::FreeLibrary( handle );
#else
        ::dlclose( handle );
#endif
        return false;
    }

    if ( plugin->init( g_host ) != 0 ) {
#ifdef _WIN32
        ::FreeLibrary( handle );
#else
        ::dlclose( handle );
#endif
        return false;
    }

    LoadedPlugin lp;
    lp.path = path;
    lp.handle = handle;
    lp.plugin = plugin;
    g_host.m_loaded.push_back( lp );

    return true;
}

void scan_plugin_dir( const char* pluginDirUtf8 )
{
    if ( !pluginDirUtf8 || !pluginDirUtf8[0] ) {
        return;
    }

#ifdef _WIN32
    std::string pattern = std::string( pluginDirUtf8 ) + "\\*.dll";
    WIN32_FIND_DATAA fd;
    HANDLE h = ::FindFirstFileA( pattern.c_str(), &fd );

    if ( h == INVALID_HANDLE_VALUE ) {
        return;
    }

    do {
        if ( fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ) {
            continue;
        }

        std::string path = std::string( pluginDirUtf8 ) + "\\" + fd.cFileName;
        load_one_plugin( path );
    } while ( ::FindNextFileA( h, &fd ) );

    ::FindClose( h );
#else
    DIR* dir = ::opendir( pluginDirUtf8 );

    if ( !dir ) {
        return;
    }

    while ( dirent* ent = ::readdir( dir ) ) {
        const char* name = ent->d_name;
        const std::size_t n = std::strlen( name );

        if ( n < 4 || std::strcmp( name + n - 3, ".so" ) != 0 ) {
            continue;
        }

        std::string path = std::string( pluginDirUtf8 ) + "/" + name;
        load_one_plugin( path );
    }

    ::closedir( dir );
#endif
}

} // anon ns

/*************************************************************************************************/

void PluginHost_RegisterVfs( std::string id, wcm_vfs_open_fn openFn )
{
    g_host.register_vfs( std::move( id ), std::move( openFn ) );
}

clPtr<FS> PluginHost_OpenFS(
    clPtr<FS> fs
    ,FSPath path
    ,const char* name
    ,NCDialogParent* parent)
{
    path.Push( CS_UTF8, name );

    std::vector<VfsEntry> vfs;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        vfs = g_host.m_vfs;
    }

    for ( const auto& e: vfs ) {
        clPtr<FS> opened = e.openFn( fs, path, parent );

        if ( opened.Ptr() ) {
            return opened;
        }
    }

    return clPtr<FS>();
}

wcm_view_result PluginHost_TryView( clPtr<FS> fs, FSPath path )
{
    std::vector<ViewerEntry> viewers;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        viewers = g_host.m_viewers;
    }

    for ( const auto& e: viewers ) {
        wcm_view_result r = e.fn( fs, path );

        if ( r.action != wcm_view_action::Decline ) {
            return r;
        }
    }

    return wcm_view_result{};
}

wcm_edit_result PluginHost_TryEdit( clPtr<FS> fs, FSPath path )
{
    std::vector<EditorEntry> editors;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        editors = g_host.m_editors;
    }

    for ( const auto& e: editors ) {
        wcm_edit_result r = e.fn( fs, path );

        if ( r.action != wcm_edit_action::Decline ) {
            return r;
        }
    }

    return wcm_edit_result{};
}

std::vector<wcm_command_entry> PluginHost_ListCommands()
{
    std::lock_guard<std::mutex> lock( g_host.m_lock );
    std::vector<wcm_command_entry> out;
    out.reserve( g_host.m_commands.size() );

    for ( const auto& c: g_host.m_commands ) {
        out.push_back( wcm_command_entry{ c.id, c.title_utf8 } );
    }

    return out;
}

int PluginHost_RunCommand( const std::string& id )
{
    CommandEntry found;
    bool ok = false;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );

        for ( const auto& c: g_host.m_commands ) {
            if ( c.id == id ) {
                found = c;
                ok = true;
                break;
            }
        }
    }

    if ( !ok ) {
        return -1;
    }

    return found.fn( id );
}

std::vector<wcm_protocol_desc> PluginHost_ListProtocols()
{
    std::lock_guard<std::mutex> lock( g_host.m_lock );
    std::vector<wcm_protocol_desc> out;
    out.reserve( g_host.m_protocols.size() );

    for ( const auto& p: g_host.m_protocols ) {
        out.push_back( p.desc );
    }

    return out;
}

wcm_protocol_connect_result PluginHost_ConnectProtocol(
    const std::string& id
    ,NCDialogParent* parent)
{
    ProtocolEntry found;
    bool ok = false;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );

        for ( const auto& p: g_host.m_protocols ) {
            if ( p.desc.id == id ) {
                found = p;
                ok = true;
                break;
            }
        }
    }

    if ( !ok ) {
        return wcm_protocol_connect_result{};
    }

    return found.connectFn( parent );
}

clPtr<FS> PluginHost_ParseUri(
    const unicode_t* uri
    ,FSPath& path
    ,const std::vector<clPtr<FS>>& checkFS)
{
    std::vector<ProtocolEntry> protocols;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        protocols = g_host.m_protocols;
    }

    for ( const auto& p: protocols ) {
        if ( !uri_starts_with( uri, p.desc.uri_prefix ) ) {
            continue;
        }

        clPtr<FS> fs = p.uriFn( uri, path, checkFS );

        if ( !fs.IsNull() ) {
            return fs;
        }
    }

    return clPtr<FS>();
}

clPtr<FS> PluginHost_LoadPathList(
    const char* type
    ,StrConfig& cfg
    ,const char* pathUtf8
    ,FSPath& path)
{
    if ( !type ) {
        return clPtr<FS>();
    }

    std::vector<ProtocolEntry> protocols;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        protocols = g_host.m_protocols;
    }

    for ( const auto& p: protocols ) {
        if ( p.desc.pathlist_type != type ) {
            continue;
        }

        return p.loadFn( cfg, pathUtf8, path );
    }

    return clPtr<FS>();
}

bool PluginHost_SavePathList( FS* fs, FSPath& path, StrConfig& cfg )
{
    if ( !fs ) {
        return false;
    }

    std::vector<ProtocolEntry> protocols;

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        protocols = g_host.m_protocols;
    }

    for ( const auto& p: protocols ) {
        if ( p.saveFn( fs, path, cfg ) ) {
            return true;
        }
    }

    return false;
}

void PluginHost_Init( const char* pluginDirUtf8 )
{
#ifdef WCM_HAS_BUILTIN_SFTP
    load_builtin_plugin( wcm_builtin_plugin_sftp );
#endif
#ifdef WCM_HAS_BUILTIN_ARCHIVE
    load_builtin_plugin( wcm_builtin_plugin_archive );
#endif
    scan_plugin_dir( pluginDirUtf8 );
}

void PluginHost_Shutdown()
{
    for ( auto it = g_host.m_loaded.rbegin(); it != g_host.m_loaded.rend(); ++it ) {
        if ( it->plugin ) {
            it->plugin->shutdown( g_host );
        }
    }

    {
        std::lock_guard<std::mutex> lock( g_host.m_lock );
        g_host.m_vfs.clear();
        g_host.m_commands.clear();
        g_host.m_viewers.clear();
        g_host.m_editors.clear();
        g_host.m_protocols.clear();
    }

    for ( auto it = g_host.m_loaded.rbegin(); it != g_host.m_loaded.rend(); ++it ) {
#ifdef _WIN32
        if ( it->handle ) {
            ::FreeLibrary( it->handle );
        }
#else
        if ( it->handle ) {
            ::dlclose( it->handle );
        }
#endif
    }

    g_host.m_loaded.clear();
}
