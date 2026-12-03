/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#ifdef _WIN32
#	define _CRT_SECURE_NO_WARNINGS
#endif

#include "file-util.h"
#include "ncwin.h"
#include "string-util.h"
#include "vfs.h"
#include "vfs-sftp.h"
#include "vfs-uri.h"
#include "fileopers.h"

#include <inttypes.h>  // for PRIX64 macro (and INT64_C macro from stdint.h)
#include <unordered_map>
#include <vector>

namespace wal
{
unsigned GetTickMiliseconds();
} // namespace wal


/// Next Temp directory ID, incremented each time a new Temp directory is created
static int g_NextTempDirId = 1;

/// Temp directories ID to URI global list
static std::unordered_map<int, std::vector<unicode_t>> g_TempDirUriList;


bool DeleteDirRecursively( FS* fs, FSPath path );

bool DeleteListRecursively( FS* fs, FSPath path, FSList& list )
{
    const int cnt = path.Count();
    int ret_err;

    for ( FSNode* node = list.First(); node; node = node->next )
    {
        if ( node->extType )
        {
            continue;
        }

        path.SetItemStr( cnt, node->Name() );

        if ( node->IsDir() && !node->st.IsLnk() )
        {
            if ( !DeleteDirRecursively( fs, path ) )
            {
                return false;
            }
        }
        else if ( fs->Delete( path, &ret_err, nullptr ) != 0 )
        {
            return false;
        }
    }

    return true;
}

/// Deletes dir recursively
bool DeleteDirRecursively( FS* fs, FSPath path )
{
    FSList list;
    int ret_err;
    int ret = fs->ReadDir( &list, path, &ret_err, nullptr );
    if ( ret == 0 )
    {
        DeleteListRecursively( fs, path, list );
        return ( fs->RmDir( path, &ret_err, nullptr ) == 0 );
    }

    return false;
}


#ifdef _WIN32

std::vector<unicode_t> GetHomeUriWin()
{
    wchar_t homeDrive[0x100];
    wchar_t homePath[0x100];
    int l1 = ::GetEnvironmentVariableW( L"HOMEDRIVE", homeDrive, 0x100 );
    int l2 = ::GetEnvironmentVariableW( L"HOMEPATH", homePath, 0x100 );

    if ( l1 > 0 && l1 < 0x100 && l2 > 0 && l2 < 0x100 )
    {
        return carray_cat<unicode_t>( Utf16ToUnicode( homeDrive ).data(), Utf16ToUnicode( homePath ).data() );
    }

    return std::vector<unicode_t>();
}

std::vector<unicode_t> GetTempUriWin()
{
    wchar_t TempPath[0x100];
    int l1 = ::GetEnvironmentVariableW( L"TMP", TempPath, 0x100 );

    if ( l1 > 0 && l1 < 0x100 )
    {
        return Utf16ToUnicode( TempPath );
    }

    l1 = ::GetEnvironmentVariableW( L"TEMP", TempPath, 0x100 );

    if ( l1 > 0 && l1 < 0x100 )
    {
        return Utf16ToUnicode( TempPath );
    }

    return std::vector<unicode_t>();
}

#endif // _WIN32


bool GetSysTempDir( clPtr<FS>* fs, FSPath* path )
{
#ifdef _WIN32
    std::vector<unicode_t> TempUri = GetTempUriWin();

    if ( TempUri.data() )
    {
        *fs = ParzeURI( TempUri.data(), *path, std::vector<clPtr<FS>>() );
        
        return !fs->IsNull();
    }

    return false;

#else
    const sys_char_t* Temp = (sys_char_t*) std::getenv( "TMPDIR" );
    if ( !Temp )
    {
        /*
         * The Filesystem Hierarchy Standard version 3.0 says:
         * /tmp : Temporary files
         * The /tmp directory must be made available for programs that require temporary files.
         */
        Temp = (sys_char_t*) "/tmp";
    }


    path->Set( sys_charset_id, Temp );
    *fs = new FSSys();
    return true;
#endif
}

