#include "RebirthChoicePage.h"

#include "buttonStyle.h"
#include "fitnessScore.h"
#include "lifeTokens.h"
#include "message.h"
#include "settingsToggle.h"
#include "yummyLife.h"

#include "minorGems/game/drawUtils.h"
#include "minorGems/game/game.h"
#include "minorGems/util/SettingsManager.h"


extern Font *mainFont;
extern Font *smallFont;
extern SpriteHandle instructionsSprite;


RebirthChoicePage::RebirthChoicePage()
        : mRebornButton( mainFont, 0, 64, translate( "reborn" ) ),
          mSettingsButton( mainFont, 0, -32, translate( "settingsButton" ) ),
          mMenuButton( mainFont, 0, -128, translateWithDefault( "mainMenu", "MAIN MENU" ) ),
          mQuitButton( mainFont, 0, -224, translate( "quit" ) ),
          mFriendsButton( mainFont, -408, 64, translate( "friendsButton" ) ),
          mGenesButton( mainFont, -408, -32, translate( "geneticHistoryButton" ) ),
          mReviewButton( mainFont, -408, -128, translate( "postReviewButton" ) ),
          mTutorialButton( mainFont, -408, -224, translate( "tutorial" ) ),
          mYumRebirth( mainFont, 256, 64, 0, -76, yumRebirthComponent::Sidebar ) {

    // The kiosk has just one action, including when a tutorial is unfinished.
    for( auto *button : { &mRebornButton, &mTutorialButton } ) {
        setButtonStyle( button );
        addComponent( button );
        button->addActionListener( this );
        }
    mRebornButton.setSize( 260, 60 );
    mRebornButton.setMouseOverTip(
        translateWithDefault( "rebornTip", "START ANOTHER LIFE WITH THE SAME SPAWN SETTINGS" ), true );
    mTutorialButton.setMouseOverTip(
        translateWithDefault( "replayTutorialTip", "START THE TUTORIAL AGAIN" ), true );

    if( isHardToQuitMode() ) {
        mRebornButton.setPosition( 0, -200 );
        return;
        }

    for( auto *button : { &mSettingsButton, &mMenuButton } ) {
        setButtonStyle( button );
        button->setSize( 260, 60 );
        addComponent( button );
        button->addActionListener( this );
        }
    for( auto *button : { &mQuitButton, &mFriendsButton, &mGenesButton, &mReviewButton } ) {
        setDarkButtonStyle( button );
        addComponent( button );
        button->addActionListener( this );
        }
    addComponent( &mYumRebirth );
    mQuitButton.setSize( 260, 60 );
    mFriendsButton.setSize( 336, 60 );
    mGenesButton.setSize( 336, 60 );

    mSettingsButton.setMouseOverTip(
        translateWithDefault( "gameSettingsTip", "CHANGE GAME SETTINGS" ) );
    mMenuButton.setMouseOverTip(
        translateWithDefault( "returnToMenuTip", "RETURN TO THE MAIN MENU" ) );
    mQuitButton.setMouseOverTip(
        translateWithDefault( "quitGameTip", "CLOSE THE GAME" ) );
    mFriendsButton.setMouseOverTip( translate( "friendsTip" ), true );
    mGenesButton.setMouseOverTip( translate( "genesTip" ) );
    mReviewButton.setMouseOverTip(
        translateWithDefault( "editReviewTip", "WRITE OR EDIT YOUR REVIEW" ) );
    }


void RebirthChoicePage::showReviewButton( char inShow ) {
    // game.cpp checks the configured review server once, at startup.
    mReviewButton.setVisible( inShow );
    }


void RebirthChoicePage::actionPerformed( GUIComponent *inTarget ) {
    if( inTarget == &mRebornButton ) setSignal( "reborn" );
    else if( inTarget == &mSettingsButton ) setSignal( "settings" );
    else if( inTarget == &mMenuButton ) setSignal( "menu" );
    else if( inTarget == &mQuitButton ) setSignal( "quit" );
    else if( inTarget == &mFriendsButton ) setSignal( "friends" );
    else if( inTarget == &mGenesButton ) setSignal( "genes" );
    else if( inTarget == &mReviewButton ) setSignal( "review" );
    else if( inTarget == &mTutorialButton ) setSignal( "tutorial" );
    }


