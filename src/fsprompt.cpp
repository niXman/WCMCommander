/*
 * Part of WCM Commander
 * https://github.com/corporateshark/WCMCommander
 * wcm@linderdaum.com
 */

#ifdef _WIN32
#  include <winsock2.h>
#endif

#include "fsprompt.h"

#include "ltext.h"
#include "ncdialogs.h"
#include "nceditline.h"
#include "string-util.h"

class FSPromptDialog: public NCVertDialog
{
    Layout iL;
    SButton m_show_password;
    bool m_has_password;
public:
    struct Node
    {
        clPtr<StaticLine> prompt;
        clPtr<EditLine> ansver;
        bool is_password = false;
    };
    StaticLine message;
    ccollect<Node > list;

    FSPromptDialog( PromptCBData* data );
    virtual bool Command( int id, int subId, Win* win, void* data );
    virtual ~FSPromptDialog();
};

FSPromptDialog::~FSPromptDialog() {}

FSPromptDialog::FSPromptDialog( PromptCBData* data )
    :  NCVertDialog( 0, data->parent, data->header, bListOkCancel )
    ,iL( 16, 3 )
    ,m_show_password(
        0
        ,this
        ,utf8_to_unicode( _LT( "Show &password" ) ).data()
        ,0
        ,false
    )
    ,m_has_password( false )
    ,message( 0, this, data->message )
{
    if ( data->message[0] )
    {
        iL.AddWin( &message,  0, 0, 0, 1 );
        message.Enable();
        message.Show();
    }

    int n = data->count;

    if ( n > 16 ) { n = 16; }

    for ( int i = 0; i < n; i++ )
    {
        Node node;
        node.prompt = new StaticLine(
            0
            ,this
            ,utf8str_to_unicode( data->prompts[i].prompt ).data()
        );
        node.ansver = new EditLine( 0, this, 0, 0, 16 );
        node.is_password = !data->prompts[i].visible;

        if ( node.is_password )
        {
            node.ansver->SetPasswordMode( true );
            m_has_password = true;
        }

        iL.AddWin( node.prompt.ptr(),  i + 1, 0, i + 1, 0 );
        iL.AddWin( node.ansver.ptr(),  i + 1, 1, i + 1, 1 );

        node.prompt->Enable();
        node.prompt->Show();
        node.ansver->Enable();
        node.ansver->Show();

        if ( i == 0 ) { node.ansver->SetFocus(); }

        order.append( node.ansver.ptr() );

        list.append( node );
    }

    if ( m_has_password )
    {
        const int row = n + 1;
        iL.AddWin( &m_show_password, row, 0, row, 1 );
        m_show_password.Enable();
        m_show_password.Show();
        order.append( &m_show_password );
    }

    AddLayout( &iL );
    SetEnterCmd( CMD_OK );
}

bool FSPromptDialog::Command( int id, int subId, Win* win, void* data )
{
    if ( id == CMD_SBUTTON_INFO && win == &m_show_password )
    {
        const bool show = m_show_password.IsSet();

        for ( int i = 0; i < list.count(); i++ )
        {
            if ( list[i].is_password )
            {
                list[i].ansver->SetPasswordMode( !show );
            }
        }

        return true;
    }

    return NCVertDialog::Command( id, subId, win, data );
}

bool GetPromptAnswer( PromptCBData* data )
{
    FSPromptDialog dlg( data );

    if ( dlg.DoModal() != CMD_OK ) { return false; }

    for ( int i = 0; i < dlg.list.count(); i++ )
    {
        data->prompts[i].prompt = dlg.list[i].ansver->GetTextStr();
    }

    return true;
}
