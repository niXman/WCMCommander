#include <utility>
/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#ifdef _WIN32
#  include <winsock2.h>
#  include "resource.h"
#  include "w32util.h"
#else
#	include <limits.h>	// PATH_MAX
#	include <stdio.h>
#	include <stdlib.h>
#	include <libgen.h>	// dirname()
#endif

#include "nc.h"
#include "ncfonts.h"
#include "ncwin.h"
#include "panel.h"

#include <signal.h>
#include <locale.h>

#include "ext-app.h"
#include "wcm-config.h"
#include "color-style.h"
#include "charsetdlg.h"
#include "string-util.h"
#include "ltext.h"
#include "globals.h"
#include "plugin/plugin.h"
#include "eloadsave.h"
#include "file-util.h"

#include "internal_icons.inc"

const char* appName = "WCM Commander";
#if defined( _WIN32 )
const char* appNameRoot = "WCM Commander (Administrator)";
#else
const char* appNameRoot = "WCM Commander (Root)";
#endif

cfont* ( *OldSysGetFont )( Win* w, int id ) = 0;

cfont* MSysGetFont( Win* w, int id )
{
    NCWin* nc = FindNCWin( w );
    const clNcFonts* fonts = nc ? &nc->Fonts() : nullptr;

    if ( w && fonts )
    {
        if ( w->UiGetClassId() == uiClassPanel )
        {
            return fonts->panel.ptr();
        }

        if ( w->UiGetClassId() == uiClassVListWin )
        {
            return fonts->panel.ptr();
        }

        if ( w->UiGetClassId() == uiClassTerminal )
        {
            return fonts->terminal.ptr();
        }

        if ( w->UiGetClassId() == uiClassEditor )
        {
            return fonts->editor.ptr();
        }

        if ( w->UiGetClassId() == uiClassViewer )
        {
            return fonts->viewer.ptr();
        }

        if ( w->UiGetClassId() == uiClassMenuBar ||
             w->UiGetClassId() == uiClassPopupMenu ||
             w->UiGetClassId() == uiClassToolTip ||
             ( w->Parent() && w->UiGetClassId() == uiClassButton ) )
        {
            return fonts->dialog.ptr();
        }
    }

    if ( fonts )
    {
        return fonts->editor.ptr();
    }

    return OldSysGetFont ? OldSysGetFont( w, id ) : nullptr;
}




#ifdef _WIN32
namespace wal
{
    extern size_t Win32HIconId;
    extern HINSTANCE Win32HInstance;
};
#endif

inline std::vector<sys_char_t> LTPath( const sys_char_t* fn, const char* ext )
{
    return carray_cat<sys_char_t>( fn, utf8_to_sys( ext ).data() );
}

static  bool InitLocale( const sys_char_t* dir, const char* id )
{
    if ( id[0] == '-' ) { return true; }

    std::vector<sys_char_t> fn =
#ifdef _WIN32
       carray_cat<sys_char_t>( dir, utf8_to_sys( "\\ltext." ).data() );
#else
       carray_cat<sys_char_t>( dir, utf8_to_sys( "/ltext." ).data() );
#endif

    if ( id[0] != '+' )
    {
        return LTextLoad( LTPath( fn.data(), id ).data() );
    }

    return LTextLoad( LTPath( fn.data(), sys_locale_lang_ter() ).data() ) ||
           LTextLoad( LTPath( fn.data(), sys_locale_lang() ).data() );
};

extern const char* verString;

bool StartsWith( const char* s, const char* substr )
{
    int n = std::strlen( substr );

    return std::strncmp( s, substr, n ) == 0;
}