void RebirthChoicePage::keyDown( unsigned char inASCII ) {
    if( ( inASCII == 10 || inASCII == 13 ) && !isAnySignalSet() ) {
        actionPerformed( mRebornButton.isVisible() ? &mRebornButton : &mTutorialButton );
        }
    }


void RebirthChoicePage::makeActive( char inFresh ) {
    if( !inFresh ) return;

    int tutorialDone = SettingsManager::getIntSetting( "tutorialDone", 0 );
    useContentSettings();
    int tutorialEnabled = SettingsManager::getIntSetting( "tutorialEnabled", 0 );
    useMainSettings();

    bool restart = tutorialEnabled && !tutorialDone;
    mRebornButton.setVisible( !restart );
    mTutorialButton.setVisible( restart || ( tutorialEnabled && !isHardToQuitMode() ) );
    mTutorialButton.setLabelText( translate( restart ? "restartTutorial" : "tutorial" ) );
    mTutorialButton.setSize( 336, 60 );
    if( restart ) {
        doublePair pos = mRebornButton.getPosition();
        mTutorialButton.setPosition( pos.x, pos.y );
        setButtonStyle( &mTutorialButton );
        }
    else {
        mTutorialButton.setPosition( -408, mReviewButton.isVisible() ? -224 : -128 );
        setDarkButtonStyle( &mTutorialButton );
        }

    if( isHardToQuitMode() ) return;

    triggerLifeTokenUpdate();
    triggerFitnessScoreUpdate();
    mYumRebirth.onMakeActive();

    int posted = SettingsManager::getIntSetting( "reviewPosted", 0 );
    mReviewButton.setLabelText( translate( posted ? "updateReviewButton" : "postReviewButton" ) );
    mReviewButton.setSize( 336, 60 );
    }


static void drawHeading( const char *inLabel, double inX, double inWidth ) {
    setDrawColor( 1, 0.75, 0.2, 1 );
    mainFont->drawString( inLabel, { inX, 162 }, alignCenter );
    drawRect( inX - inWidth / 2, 134, inX + inWidth / 2, 136 );
    }


void RebirthChoicePage::drawUnderComponents( doublePair inViewCenter, double inViewSize ) {
    if( isHardToQuitMode() ) return;

    // Leave the frozen world visible around the choices. The user can set
    // the world dimming very low, so give the labels their own backdrop.
    setDrawColor( 0, 0, 0, 0.65 );
    drawRect( -608, -286, 608, 196 );
    drawHeading( translateWithDefault( "moreOptions", "MORE OPTIONS" ), -408, 336 );
    drawHeading( translateWithDefault( "nextLife", "NEXT LIFE" ), 0, 260 );
    drawHeading( translateWithDefault( "spawnFilters", "BIRTH FILTERS" ), 408, 336 );

    if( !mYumRebirth.isEnabled() ) {
        setDrawColor( 0.8, 0.8, 0.8, 1 );
        smallFont->drawString( translateWithDefault( "autoDieHint1", "USE /DIE AT BIRTH IF YOUR" ),
                               { 408, -12 }, alignCenter );
        smallFont->drawString( translateWithDefault( "autoDieHint2", "BIOME, SEX OR REGION DOES" ),
                               { 408, -40 }, alignCenter );
        smallFont->drawString( translateWithDefault( "autoDieHint3", "NOT MATCH YOUR SELECTION." ),
                               { 408, -68 }, alignCenter );
        }
    }


void RebirthChoicePage::draw( doublePair inViewCenter, double inViewSize ) {
    if( isHardToQuitMode() ) {
        if( mRebornButton.isVisible() ) {
            drawMessage( "kioskMessage", { 0, 300 } );
            }
        else {
            drawMessage( translateWithDefault( "kioskTutorial",
                "FINISH THE TUTORIAL BEFORE STARTING A NEW LIFE" ), { 0, 80 } );
            }
        setDrawColor( 1, 1, 1, 1 );
        drawSprite( instructionsSprite, { 360, -225 } );
        return;
        }

    drawFitnessScore( { 0, 304 } );
    drawTokenMessage( { 0, 222 } );
    }