int CreateWcmTempDir( clPtr<FS>* fs, FSPath* path )
{
    if ( !GetSysTempDir( fs, path ) )
    {
        return 0;
    }

    const int Id = g_NextTempDirId++;

    std::time_t TimeInSeconds = std::time( 0 ); // get time now

    // convert current time from int64 to hex form
    // got from here: http://stackoverflow.com/questions/7240391/decimal-to-hex-for-int64-in-c
    char Buf[128];
    std::sprintf( Buf, "WCM%" PRIx64 ".%d", (int64_t)TimeInSeconds, Id );

    path->Push( CS_UTF8, Buf );
    
    int ret_err;
    if ( fs->Ptr()->MkDir( *path, 0777, &ret_err, nullptr ) == 0 )
    {
        // store created temp dir for later cleanup
        g_TempDirUriList[Id] = new_unicode_str( (*fs)->Uri( *path ).GetUnicode() );
    }

    return Id;
}

void RemoveWcmTempDir( const int Id )
{
    auto iter = g_TempDirUriList.find( Id );

    if ( iter != g_TempDirUriList.end() )
    {
        std::vector<unicode_t> TempUri = iter->second;

        if ( TempUri.data() )
        {
            FSPath path;
            clPtr<FS> fs = ParzeURI( TempUri.data(), path, std::vector<clPtr<FS>>() );
            
            DeleteDirRecursively( fs.Ptr(), path );
        }
    }
}

void RemoveAllWcmTempDirs()
{
    for ( auto &iter : g_TempDirUriList )
    {
        std::vector<unicode_t> TempUri = iter.second;

        if ( TempUri.data() )
        {
            FSPath path;
            clPtr<FS> fs = ParzeURI( TempUri.data(), path, std::vector<clPtr<FS>>() );

            DeleteDirRecursively( fs.Ptr(), path );
        }
    }
}

void OpenHomeDir( PanelWin* p )
{
#ifdef _WIN32
    std::vector<unicode_t> homeUri = GetHomeUriWin();

    if ( homeUri.data() )
    {
        const std::vector<clPtr<FS>> checkFS =
        {
            p->GetFSPtr(),
            p->GetNCWin()->GetOtherPanel( p )->GetFSPtr()
        };

        FSPath path;
        clPtr<FS> fs = ParzeURI( homeUri.data(), path, checkFS );

        if ( fs.IsNull() )
        {
            char buf[4096];
            FSString name = homeUri.data();
            Lsnprintf( buf, sizeof( buf ), "bad home path: %s\n", name.GetUtf8() );
            NCMessageBox( p->GetNCWin(), "Home", buf, true );
        }
        else
        {
            p->LoadPath( fs, path, 0, 0, PanelWin::SET );
        }
    }

#else
    const sys_char_t* home = (sys_char_t*) std::getenv( "HOME" );
    if ( !home )
    {
        return;
    }

    FSPath path( sys_charset_id, home );
    p->LoadPath( new FSSys(), path, 0, 0, PanelWin::SET );
#endif
}


//////////////////////////////// Load file data

static constexpr int64_t k_load_progress_min_size = 512 * 1024;
static constexpr int k_load_progress_signal = 2;
static constexpr int k_load_buffer_size = 512 * 1024;
static constexpr unicode_t k_load_progress_width_probe[] = L"999.9 GiB / 999.9 GiB";

static std::string format_byte_size( int64_t bytes )
{
    if ( bytes < 0 ) {
        return "?";
    }

    const int64_t k_kib = 1024;
    const int64_t k_mib = k_kib * 1024;
    const int64_t k_gib = k_mib * 1024;

    if ( bytes >= k_gib ) {
        return ToString( double( bytes ) / double( k_gib ), 1 ) + " GiB";
    }

    if ( bytes >= k_mib ) {
        return ToString( double( bytes ) / double( k_mib ), 1 ) + " MiB";
    }

    if ( bytes >= k_kib ) {
        return ToString( double( bytes ) / double( k_kib ), 1 ) + " KiB";
    }

    return ToString( bytes ) + " B";
}


