#include "ExtendedMessagePage.h"

#include "buttonStyle.h"
#include "yummyLife.h"

#include "minorGems/game/drawUtils.h"
#include "minorGems/game/game.h"

#include <algorithm>


extern Font *mainFont;

static const double textWidth = 960;


ExtendedMessagePage::ExtendedMessagePage()
        : mOKButton( mainFont, 0, -128, translate( "okay" ) ),
          mMenuButton( mainFont, 0, -212, translateWithDefault( "mainMenu", "MAIN MENU" ) ),
          mMessageKey( "" ) {

    for( auto *button : { &mOKButton, &mMenuButton } ) {
        addComponent( button );
        setDarkButtonStyle( button );
        button->setSize( 260, 60 );
        button->addActionListener( this );
        }
    mMenuButton.setMouseOverTip(
        translateWithDefault( "returnToMenuTip", "RETURN TO THE MAIN MENU" ) );
    showMenuButton( false );
    }


void ExtendedMessagePage::setMessageKey( const char *inMessageKey ) {
    mMessageKey = inMessageKey;
    }


void ExtendedMessagePage::setSubMessage( const char *inMessage ) {
    mLines.clear();
    if( !inMessage || !*inMessage ) return;

    // Keep the blank line between age and cause. A weapon or illness name
    // comes from game data and can be much longer than the translated prefix.
    std::string text( inMessage );
    size_t start = 0;
    while( start < text.size() ) {
        size_t end = text.find( "##", start );
        std::string line = text.substr( start, end - start );
        while( mainFont->measureString( line.c_str() ) > textWidth ) {
            size_t limit = 1;
            while( limit < line.size() &&
                   mainFont->measureString( line.c_str(), limit + 1 ) <= textWidth ) {
                ++limit;
                }
            // Even a single unbroken name must stay readable.
            size_t split = line.rfind( ' ', limit );
            if( split == std::string::npos || split == 0 ) split = limit;
            mLines.push_back( line.substr( 0, split ) );
            line.erase( 0, line.find_first_not_of( ' ', split ) );
            }
        mLines.push_back( line );
        if( end == std::string::npos ) break;
        start = end + 2;
        }
    }


void ExtendedMessagePage::showMenuButton( char inShow ) {
    mMenuButton.setVisible( inShow );
    // On disconnect the space below OK belongs to the main menu button.
    mOKButton.setMouseOverTip( inShow ?
        translateWithDefault( "reconnectTip", "TRY TO RECONNECT TO YOUR LIFE" ) :
        translateWithDefault( "deathContinueTip", "CONTINUE" ), inShow );
    }


void ExtendedMessagePage::actionPerformed( GUIComponent *inTarget ) {
    if( inTarget == &mOKButton ) setSignal( "done" );
    else if( inTarget == &mMenuButton ) setSignal( "menu" );
    }


void ExtendedMessagePage::keyDown( unsigned char inASCII ) {
    if( ( inASCII == 10 || inASCII == 13 ) && !isAnySignalSet() ) {
        actionPerformed( &mOKButton );
        }
    }


void ExtendedMessagePage::drawUnderComponents( doublePair inViewCenter, double inViewSize ) {
    setDrawColor( 0, 0, 0, 0.65 );
    drawRect( -520, mMenuButton.isVisible() ? -274 : -190, 520, 218 );

    setDrawColor( 1, 0.75, 0.2, 1 );
    double scale = mainFont->hetuwGetScaleFactor();
    const char *title = translate( mMessageKey );
    double width = mainFont->measureString( title );
    mainFont->hetuwSetScaleFactor( scale * std::min( 1.25, textWidth / std::max( 1.0, width ) ) );
    mainFont->drawString( title, { 0, 158 }, alignCenter );
    mainFont->hetuwSetScaleFactor( scale );
    drawRect( -260, 116, 260, 118 );

    // Fit the full message between the rule and the OK button.
    double spacing = std::min( 36.0, 162.0 / std::max<size_t>( 1, mLines.size() ) );
    double y = 18 + ( mLines.size() - 1.0 ) * spacing / 2;
    mainFont->hetuwSetScaleFactor( scale * spacing / 36 );
    setDrawColor( 1, 1, 1, 1 );
    for( const auto &line : mLines ) {
        if( line == "~~" ) {
            y -= spacing / 2;
            continue;
            }
        mainFont->drawString( line.c_str(), { 0, y }, alignCenter );
        y -= spacing;
        }
    mainFont->hetuwSetScaleFactor( scale );
    }
