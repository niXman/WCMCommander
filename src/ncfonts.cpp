/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#include "ncfonts.h"
#include "wcm-config.h"

namespace
{

void IFE( clPtr<cfont>* p, const char* fontUri )
{
    if ( !p->ptr() && fontUri && fontUri[0] )
    {
        *p = cfont::New( fontUri );
    }
}

} // anon ns

void clNcFonts::Init( const clWcmConfig& config )
{
    panel = nullptr;
    viewer = nullptr;
    editor = nullptr;
    dialog = nullptr;
    terminal = nullptr;
    helpText = nullptr;
    helpBold = nullptr;
    helpHead = nullptr;

    IFE( &panel, config.panelFontUri.data() );
#ifdef _WIN32
    IFE( &panel, "-120:Consolas:FN" );
#else
    IFE( &panel, "-*-fixed-medium-r-*-*-*-140-*-*-*-*-iso10646-*" );
#endif

    IFE( &dialog, config.dialogFontUri.data() );
#ifdef _WIN32
    IFE( &dialog, "-120:Consolas:FN" );
#else
    IFE( &dialog, "-*-fixed-bold-r-*-*-*-120-*-*-*-*-iso10646-*" );
#endif

    IFE( &viewer, config.viewerFontUri.data() );
#ifdef _WIN32
    IFE( &viewer, "-120:Consolas:FN" );
#else
    IFE( &viewer, "-*-fixed-medium-r-*-*-*-140-*-*-*-*-iso10646-*" );
#endif

    IFE( &editor, config.editorFontUri.data() );
#ifdef _WIN32
    IFE( &editor, "-120:Consolas:FN" );
#else
    IFE( &editor, "-*-fixed-medium-r-*-*-*-140-*-*-*-*-iso10646-*" );
#endif

    IFE( &terminal, config.terminalFontUri.data() );
#ifdef _WIN32
    IFE( &terminal, "-120:Consolas:FN" );
#else
    IFE( &terminal, "-*-fixed-medium-r-*-*-*-140-*-*-*-*-iso10646-*" );
#endif

    IFE( &helpText, config.helpTextFontUri.data() );
#ifdef _WIN32
    IFE( &helpText, "-120:Consolas:FN" );
#else
    IFE( &helpText, "-*-fixed-medium-r-*-*-*-120-*-*-*-*-iso10646-*" );
#endif

    IFE( &helpBold, config.helpBoldFontUri.data() );
#ifdef _WIN32
    IFE( &helpBold, "-120:Consolas:FN" );
#else
    IFE( &helpBold, "-*-fixed-bold-r-*-*-*-120-*-*-*-*-iso10646-*" );
#endif

    IFE( &helpHead, config.helpHeadFontUri.data() );
#ifdef _WIN32
    IFE( &helpHead, "-120:Consolas:FN" );
#else
    IFE( &helpHead, "-*-fixed-medium-r-*-*-*-120-*-*-*-*-iso10646-*" );
#endif
}

void clNcFonts::ImpToConfig( clWcmConfig& config ) const
{
    config.panelFontUri = panel.ptr() ? panel->uri() : "";
    config.viewerFontUri = viewer.ptr() ? viewer->uri() : "";
    config.editorFontUri = editor.ptr() ? editor->uri() : "";
    config.dialogFontUri = dialog.ptr() ? dialog->uri() : "";
    config.terminalFontUri = terminal.ptr() ? terminal->uri() : "";
    config.helpTextFontUri = helpText.ptr() ? helpText->uri() : "";
    config.helpBoldFontUri = helpBold.ptr() ? helpBold->uri() : "";
    config.helpHeadFontUri = helpHead.ptr() ? helpHead->uri() : "";
}
