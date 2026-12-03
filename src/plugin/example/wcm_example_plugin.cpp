/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#include "../wcm_plugin_abi.h"

namespace
{

class example_plugin: public wcm_plugin
{
public:
    const char* id() const override { return "example"; }

    int init( wcm_host& host ) override
    {
        host.register_command(
            "example.hello"
            ,"Example: Hello"
            ,[]( const std::string& ) { return 0; }
        );

        return 0;
    }

    void shutdown( wcm_host& host ) override
    {
        host.unregister_command( "example.hello" );
    }
};

example_plugin g_plugin;

} // anon ns

extern "C" {

#ifdef _WIN32
__declspec( dllexport )
#endif
wcm_plugin* wcm_plugin_entry()
{
    return &g_plugin;
}

} // extern "C"