void ShowHelp()
{
    std::printf( "%s\n", verString );
    std::printf( "Copyright (C) Valery Goryachev 2013-2014, Copyright (C) Sergey Kosarevsky, 2014-2015\n" );
    std::printf( "http://wcm.linderdaum.com\n" );
    std::printf( "\nUsage: wcm [switches]\n\n" );
    std::printf( "The following switches may be used in the command line:\n\n" );
    std::printf( " /?\n" );
    std::printf( " -h\n" );
    std::printf( " --help                              This help.\n\n" );
#ifndef _WIN32
    std::printf( " --dlg                               Show dialogs as child windows (OS X/Linux only).\n\n" );
    std::printf( " --debug-keyboard                    Write keypresses to stderr (OS X/Linux only).\n\n" );
#endif
    std::printf(" --load-current-dir                   Load current directory to active panel on startup.\n");
    std::printf(" --dont-load-current-dir              Do not load current directory ....\n");
    std::printf("                        (default is to load only when wcm is launched from command line.\n");

    std::printf( " /e [<line>:<pos>] <filename>\n" );
    std::printf( " -e [<line>:<pos>] <filename>\n" );
    std::printf( " --edit [<line>:<pos>] <filename>    Edit the specified file.\n\n" );

    std::printf( " /v <filename>\n" );
    std::printf( " -v <filename>\n" );
    std::printf( " --view <filename>                   View the specified file.\n\n" );
}

class iCommandlet: public iIntrusiveCounter
{
public:
    virtual ~iCommandlet() {};
    virtual bool Run() = 0;
};

class clCommandlet_EditFile: public iCommandlet
{
public:
    clCommandlet_EditFile( const char* FileName, int Line, int Pos, NCWin* NcWin )
        : m_FileName( FileName )
        , m_Line( Line )
        , m_Pos( Pos )
        , m_NCWin( NcWin )
    {}
    virtual bool Run() override
    {
        if ( !m_NCWin ) { return false; }

        std::vector<unicode_t> uri = utf8_to_unicode( m_FileName );

        bool Result = m_NCWin->StartEditor( uri, m_Line, m_Pos );

        if ( !Result )
        {
            std::printf( "Failed to start editor for %s\n", m_FileName );
            return false;
        }

        return Result;
    }

private:
    const char* m_FileName;
    int         m_Line;
    int         m_Pos;
    NCWin*      m_NCWin;
};

class clCommandlet_ViewFile: public iCommandlet
{
public:
    clCommandlet_ViewFile( const char* FileName, int Line, NCWin* NcWin )
        : m_FileName( FileName )
        , m_Line( Line )
        , m_NCWin( NcWin )
    {}
    virtual bool Run() override
    {
        if ( !m_NCWin ) { return false; }

        std::vector<unicode_t> uri = utf8_to_unicode( m_FileName );

        bool Result = m_NCWin->StartViewer( uri, m_Line );

        if ( !Result )
        {
            std::printf( "Failed to start viewer for %s\n", m_FileName );
            return false;
        }

        return Result;
    }

private:
    const char* m_FileName;
    int         m_Line;
    NCWin*      m_NCWin;
};

std::vector< clPtr<iCommandlet> > g_Applets;

bool ConvertToLinePos( const char* s, int* Line, int* Pos )
{
    if ( !Line || !Pos ) { return false; }

    *Line = 0;
    *Pos  = 0;

    int L, P;

    int NumRead = Lsscanf( s, "%i:%i", &L, &P );

    if ( NumRead != 2 ) { return false; }

    *Line = L;
    *Pos  = P;

    return true;
}

#define FETCH_ARG_AND_CHECK( i, msg ) i++; if ( i >= argc ) { std::printf( msg ); return false; }


clStartupOpts ParseStartupOpts( int argc, char** argv )
{
    clStartupOpts opts;

    for ( int i = 1; i < argc; i++ )
    {
#ifndef _WIN32
        if ( !std::strcmp( argv[i], "--dlg" ) )
        {
            opts.createDialogAsChild = false;
            continue;
        }
#endif

        if ( !std::strcmp( argv[i], "--debug-keyboard" ) )
        {
            opts.debugKeyboard = true;
            continue;
        }

        if ( !std::strcmp( argv[i], "--dont-load-current-dir" ) )
        {
            opts.loadCurrentDir = 0;
            continue;
        }

        if ( !std::strcmp( argv[i], "--load-current-dir" ) )
        {
            opts.loadCurrentDir = 1;
            continue;
        }
    }

    return opts;
}

