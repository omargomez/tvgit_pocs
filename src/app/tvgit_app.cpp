/*---------------------------------------------------------*/
/*                                                         */
/*   Turbo Vision Hello World Demo Source File             */
/*                                                         */
/*---------------------------------------------------------*/
/*
 *      Turbo Vision - Version 2.0
 *
 *      Copyright (c) 1994 by Borland International
 *      All Rights Reserved.
 *
 */

#define Uses_MsgBox
#define Uses_TText
#include "tvgit_app.hpp"
#include "open_dialog.hpp"

#include <algorithm>

TVGitApp::TVGitApp() :
    TProgInit( &TVGitApp::initStatusLine,
               &TVGitApp::initMenuBar,
               &TVGitApp::initDeskTop
                         ),
    model(DataAccessFactory::create_root_repo_data_access())
{
}

void TVGitApp::greetingBox()
{
    TDialog *d = new TDialog(TRect( 25, 5, 55, 16 ), "Hello, World!!" );

    d->insert( new TStaticText( TRect( 3, 5, 15, 6 ), "How are you?" ) );
    d->insert( new TButton( TRect( 16, 2, 28, 4 ), "Terrific", cmCancel, bfNormal ) );
    d->insert( new TButton( TRect( 16, 4, 28, 6 ), "Ok", cmCancel, bfNormal ) );
    d->insert( new TButton( TRect( 16, 6, 28, 8 ), "Lousy", cmCancel, bfNormal ) );
    d->insert( new TButton( TRect( 16, 8, 28, 10 ), "Cancel", cmCancel, bfNormal ) );

    deskTop->execView( d );
    destroy(d);
}

void TVGitApp::handleEvent( TEvent& event )
{
    TApplication::handleEvent( event );
    if( event.what == evCommand )
        {
        switch( event.message.command )
            {
            case GreetThemCmd:
                greetingBox();
                clearEvent( event );
                break;
            case FileAddRepoCmd:
                addRepository();
                clearEvent( event );
                break;
            default:
                if( event.message.command >= RepoCommand )
                    {
                    auto repos = model.get_root_repos();
                    size_t index = event.message.command - RepoCommand;
                    if( index < repos.size() )
                        {
                        showBranches( repos[index] );
                        clearEvent( event );
                        }
                    }
                break;
            }
        }
}

void TVGitApp::showBranches(const RootRepo &repo)
{
    auto win = (BranchesDlg *) validView( BranchesDlg::fromBranchRepository( repo ) );
    if( win != 0 )
        {
        win->setDelegate( this );
        deskTop->insert( win );
        }
}

void TVGitApp::onBranchSelected(BranchesDlg *sender, const BranchEntry &branch)
{
    auto win = (CommitsDlg *) validView(new CommitsDlg(sender->repo(), branch));
    // win->delegate = nullptr; // TODO: implement delegate for commits
    win->loadData();
    if( win != 0 )
        {
        // win->setDelegate( this );
        deskTop->insert( win );
        }
}

void TVGitApp::addRepository()
{
    OpenDirDialog *d = (OpenDirDialog *) validView( new OpenDirDialog( TRect( 10, 5, 70, 20 ), "Open Directory" ) );
    
    if( d != 0 ) {
        deskTop->execView( d );
        if (d->hasSelectedDir()) {
            auto selection = d->getSelectedDir();
            auto repoResult = RootRepo::buildFromPath(selection);
            if (repoResult) {
                model.add_root_repo(repoResult.value());
                reloadMenuBar();
            } else {
                showError(repoResult.error().message);
            }

        }
        destroy(d);
    }
}

void TVGitApp::reloadMenuBar()
{
    destroy( menuBar );
    menuBar = initMenuBar( getExtent() );
    insert( menuBar );
}

// Counts the rows TStaticText needs, following its word wrapping rules
static int wrappedLineCount(TStringView text, int width)
{
    int lines = 0;
    size_t pos = 0;
    while( pos < text.size() )
        {
        const size_t lineStart = pos;
        const size_t lineEnd = lineStart + TText::scroll(text.substr(lineStart), width, False);
        size_t wordStart;
        do {
            wordStart = pos;
            while( pos < text.size() && text[pos] == ' ' )
                ++pos;
            while( pos < text.size() && text[pos] != ' ' && text[pos] != '\n' )
                pos += TText::next(text.substr(pos));
            } while( pos < text.size() && pos < lineEnd && text[pos] != '\n' );

        // Wrap the last word, or split it if it's longer than the line
        if( pos > lineEnd )
            pos = wordStart > lineStart ? wordStart : lineEnd;

        while( pos < text.size() && text[pos] == ' ' )
            ++pos;
        if( pos < text.size() && text[pos] == '\n' )
            ++pos;
        ++lines;
        }
    return lines;
}

void TVGitApp::showError(const std::string &message)
{
    const int width = std::min(60, deskTop->size.x);
    // The message area is 5 columns narrower than the dialog, and the frame,
    // margins and button take 6 rows
    const int lines = wrappedLineCount(message, width - 5);
    const int height = std::min(std::max(lines + 6, 9), deskTop->size.y);

    TRect bounds( 0, 0, width, height );
    bounds.move( (deskTop->size.x - width) / 2, (deskTop->size.y - height) / 2 );

    // This overload shows the text as is, so '%' isn't read as a format
    messageBoxRect( bounds, message, mfError | mfOKButton );
}

TMenuBar *TVGitApp::initMenuBar( TRect r )
{
    r.b.y = r.a.y+1;

    auto repos_submenu = TVGitApp::repos_menu();
    return new TMenuBar( r,
      *new TSubMenu( "~F~ile", kbAltF ) +
        *new TMenuItem( "Add Repository", FileAddRepoCmd, kbNoKey ) +
        *new TMenuItem( "E~x~it", cmQuit, cmQuit, hcNoContext, "Alt-X" ) +
    *repos_submenu
        );
}

TStatusLine *TVGitApp::initStatusLine( TRect r )
{
    r.a.y = r.b.y-1;
    return new TStatusLine( r,
        *new TStatusDef( 0, 0xFFFF ) +
            *new TStatusItem( "~Alt-X~ Exit", kbAltX, cmQuit ) +
            *new TStatusItem( 0, kbF10, cmMenu )
            );
}

TSubMenu *TVGitApp::repos_menu() {
    TSubMenu* result = new TSubMenu( "~R~epositories", kbAltR );
    
    auto repos = DataAccessFactory::create_root_repo_data_access()->get_root_repos();
    auto count = 0;
    for (const auto& r : repos) {
        *result + *new TMenuItem( r.name.c_str(), RepoCommand + count, kbNoKey );
        count++;
    }
    
    return result;
}
