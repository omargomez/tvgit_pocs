#pragma once

#define Uses_TDialog
#define Uses_TRect
#define Uses_TEvent
#include <tvision/tv.h>

#include <string>

class TInputLine;
class TDirListBox;

// Like TChDirDialog, but only reports the chosen directory: there is no Chdir
// button and the process working directory is left untouched.
class OpenDirDialog : public TDialog
{
public:
    OpenDirDialog( const TRect& bounds, const char *aTitle, ushort histId = 0 ) noexcept;

    // Absolute path accepted with OK; empty if the dialog was cancelled.
    const std::string& getSelectedDir() const { return selectedDir; }
    bool hasSelectedDir() const { return !selectedDir.empty(); }

    virtual void handleEvent( TEvent& event ) override;
    virtual Boolean valid( ushort command ) override;
    virtual void sizeLimits( TPoint& min, TPoint& max ) override;

protected:
    OpenDirDialog( StreamableInit streamableInit ) noexcept;

private:
    // 'dir' must end with a separator; it is trimmed in place for display.
    void showDirectory( char *dir );

    std::string selectedDir;
    TInputLine *dirInput = nullptr;
    TDirListBox *dirList = nullptr;
};
