/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#include "wcm_plugin_abi.h"

#include "sftpdlg.h"
#include "strconfig.h"
#include "string-util.h"
#include "urlparser/LUrlParser.h"
#include "vfs-sftp.h"

#include <vector>

namespace
{

static unicode_t s_root_path[] = { '/', 0 };

wcm_protocol_connect_result sftp_connect( NCDialogParent* parent )
{
    static FSSftpParam s_last_params;
    FSSftpParam params = s_last_params;
    wcm_protocol_connect_result r;

    if ( !GetSftpLogon( parent, params ) ) {
        return r;
    }

    params.isSet = true;
    r.fs = new FSSftp( &params );
    r.path.Set( s_root_path );
    r.ok = !r.fs.IsNull();

    if ( r.ok ) {
        s_last_params = params;
    }

    return r;
}

clPtr<FS> sftp_uri(
    const unicode_t* uri
    ,FSPath& path
    ,const std::vector<clPtr<FS>>& checkFS)
{
    path.Set( s_root_path );

    if ( !uri || !uri[0] ) {
        return clPtr<FS>();
    }

    FSSftpParam param;
    LUrlParser::clParseURL URL = LUrlParser::clParseURL::ParseURL(
        unicode_to_utf8_string( uri )
    );

    if ( !URL.IsValid() ) {
        return clPtr<FS>();
    }

    param.user = URL.m_UserName;
    param.server = URL.m_Host;

    int Port = 0;

    if ( URL.GetPort( &Port ) ) {
        param.port = Port;
    }

    std::vector<unicode_t> Path = utf8str_to_unicode( URL.m_Path );
    FSString link = Path.data();

    if ( !ParzeLink( path, link ) ) {
        return clPtr<FS>();
    }

    for ( const auto& i: checkFS ) {
        if ( i && i->Type() == FS::SFTP ) {
            clPtr<FSSftp> p = i.DynamicCast<FSSftp>();

            if ( p && param == p->GetParamValue() ) {
                return i;
            }
        }
    }

    return new FSSftp( &param );
}

clPtr<FS> sftp_load( StrConfig& cfg, const char* pathUtf8, FSPath& path )
{
    FSSftpParam param;
    param.SetConf( cfg );
    path.Set( CS_UTF8, pathUtf8 );

    return new FSSftp( &param );
}

bool sftp_save( FS* fs, FSPath& path, StrConfig& cfg )
{
    if ( !fs || fs->Type() != FS::SFTP ) {
        return false;
    }

    cfg.Set( "TYPE", "SFTP" );
    cfg.Set( "Path", path.GetUtf8() );
    FSSftpParam param = ( (FSSftp*)fs )->GetParamValue();
    param.GetConf( cfg );

    return true;
}

class sftp_plugin: public wcm_plugin
{
public:
    const char* id() const override { return "sftp"; }

    int init( wcm_host& host ) override
    {
        InitSSH();

        wcm_protocol_desc desc;
        desc.id = "sftp";
        desc.drive_title = "SFTP";
        desc.pathlist_type = "SFTP";
        desc.uri_prefix = "sftp://";

        host.register_protocol(
            std::move( desc )
            ,sftp_connect
            ,sftp_uri
            ,sftp_load
            ,sftp_save
        );

        return 0;
    }

    void shutdown( wcm_host& host ) override
    {
        host.unregister_protocol( "sftp" );
    }
};

sftp_plugin g_plugin;

} // anon ns

extern "C" {

#ifdef WCM_PLUGIN_BUILTIN
wcm_plugin* wcm_builtin_plugin_sftp()
#else
#  ifdef _WIN32
__declspec( dllexport )
#  endif
wcm_plugin* wcm_plugin_entry()
#endif
{
    return &g_plugin;
}

} // extern "C"
