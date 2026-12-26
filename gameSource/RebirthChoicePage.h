#ifndef REBIRTH_CHOICE_PAGE_INCLUDED
#define REBIRTH_CHOICE_PAGE_INCLUDED

#include "GamePage.h"
#include "TextButton.h"
#include "yumRebirthComponent.h"

#include "minorGems/ui/event/ActionListener.h"


class RebirthChoicePage : public GamePage, public ActionListener {
    public:
        RebirthChoicePage();

        void showReviewButton( char inShow );

        void actionPerformed( GUIComponent *inTarget ) override;
        void drawUnderComponents( doublePair inViewCenter, double inViewSize ) override;
        void draw( doublePair inViewCenter, double inViewSize ) override;
        void makeActive( char inFresh ) override;
        void keyDown( unsigned char inASCII ) override;

    private:
        TextButton mRebornButton;
        TextButton mSettingsButton;
        TextButton mMenuButton;
        TextButton mQuitButton;

        TextButton mFriendsButton;
        TextButton mGenesButton;
        TextButton mReviewButton;
        TextButton mTutorialButton;
        yumRebirthComponent mYumRebirth;
    };

#endif