class LoadFileDataThreadData : public OperData
{
public:
    clPtr<FS>& m_SrcFs;
    FSPath& m_SrcPath;
    clPtr<FS>& m_DstFs;
    FSPath& m_DstPath;
    FSString m_ErrorString;
    int64_t m_TotalBytes;
    int64_t m_DoneBytes;
    bool m_ShowProgress;
    bool m_Success;

    LoadFileDataThreadData(
        NCDialogParent* p
        ,clPtr<FS>& srcFs
        ,FSPath& srcPath
        ,clPtr<FS>& dstFs
        ,FSPath& dstPath
        ,int64_t totalBytes
        ,bool showProgress)
        : OperData( p )
        , m_SrcFs( srcFs )
        , m_SrcPath( srcPath )
        , m_DstFs( dstFs )
        , m_DstPath( dstPath )
        , m_ErrorString( "" )
        , m_TotalBytes( totalBytes )
        , m_DoneBytes( 0 )
        , m_ShowProgress( showProgress )
        , m_Success( false )
    {}
};


class LoadFileDataThread : public OperFileThread
{
public:
    LoadFileDataThread( const char* opName, NCDialogParent* par, OperThreadNode* n )
        : OperFileThread( opName, par, n )
    {}

    virtual void Run() override;
};

struct LoadScpProgressCtx
{
    LoadFileDataThreadData* data;
    OperThreadNode* node;
    bool showProgress;
    unsigned lastMs;
};

static void load_scp_progress( void* ctx, int64_t done, int64_t total )
{
    auto* c = static_cast<LoadScpProgressCtx*>( ctx );

    {
        MutexLock lock( c->node->GetMutex() );

        if ( c->node->NBStopped() ) {
            return;
        }

        c->data->m_DoneBytes = done;

        if ( total >= 0 ) {
            c->data->m_TotalBytes = total;
        }
    }

    if ( !c->showProgress ) {
        return;
    }

    const unsigned now = wal::GetTickMiliseconds();

    if ( c->lastMs != 0 && now - c->lastMs < 100 ) {
        return;
    }

    c->lastMs = now;
    c->node->SendSignal( k_load_progress_signal );
}

