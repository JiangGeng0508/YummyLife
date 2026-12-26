#include "FinalMessagePage.h"

#include "buttonStyle.h"
#include "minorGems/game/drawUtils.h"
#include "minorGems/game/game.h"

#include <algorithm>


extern Font *mainFont;
extern doublePair lastScreenViewCenter;


FinalMessagePage::FinalMessagePage()
        : mMessage( 960, 128 ), mSubMessage( 960, 224 ),
          mQuitButton( mainFont, 0, -128, translate( "quit" ) ) {
    setDarkButtonStyle( &mQuitButton );
    mQuitButton.setSize( std::max( 260.0, mQuitButton.getWidth() ), 60 );
    addComponent( &mQuitButton );
    mQuitButton.addActionListener( this );
    }


void FinalMessagePage::actionPerformed( GUIComponent *inTarget ) {
    if( inTarget == &mQuitButton ) {
        setSignal( "quit" );
        }
    }


void FinalMessagePage::setMessageKey( const char *inKey ) {
    mMessage.setText( translate( inKey ) );
    setSubMessage( NULL );
    }


void FinalMessagePage::setSubMessage( const char *inSubMessage ) {
    mSubMessage.setText( inSubMessage );
    mQuitButton.setPosition( 0, mSubMessage.empty() ? -128 : -208 );
    }


void FinalMessagePage::makeActive( char inFresh ) {
    if( !inFresh ) return;

    // Map loading and relaunch failures can arrive with the camera in-world.
    // Use the menu origin for both the message and the quit button's input.
    lastScreenViewCenter = { 0, 0 };
    setViewCenterPosition( 0, 0 );
    setWaiting( false );
    }


void FinalMessagePage::draw( doublePair inViewCenter, double inViewSize ) {
    double ruleY = mSubMessage.empty() ? -16 : 106;
    setDrawColor( 1, 0.75, 0.2, 1 );
    mMessage.draw( { 0, ruleY + 84 } );
    drawRect( -260, ruleY, 260, ruleY + 2 );

    setDrawColor( 1, 1, 1, 1 );
    mSubMessage.draw( { 0, -32 } );
    }