bool ParseCommandLine( int argc, char** argv, NCWin* NcWin )
{
    int i = 1;

    for ( ; i < argc; i++ )
    {
        if ( !std::strcmp( argv[i], "--help" ) || !std::strcmp( argv[i], "-h" ) || !std::strcmp( argv[i], "/?" ) )
        {
            ShowHelp();
            return false;
        }

        if ( !std::strcmp( argv[i], "--edit" ) || !std::strcmp( argv[i], "-e" ) || !std::strcmp( argv[i], "/e" ) )
        {
            FETCH_ARG_AND_CHECK( i, "Expected file name to edit" );

            int Line = 0;
            int Pos  = 0;

            if ( ConvertToLinePos( argv[i], &Line, &Pos ) )
            {
                FETCH_ARG_AND_CHECK( i, "Expected file name to edit" );
            }

            const char* FileName = argv[i];

            g_Applets.push_back( new clCommandlet_EditFile( FileName, Line, Pos, NcWin ) );

            continue;
        }

        if ( !std::strcmp( argv[i], "--view" ) || !std::strcmp( argv[i], "-v" ) || !std::strcmp( argv[i], "/v" ) )
        {
            FETCH_ARG_AND_CHECK( i, "Expected file name to view" );

            const char* FileName = argv[i];

            g_Applets.push_back( new clCommandlet_ViewFile( FileName, 0, NcWin ) );

            continue;
        }
    }

    return true;
}

#if defined( _WIN32 )
#pragma warning( disable:4996 ) // 'GetVersion' was declared deprecated
void SetHighDPIAware()
{
    DWORD dwVersion = 0;
    DWORD dwMajorVersion = 0;

    dwVersion = ::GetVersion();

    // Get the Windows version.
    dwMajorVersion = ( DWORD )( LOBYTE( LOWORD( dwVersion ) ) );

    if ( dwMajorVersion > 5 )
    {
        /// Anything below WinXP without SP3 does not support High DPI, so we do not enable it on WinXP at all.
        HMODULE Lib = ::LoadLibrary( "user32.dll" );

        typedef BOOL ( *SetProcessDPIAwareFunc )();

        SetProcessDPIAwareFunc SetDPIAware = ( SetProcessDPIAwareFunc )::GetProcAddress( Lib, "SetProcessDPIAware" );

        if ( SetDPIAware ) { SetDPIAware(); }

        ::FreeLibrary( Lib );
    }
}
#endif

std::string GetStartupDir( const char* ModulePath )
{
#if !defined(_WIN32)
    char Buf[ PATH_MAX ];

    const char* Res = ::realpath( ModulePath, Buf );

    return Res ? ::dirname( Buf ) : std::string();
#else
    return std::string();
#endif
}

#ifdef _WIN32
static WCHAR g_exchndl_log_path[MAX_PATH];
static LPTOP_LEVEL_EXCEPTION_FILTER g_exchndl_prev_filter = nullptr;
static WCHAR g_crash_dlg_text[1024];

enum {
    k_crash_dlg_edit = 100
    ,k_crash_dlg_copy = 101
};

static void crash_dlg_copy_text( HWND hwnd )
{
    const int len = ::GetWindowTextLengthW( hwnd );

    if ( len <= 0 ) {
        return;
    }

    const HGLOBAL mem = ::GlobalAlloc( GMEM_MOVEABLE, ( len + 1 ) * sizeof( WCHAR ) );

    if ( !mem ) {
        return;
    }

    WCHAR* buf = static_cast<WCHAR*>( ::GlobalLock( mem ) );

    if ( !buf ) {
        ::GlobalFree( mem );

        return;
    }

    ::GetWindowTextW( hwnd, buf, len + 1 );
    ::GlobalUnlock( mem );

    if ( !::OpenClipboard( nullptr ) ) {
        ::GlobalFree( mem );

        return;
    }

    ::EmptyClipboard();
    ::SetClipboardData( CF_UNICODETEXT, mem );
    ::CloseClipboard();
}