void LoadFileDataThread::Run()
{
    MutexLock lock( Node().GetMutex() ); //!!!

    if ( Node().NBStopped() ) {
        return;
    }

    LoadFileDataThreadData* Data = ( (LoadFileDataThreadData*)Node().Data() );
    clPtr<FS>& srcFs = Data->m_SrcFs;
    FSPath& srcPath = Data->m_SrcPath;
    clPtr<FS>& dstFs = Data->m_DstFs;
    FSPath& dstPath = Data->m_DstPath;
    const bool showProgress = Data->m_ShowProgress;
    lock.Unlock();

    int ret_error = 0;

#ifdef LIBSSH2_EXIST
    if ( srcFs->Type() == FS::SFTP ) {
        LoadScpProgressCtx progressCtx;
        progressCtx.data = Data;
        progressCtx.node = &Node();
        progressCtx.showProgress = showProgress;
        progressCtx.lastMs = 0;

        const int scpRet = static_cast<FSSftp*>( srcFs.Ptr() )->FetchFile(
            srcPath
            ,dstFs.Ptr()
            ,dstPath
            ,&ret_error
            ,Info()
            ,load_scp_progress
            ,&progressCtx
        );

        if ( scpRet == 0 ) {
            lock.Lock();
            Data->m_Success = true;
            lock.Unlock();

            if ( showProgress ) {
                Node().SendSignal( k_load_progress_signal );
            }

            return;
        }

        if ( scpRet == -2 ) {
            return;
        }
    }
#endif

    int in = -1;
    int out = -1;

    try {
        in = srcFs->OpenRead( srcPath, FS::SHARE_READ, &ret_error, Info() );

        if ( in < 0 ) {
            throw_msg( "%s", srcFs->StrError( ret_error ).GetUtf8() );
        }

        out = dstFs->OpenCreate( dstPath, true, 0666, 0, &ret_error, Info() );

        if ( out < 0 ) {
            throw_msg( "%s", dstFs->StrError( ret_error ).GetUtf8() );
        }

        std::vector<char> buf( k_load_buffer_size );
        unsigned lastProgressMs = 0;

        while ( true ) {
            lock.Lock();

            if ( Node().NBStopped() ) {
                lock.Unlock();
                break;
            }

            lock.Unlock();

            const int n = srcFs->Read(
                in
                ,buf.data()
                ,static_cast<int>( buf.size() )
                ,&ret_error
                ,Info()
            );

            if ( n < 0 ) {
                throw_msg( "Can't load file:\n%s", srcFs->StrError( ret_error ).GetUtf8() );
            }

            if ( n == 0 ) {
                lock.Lock();
                Data->m_Success = true;
                lock.Unlock();

                if ( showProgress ) {
                    Node().SendSignal( k_load_progress_signal );
                }

                break;
            }

            const int b = dstFs->Write( out, buf.data(), n, &ret_error, Info() );

            if ( b < 0 ) {
                throw_msg( "Can't write file:\n%s", dstFs->StrError( ret_error ).GetUtf8() );
            }

            if ( b != n ) {
                throw_msg( "Cannot save data, maybe disk is full" );
            }

            if ( showProgress ) {
                lock.Lock();
                Data->m_DoneBytes += n;
                lock.Unlock();

                const unsigned now = wal::GetTickMiliseconds();

                if ( lastProgressMs == 0 || now - lastProgressMs >= 100 ) {
                    lastProgressMs = now;
                    Node().SendSignal( k_load_progress_signal );
                }
            }
        }

        srcFs->Close( in, 0, Info() );
        in = -1;

        dstFs->Close( out, 0, Info() );
        out = -1;
    }
    catch ( ... ) {
        if ( in >= 0 ) {
            srcFs->Close( in, 0, Info() );
        }

        if ( out >= 0 ) {
            dstFs->Close( out, 0, Info() );
        }

        throw;
    }
}


void LoadFileDataThreadFunc( OperThreadNode* node )
{
    try {
        MutexLock lock( node->GetMutex() );

        if ( !node->Data() ) {
            return;
        }

        LoadFileDataThreadData* Data = ( (LoadFileDataThreadData*)node->Data() );
        LoadFileDataThread thread( "Load file", Data->Parent(), node );
        lock.Unlock();

        try {
            thread.Run();
        }
        catch ( cexception* ex ) {
            lock.Lock(); //!!!

            if ( !node->NBStopped() ) {
                Data->m_ErrorString = ex->message();
            }

            lock.Unlock();
            ex->destroy();
        }
    }
    catch ( cexception* ex ) {
        std::fprintf( stderr, "ERR!!! Exception in LoadFileDataThreadFunc - '%s'\n", ex->message() );
        ex->destroy();
    }
    catch ( ... ) {
        std::fprintf( stderr, "ERR!!! Unhandled exception in LoadFileDataThreadFunc\n" );
    }
}


class LoadFileDataThreadDlg : public NCDialog
{
public:
    LoadFileDataThreadData m_Data;
    StaticLine m_Progress;
    int m_ProgressWidthPx;

