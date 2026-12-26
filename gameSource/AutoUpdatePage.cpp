#include "AutoUpdatePage.h"


#include "minorGems/game/diffBundle/client/diffBundleClient.h"
#include "minorGems/game/game.h"
#include "minorGems/game/drawUtils.h"

#include <algorithm>
#include <cstdio>

extern Font *mainFont;


AutoUpdatePage::AutoUpdatePage()
        : mUseAHAPMessaging( false ),
          mAutoRelaunch( true ), mLabel( 960, 120 ) {
    }



void AutoUpdatePage::draw( doublePair inViewCenter, 
                           double inViewSize ) {
    
    // Bound the displayed value before choosing a phase or drawing a bar.
    float progress = getUpdateProgress();
    progress = progress >= 0 ? std::min( progress, 1.0f ) : 0;  // NaN starts empty
    const char *key = progress < 1
        ? ( mUseAHAPMessaging ? "downloadingUpdateAHAP" : "downloadingUpdate" )
        : ( mUseAHAPMessaging ? "applyingUpdateAHAP" : "applyingUpdate" );

    setDrawColor( 1, 0.75, 0.2, 1 );
    mLabel.setText( translate( key ) );
    mLabel.draw( { 0, 96 } );

    const double halfWidth = 180;
    setDrawColor( 1, 1, 1, 1 );
    drawRect( -halfWidth, -10, halfWidth, 10 );
    setDrawColor( 0, 0, 0, 1 );
    const double inner = halfWidth - 2;
    drawRect( -inner, -8, inner, 8 );
    setDrawColor( .8, .8, .8, 1 );
    drawRect( -inner, -8, -inner + progress * 2 * inner, 8 );

    // Don't round the last fraction of a download up to 100%.
    char percent[8];
    snprintf( percent, sizeof( percent ), "%d%%", (int)( progress * 100 ) );
    setDrawColor( 1, 1, 1, 1 );
    mainFont->drawString( percent, { 0, -56 }, alignCenter );
    }

        
void AutoUpdatePage::step() {
    int result = stepUpdate();

    if( result == -1 ) {
        clearUpdate();
        
        if( wasUpdateWriteError() ) {
            setSignal( "writeError" );
            }
        else {    
            setSignal( "failed" );
            }
        
        return;
        }
    
    if( result == 1 ) {
        clearUpdate();
        
        if( ! mAutoRelaunch ) {
            printf( "AutoUpdatePage NOT re-launching game post-update.\n" );
            
            setSignal( "updateDone" );
            }
        else {
            printf( "AutoUpdatePage re-launching game post-update.\n" );
            
            char relaunched = relaunchGame();
        
            if( !relaunched ) {
                printf( "Relaunch failed\n" );
                setSignal( "relaunchFailed" );
                }
            else {
                printf( "Relaunched... but did not exit?\n" );
                setSignal( "relaunchFailed" );
                }
            }
        }
    
    }



void AutoUpdatePage::setUseAHAPMessaging( char inAHAP ) {
    mUseAHAPMessaging = inAHAP;
    }


        
void AutoUpdatePage::setAutoRelaunch( char inRelaunch ) {
    mAutoRelaunch = inRelaunch;
    }