static LRESULT CALLBACK crash_dlg_wnd_proc( HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam )
{
    switch ( msg ) {
    case WM_CREATE: {
        const CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>( lparam );
        const HFONT font = static_cast<HFONT>( ::GetStockObject( DEFAULT_GUI_FONT ) );

        HWND edit = ::CreateWindowExW(
            WS_EX_CLIENTEDGE
            ,L"EDIT"
            ,g_crash_dlg_text
            ,WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_TABSTOP
                | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL
            ,12
            ,12
            ,460
            ,168
            ,hwnd
            ,reinterpret_cast<HMENU>( static_cast<INT_PTR>( k_crash_dlg_edit ) )
            ,cs->hInstance
            ,nullptr
        );
        ::SendMessageW( edit, WM_SETFONT, reinterpret_cast<WPARAM>( font ), TRUE );

        HWND copyBtn = ::CreateWindowW(
            L"BUTTON"
            ,L"Copy"
            ,WS_CHILD | WS_VISIBLE | WS_TABSTOP
            ,140
            ,192
            ,88
            ,28
            ,hwnd
            ,reinterpret_cast<HMENU>( static_cast<INT_PTR>( k_crash_dlg_copy ) )
            ,cs->hInstance
            ,nullptr
        );
        ::SendMessageW( copyBtn, WM_SETFONT, reinterpret_cast<WPARAM>( font ), TRUE );

        HWND okBtn = ::CreateWindowW(
            L"BUTTON"
            ,L"OK"
            ,WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON
            ,248
            ,192
            ,88
            ,28
            ,hwnd
            ,reinterpret_cast<HMENU>( static_cast<INT_PTR>( IDOK ) )
            ,cs->hInstance
            ,nullptr
        );
        ::SendMessageW( okBtn, WM_SETFONT, reinterpret_cast<WPARAM>( font ), TRUE );
        ::SetFocus( edit );

        return 0;
    }

    case WM_COMMAND: {
        const int id = LOWORD( wparam );

        if ( id == k_crash_dlg_copy ) {
            crash_dlg_copy_text( ::GetDlgItem( hwnd, k_crash_dlg_edit ) );

            return 0;
        }

        if ( id == IDOK || id == IDCANCEL ) {
            ::DestroyWindow( hwnd );

            return 0;
        }

        break;
    }

    case WM_CLOSE:
        ::DestroyWindow( hwnd );

        return 0;

    case WM_DESTROY:
        ::PostQuitMessage( 0 );

        return 0;
    }

    return ::DefWindowProcW( hwnd, msg, wparam, lparam );
}

static void show_crash_report_dialog()
{
    ::wsprintfW(
        g_crash_dlg_text
        ,L"WCM Commander crashed.\r\n\r\n"
         L"Crash report:\r\n"
         L"%s\r\n\r\n"
         L"Please create an Issue at:\r\n"
         L"https://github.com/niXman/WCMCommander\r\n"
         L"and attach this report."
        ,g_exchndl_log_path[0] ? g_exchndl_log_path : L"(report path unknown)"
    );

    WNDCLASSW wc;
    ::ZeroMemory( &wc, sizeof( wc ) );
    wc.lpfnWndProc = crash_dlg_wnd_proc;
    wc.hInstance = ::GetModuleHandleW( nullptr );
    wc.hCursor = ::LoadCursorW( nullptr, reinterpret_cast<LPCWSTR>( IDC_ARROW ) );
    wc.hbrBackground = reinterpret_cast<HBRUSH>( static_cast<INT_PTR>( COLOR_BTNFACE + 1 ) );
    wc.lpszClassName = L"WcmCrashReportDlg";
    ::RegisterClassW( &wc );

    const int width = 500;
    const int height = 270;
    const int x = ( ::GetSystemMetrics( SM_CXSCREEN ) - width ) / 2;
    const int y = ( ::GetSystemMetrics( SM_CYSCREEN ) - height ) / 2;

    HWND hwnd = ::CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_DLGMODALFRAME
        ,L"WcmCrashReportDlg"
        ,L"WCM Commander"
        ,WS_CAPTION | WS_POPUP | WS_SYSMENU
        ,x
        ,y
        ,width
        ,height
        ,nullptr
        ,nullptr
        ,::GetModuleHandleW( nullptr )
        ,nullptr
    );

    if ( !hwnd ) {
        return;
    }

    ::ShowWindow( hwnd, SW_SHOW );
    ::UpdateWindow( hwnd );

    MSG msg;
    while ( ::GetMessageW( &msg, nullptr, 0, 0 ) > 0 ) {
        if ( !::IsDialogMessageW( hwnd, &msg ) ) {
            ::TranslateMessage( &msg );
            ::DispatchMessageW( &msg );
        }
    }
}

