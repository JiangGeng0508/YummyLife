#ifndef EXTENDED_MESSAGE_PAGE_INCLUDED
#define EXTENDED_MESSAGE_PAGE_INCLUDED

#include "GamePage.h"
#include "TextButton.h"
#include "minorGems/ui/event/ActionListener.h"

#include <string>
#include <vector>


class ExtendedMessagePage : public GamePage, public ActionListener {
    public:
        ExtendedMessagePage();

        void setMessageKey( const char *inMessageKey );
        // Already translated. The caller retains ownership.
        void setSubMessage( const char *inMessage );
        void showMenuButton( char inShow );

        void actionPerformed( GUIComponent *inTarget ) override;
        void keyDown( unsigned char inASCII ) override;
        void drawUnderComponents( doublePair inViewCenter, double inViewSize ) override;

    private:
        TextButton mOKButton;
        TextButton mMenuButton;
        const char *mMessageKey;
        std::vector<std::string> mLines;
    };

#endif
