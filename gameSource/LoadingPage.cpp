#include "LoadingPage.h"

#include "message.h"
#include "minorGems/game/drawUtils.h"
#include "minorGems/game/Font.h"

#include <algorithm>

extern Font *smallFont;


void LoadingPage::setCurrentPhase( const char *inPhaseName ) {
    mPhaseName = inPhaseName;
    }


        
void LoadingPage::setCurrentProgress( float inProgress ) {
    // A failed or not-yet-started phase should never draw outside the bar.
    // Keeping this at the page boundary also protects the small bar drawn
    // over the account and game pages while a background load is active.
    if( inProgress != inProgress || inProgress < 0 ) {
        mProgress = 0;
        }
    else if( inProgress > 1 ) {
        mProgress = 1;
        }
    else {
        mProgress = inProgress;
        }
    }

        

void LoadingPage::draw( doublePair inViewCenter, 
                        double inViewSize ) {

    doublePair labelPos = { 0, 0 };

    drawMessage( "LOADING", labelPos, false );

    labelPos.y = -100;
    
    drawMessage( mPhaseName == NULL ? "" : mPhaseName, labelPos, false );


    if( mShowProgress ) {
        
        // border
        setDrawColor( 1, 1, 1, 1 );
        
        drawRect( -100, -220, 
                  100, -200 );
        
        // inner black
        setDrawColor( 0, 0, 0, 1 );
        
        drawRect( -98, -218, 
                  98, -202 );
        
        
        // progress
        setDrawColor( .8, .8, .8, 1 );
        drawRect( -98, -218, 
                  -98 + mProgress * ( 98 * 2 ), -202 );
        }
    
    }



void LoadingPage::drawBar( doublePair inCenter, double inWidth,
                           double inHeight, char inShowPhaseName,
                           float inFade ) {
    if( inWidth <= 4 || inHeight <= 4 ) {
        return;
        }

    if( inFade < 0 ) {
        inFade = 0;
        }
    else if( inFade > 1 ) {
        inFade = 1;
        }

    double left = inCenter.x - inWidth / 2;
    double right = left + inWidth;
    double bottom = inCenter.y - inHeight / 2;
    double top = bottom + inHeight;

    // same look as the loading screen

    // border
    setDrawColor( 1, 1, 1, inFade );
    drawRect( left, bottom, right, top );

    // inner black
    setDrawColor( 0, 0, 0, inFade );
    drawRect( left + 2, bottom + 2, right - 2, top - 2 );

    // progress
    setDrawColor( .8, .8, .8, inFade );
    drawRect( left + 2, bottom + 2,
              left + 2 + mProgress * ( inWidth - 4 ), top - 2 );

    if( inShowPhaseName && mPhaseName != NULL && mPhaseName[0] != '\0' &&
        smallFont != NULL ) {
        doublePair pos = { inCenter.x, top + 14 };

        setDrawColor( 1, 1, 1, inFade );
        // A rebuild phase can have a long translated name.  Fit that label
        // to the bar without changing the font scale used by the next page.
        double scale = smallFont->hetuwGetScaleFactor();
        double measured = smallFont->measureString( mPhaseName );
        double maxWidth = std::max( 1.0, inWidth - 8 );
        if( measured > maxWidth ) {
            smallFont->hetuwSetScaleFactor( scale * maxWidth / measured );
            }
        smallFont->drawString( mPhaseName, pos, alignCenter );
        smallFont->hetuwSetScaleFactor( scale );
        }

    setDrawColor( 1, 1, 1, 1 );
    }

