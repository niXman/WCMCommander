/*
   Copyright (c) by Valery Goryachev (Wal)
*/

#define _CRT_SECURE_NO_DEPRECATE  1
//#include "stdafx.h"
#ifdef MFC_VER
#include <afx.h>
#include <Afxwin.h>
#else
#if defined _WIN32 && !defined __GNUC__
#include <new.h>
#else
#include <new>
#endif
#endif

#include "wal.h"
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cerrno>


namespace wal
{

    void cexception::destroy()
    {
        delete this;
    }

    const char* cexception::message()
    {
        return "exception";
    }

    cexception::~cexception() { }

    const char* cstop_exception::message() { return "stop"; }
    cstop_exception::~cstop_exception() {}

    cmsg::cmsg( const char* s )
    {
        if ( !s ) { return; }

        _msg.resize( std::strlen( s ) + 1 );
        std::strcpy( _msg.data(), s );
    }

    const char* cmsg::message()
    {
        return _msg.data() ? _msg.data() : "<?>";
    }

    cmsg::~cmsg() {}

    void throw_stop()
    {
        throw  new cstop_exception();
    }


#define MAXMSGSTR 4096
    void throw_msg( const char* format, ... )
    {
        char buf[MAXMSGSTR];
        va_list ap;
        va_start( ap, format );
        std::vsnprintf( buf, MAXMSGSTR, format, ap );
        va_end( ap );
        cmsg* p = new cmsg( buf );
        throw p;
    }

    csyserr::csyserr( int _code, const char* msg )
        : cmsg( msg )
    {
        code = _code;
    }

    csyserr::~csyserr() {}

    void throw_syserr( int err, const char* format, ... )
    {
        char buf[MAXMSGSTR * 2] = "";

        if ( err == 0 ) { err = get_sys_error(); }

        if ( format != NULL )
        {
            va_list ap;
            va_start( ap, format );
            std::vsnprintf( buf, MAXMSGSTR, format, ap );
            va_end( ap );
        };

        std::strncat( buf, " (", MAXMSGSTR );

        std::strncat( buf, sys_error_utf8( err ).data(), MAXMSGSTR );

        std::strncat( buf, ")", MAXMSGSTR );

        buf[MAXMSGSTR - 1] = 0;

        csyserr* p = new csyserr( err, buf );

        throw p;
    }


}; //namespace wal