    LoadFileDataThreadDlg(
        NCDialogParent* parent
        ,clPtr<FS>& srcFs
        ,FSPath& srcPath
        ,clPtr<FS>& dstFs
        ,FSPath& dstPath
        ,int64_t totalBytes
        ,bool showProgress)
        : NCDialog( 0, parent, utf8_to_unicode( "Loading file" ).data(), bListCancel )
        , m_Data( parent, srcFs, srcPath, dstFs, dstPath, totalBytes, showProgress )
        , m_Progress( 0, this, k_load_progress_width_probe, 0, StaticLine::LEFT )
        , m_ProgressWidthPx( 0 )
    {
        if ( showProgress ) {
            {
                wal::GC gc( &m_Progress );
                m_ProgressWidthPx = GetStaticTextExtent(
                    gc
                    ,k_load_progress_width_probe
                    ,m_Progress.GetFont()
                ).x;
                m_ProgressWidthPx *= 2;
            }

            ApplyProgressWidth();
            AddWin( &m_Progress );
            m_Progress.Show();
            m_Progress.Enable();
            UpdateProgressText();
            SetPosition();
        }
    }

    void ApplyProgressWidth()
    {
        if ( m_ProgressWidthPx <= 0 ) {
            return;
        }

        LSize ls = m_Progress.GetLSize();
        ls.x.minimal = m_ProgressWidthPx;
        ls.x.maximal = m_ProgressWidthPx;
        ls.x.ideal = m_ProgressWidthPx;
        m_Progress.SetLSize( ls );
    }

    void UpdateProgressText()
    {
        std::string text = format_byte_size( m_Data.m_DoneBytes );

        if ( m_Data.m_TotalBytes >= 0 ) {
            text += " / ";
            text += format_byte_size( m_Data.m_TotalBytes );
        }

        m_Progress.SetTextUtf8( text );
        ApplyProgressWidth();
    }

    virtual void OperThreadSignal( int info ) override
    {
        if ( info != k_load_progress_signal || !m_Data.m_ShowProgress ) {
            return;
        }

        UpdateProgressText();
        RecalcLayouts();
        SetPosition();
        m_Progress.Invalidate();
    }

    virtual void OperThreadStopped() override;

    virtual void OnCancel() override
    {
        SetStopFlag();
    }
};

void LoadFileDataThreadDlg::OperThreadStopped()
{
    if ( !m_Data.m_ErrorString.IsEmpty() ) {
        NCMessageBox(
            (NCDialogParent*)Parent()
            ,"Failed to load file data"
            ,m_Data.m_ErrorString.GetUtf8()
            ,true
        );
        EndModal( 0 );

        return;
    }

    EndModal( m_Data.m_Success ? CMD_OK : CMD_CANCEL );
}


int LoadToTempFile( NCDialogParent* parent, clPtr<FS>* fs, FSPath* path )
{
    clPtr<FS> TempFs;
    FSPath TempPath;
    const int TempId = CreateWcmTempDir( &TempFs, &TempPath );

    if ( !TempId ) {
        return 0;
    }

    FSPath DstPath = TempPath;
    DstPath.Push( CS_UTF8, path->GetItem( path->Count() - 1 )->GetUtf8() );

    int64_t totalBytes = -1;
    {
        FSStat st;
        int err = 0;

        if ( ( *fs )->Stat( *path, &st, &err, nullptr ) == 0 ) {
            totalBytes = st.size;
        }
    }

    const bool showProgress =
        ( totalBytes < 0 ) || ( totalBytes >= k_load_progress_min_size );

    LoadFileDataThreadDlg dlg(
        parent
        ,*fs
        ,*path
        ,TempFs
        ,DstPath
        ,totalBytes
        ,showProgress
    );
    dlg.RunNewThread( "Load file", LoadFileDataThreadFunc, &dlg.m_Data );
    dlg.DoModal();

    if ( !dlg.m_Data.m_Success ) {
        RemoveWcmTempDir( TempId );

        return 0;
    }

    *fs = TempFs;
    *path = DstPath;

    return TempId;
}
