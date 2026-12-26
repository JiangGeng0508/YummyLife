#ifndef FINAL_MESSAGE_PAGE_INCLUDED
#define FINAL_MESSAGE_PAGE_INCLUDED

#include "GamePage.h"
#include "TextButton.h"
#include "message.h"
#include "minorGems/ui/event/ActionListener.h"


class FinalMessagePage : public GamePage, ActionListener {
    public:
        FinalMessagePage();

        void actionPerformed( GUIComponent *inTarget ) override;

        // A new message clears old details.
        void setMessageKey( const char *inKey );

        // Already translated. Copied internally, NULL clears the details.
        void setSubMessage( const char *inSubMessage );

        void makeActive( char inFresh ) override;
        void draw( doublePair inViewCenter, double inViewSize ) override;

    private:
        MenuMessage mMessage, mSubMessage;
        TextButton mQuitButton;
    };

#endif