static LONG CALLBACK wcm_exception_filter( EXCEPTION_POINTERS* info )
{
    show_crash_report_dialog();

    if ( g_exchndl_prev_filter ) {
        return g_exchndl_prev_filter( info );
    }

    return EXCEPTION_CONTINUE_SEARCH;
}

static void init_exchndl()
{
    HMODULE module = ::LoadLibraryW( L"exchndl.dll" );

    if ( !module ) {
        return;
    }

    using ExcHndlInitFn = VOID ( APIENTRY* )();
    using ExcHndlSetLogFileNameWFn = BOOL ( APIENTRY* )( const WCHAR* );

    auto* set_log = reinterpret_cast<ExcHndlSetLogFileNameWFn>(
        ::GetProcAddress( module, "ExcHndlSetLogFileNameW" )
    );
    auto* init = reinterpret_cast<ExcHndlInitFn>(
        ::GetProcAddress( module, "ExcHndlInit" )
    );

    g_exchndl_log_path[0] = 0;

    if ( set_log ) {
        WCHAR tempDir[MAX_PATH];
        const DWORD tempLen = ::GetTempPathW( MAX_PATH, tempDir );

        if ( tempLen > 0 && tempLen < MAX_PATH ) {
            SYSTEMTIME st;
            ::GetLocalTime( &st );

            if ( ::wsprintfW(
                    g_exchndl_log_path
                    ,L"%swcm-%04u%02u%02u-%02u%02u%02u.RPT"
                    ,tempDir
                    ,static_cast<unsigned>( st.wYear )
                    ,static_cast<unsigned>( st.wMonth )
                    ,static_cast<unsigned>( st.wDay )
                    ,static_cast<unsigned>( st.wHour )
                    ,static_cast<unsigned>( st.wMinute )
                    ,static_cast<unsigned>( st.wSecond )
                ) > 0 )
            {
                set_log( g_exchndl_log_path );
            }
        }
    }

    if ( init ) {
        init();
        g_exchndl_prev_filter = ::SetUnhandledExceptionFilter( wcm_exception_filter );
    }
}

