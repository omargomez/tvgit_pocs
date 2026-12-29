#define Uses_MsgBox
#define Uses_TButton
#define Uses_TDialog
#define Uses_TDirCollection
#define Uses_TDirEntry
#define Uses_TDirListBox
#define Uses_TEvent
#define Uses_THistory
#define Uses_TInputLine
#define Uses_TKeys
#define Uses_TLabel
#define Uses_TRect
#define Uses_TScrollBar
#include <tvision/tv.h>

#include <cstring>
#include <filesystem>

#include "open_dialog.hpp"

namespace {

// TDirListBox::setState() casts its owner to TChDirDialog to reach the Chdir
// button, so it must be bypassed when any other dialog owns the list.
class OpenDirListBox : public TDirListBox
{
public:
    using TDirListBox::TDirListBox;

    virtual void setState( ushort aState, Boolean enable ) override
    {
        TListBox::setState( aState, enable );
    }

    virtual void handleEvent( TEvent& event ) override
    {
        // Enter browses into the highlighted directory instead of pressing OK.
        if( event.what == evKeyDown && event.keyDown.keyCode == kbEnter )
            {
            selectItem( focused );
            clearEvent( event );
            }
        else
            TDirListBox::handleEvent( event );
    }
};

// Same form TChDirDialog uses: backslash separated, no drive letter on Unix.
void getCurrentDir( char *dir )
{
    getCurDir( dir );
#if defined( _TV_UNIX )
    memmove( dir, dir + 2, strlen( dir ) - 2 + 1 );
#endif
}

bool isSeparator( char c )
{
    return c == '\\' || c == '/';
}

// Keeps the separator of a root directory ("/" or "C:\").
void trimEndSeparator( char *path )
{
    size_t len = strlen( path );
    if( len > 1 && isSeparator( path[len-1] ) && path[len-2] != ':' )
        path[len-1] = EOS;
}

}

OpenDirDialog::OpenDirDialog( const TRect& bounds, const char *aTitle, ushort histId ) noexcept :
    TWindowInit( &TDialog::initFrame ),
    TDialog( bounds, aTitle )
{
    flags |= wfGrow;

    dirInput = new TInputLine( TRect( 3, 3, size.x - 6, 4 ), MAXPATH-1 );
    dirInput->growMode = gfGrowHiX;
    insert( dirInput );
    insert( new TLabel( TRect( 2, 2, 17, 3 ), "Directory ~n~ame", dirInput ) );
    THistory *history = new THistory( TRect( size.x - 6, 3, size.x - 3, 4 ), dirInput, histId );
    history->growMode = gfGrowLoX | gfGrowHiX;
    insert( history );

    TScrollBar *sb = new TScrollBar( TRect( size.x - 16, 6, size.x - 15, size.y - 2 ) );
    insert( sb );
    dirList = new OpenDirListBox( TRect( 3, 6, size.x - 16, size.y - 2 ), sb );
    dirList->growMode = gfGrowHiX | gfGrowHiY;
    insert( dirList );
    insert( new TLabel( TRect( 2, 5, 17, 6 ), "Directory ~t~ree", dirList ) );

    TButton *okButton = new TButton( TRect( size.x - 13, 6, size.x - 3, 8 ), "O~K~", cmOK, bfDefault );
    okButton->growMode = gfGrowLoX | gfGrowHiX;
    insert( okButton );

    TButton *revertButton = new TButton( TRect( size.x - 13, 9, size.x - 3, 11 ), "~R~evert", cmRevert, bfNormal );
    revertButton->growMode = gfGrowLoX | gfGrowHiX;
    insert( revertButton );

    char curDir[MAXPATH];
    getCurrentDir( curDir );
    showDirectory( curDir );

    selectNext( False );
}

OpenDirDialog::OpenDirDialog( StreamableInit streamableInit ) noexcept :
    TWindowInit( &TDialog::initFrame ),
    TDialog( streamableInit )
{
}

void OpenDirDialog::showDirectory( char *dir )
{
    dirList->newDirectory( dir );
    trimEndSeparator( dir );
    strnzcpy( dirInput->data, dir, dirInput->maxLen + 1 );
    dirInput->drawView();
}

void OpenDirDialog::handleEvent( TEvent& event )
{
    TDialog::handleEvent( event );
    if( event.what != evCommand )
        return;

    char curDir[MAXPATH];
    switch( event.message.command )
        {
        case cmRevert:
            getCurrentDir( curDir );
            break;
        case cmChangeDir: // Sent by the directory tree.
            strnzcpy( curDir, dirList->list()->at( dirList->focused )->dir(), MAXPATH );
            if( strcmp( curDir, "Drives" ) != 0 && !isSeparator( curDir[strlen( curDir )-1] ) )
                strnzcat( curDir, "\\", MAXPATH );
            break;
        default:
            return;
        }
    showDirectory( curDir );
    dirList->select();
    clearEvent( event );
}

Boolean OpenDirDialog::valid( ushort command )
{
    if( command != cmOK )
        return TDialog::valid( command );

    char path[MAXPATH];
    strnzcpy( path, dirInput->data, MAXPATH );
    fexpand( path ); // Also converts to forward slashes on Unix.
    trimEndSeparator( path );

    std::error_code ec;
    if( !std::filesystem::is_directory( path, ec ) )
        {
        messageBox( mfError | mfOKButton, "Invalid directory: '%s'.", path );
        return False;
        }
    selectedDir = path;
    return True;
}

void OpenDirDialog::sizeLimits( TPoint& min, TPoint& max )
{
    TDialog::sizeLimits( min, max );
    min.x = 48;
    min.y = 15;
}