int APIENTRY _tWinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR    lpCmdLine, int       nCmdShow )
#else
int main( int argc, char** argv )
#endif
{
    try
    {
#ifdef _WIN32
        init_exchndl();
        SetHighDPIAware();
        //disable system critical messageboxes (for example: no floppy disk :) )
        ::SetErrorMode( SEM_FAILCRITICALERRORS );

        Win32HInstance = hInstance;
        Win32HIconId = IDI_WCM;

        ::WSADATA wsaData;

        if ( ::WSAStartup( MAKEWORD( 2, 2 ), &wsaData ) ) { throw_syserr( 0, "WSAStartup failed" ); }

        std::string StartupDir;
#else
        std::setlocale( LC_ALL, "" );
        ::signal( SIGPIPE, SIG_IGN );

        std::string StartupDir = GetStartupDir( argv[0] );
#endif

        clWcmConfig bootstrapConfig;

        try
        {
            InitConfigPath();
            bootstrapConfig.Load( nullptr, StartupDir );

            const char* langId = bootstrapConfig.systemLang.data() ? bootstrapConfig.systemLang.data() : "+";
#ifdef _WIN32
            if ( !InitLocale( L"shared/wcm/lang", langId ) )
            {
                InitLocale( carray_cat<sys_char_t>( GetSharePath().data(), utf8_to_sys( "lang" ).data() ).data(), langId );
            }
#else

            if ( !InitLocale( "shared/wcm/lang", langId ) )
            {
                InitLocale( UNIX_CONFIG_DIR_PATH "/lang", langId );
            }

#endif


//			SetEditorColorStyle(bootstrapConfig.editColorMode);
//			SetViewerColorStyle(bootstrapConfig.viewColorMode);
        }
        catch ( cexception* ex )
        {
            std::fprintf( stderr, "%s\n", ex->message() );
            ex->destroy();
        }

        AppInit();

        SetColorStyle( bootstrapConfig.styleColorTheme);
        wal::SetShow3DUI( bootstrapConfig.styleShow3DUI );

        OldSysGetFont = SysGetFont;
        SysGetFont = MSysGetFont;

//		cfont* defaultFont = SysGetFont( 0, 0 );
#ifndef _WIN32
#include "icons/wcm.xpm"
#include "icons/wcmroot.xpm"
        if ( IsRoot() ){
            Win::SetIcon( wcmroot_xpm );
        } else {
            Win::SetIcon( wcm_xpm );
        }
#endif

        InitOperCharsets();

        SetCmdIcons();

#ifdef _WIN32
        clStartupOpts startupOpts;
#else
        clStartupOpts startupOpts = ParseStartupOpts( argc, argv );
#endif
        {
            NCWin ncWin( std::move( bootstrapConfig ), std::move( startupOpts ) );


        // reload config with a valid NCWin
        ncWin.Config().Load( &ncWin, StartupDir );
        ncWin.GetLeftPanel()->SetViewMode( ncWin.Config().panelModeLeft );
        ncWin.GetRightPanel()->SetViewMode( ncWin.Config().panelModeRight );
        ncWin.GetLeftPanel()->SetSortMode(
            static_cast<SORT_MODE>( ncWin.Config().panelSortModeLeft )
            ,ncWin.Config().panelSortAscLeft
        );
        ncWin.GetRightPanel()->SetSortMode(
            static_cast<SORT_MODE>( ncWin.Config().panelSortModeRight )
            ,ncWin.Config().panelSortAscRight
        );
        ncWin.SyncDependentUiFlags();
        ncWin.Fonts().Init( ncWin.Config() );

        ncWin.Enable();
        ncWin.Show();

        InitExtensionApp();

#ifdef _WIN32
        {
            std::string pluginDir = unicode_to_utf8_string( GetAppPath().data() ) + "\\plugins";
            Plugin_Init( pluginDir.c_str() );
        }
#else
        {
            std::string pluginDir = StartupDir.empty()
                ? std::string( "plugins" )
                : ( StartupDir + "/plugins" );
            Plugin_Init( pluginDir.c_str() );
        }
#endif

#if !defined( _WIN32 )

        // don't bother with this on Windows
        if ( !ParseCommandLine( argc, argv, &ncWin ) ) { return 0; }

#endif

        for ( auto i = g_Applets.begin(); i != g_Applets.end(); i++ )
        {
            if ( !( *i )->Run() ) { return 0; }
        }

        g_Applets.clear();

        AppRun();

        }

        // clean up
        Plugin_Shutdown();
        RemoveAllWcmTempDirs();

        dbg_printf( "App Quit!!!\n" );

    }
    catch ( cexception* ex )
    {
#ifdef _WIN32
        ::MessageBoxA( 0, ex->message(), "", MB_OK );
#else
        std::printf( "Error: %s\n", ex->message() );
#endif
    }


    return 0;
}
