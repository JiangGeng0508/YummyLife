#include "message.h"

#include "minorGems/game/Font.h"
#include "minorGems/game/game.h"
#include "minorGems/game/gameGraphics.h"

#include "minorGems/util/stringUtils.h"

#include <algorithm>


extern Font *mainFont;

static TextAlignment messageAlign = alignCenter;

void setMessageAlign( TextAlignment inAlign ) {
    messageAlign = inAlign;
    }

TextAlignment getMessageAlign() {
    return messageAlign;
    }


void MenuMessage::setText( const char *inText ) {
    if( !inText ) inText = "";
    if( mText == inText ) return;
    mText = inText;
    if( mText.empty() || mWidth <= 0 || mHeight <= 0 ) {
        mLines.clear();
        return;
        }

    const double spacing = mainFont->getFontHeight() + 6;
    mScale = 1;
    while( true ) {
        mLines.clear();
        mRows = 0;
        size_t start = 0;
        while( start < mText.size() ) {
            size_t end = mText.find( "##", start );
            if( end == std::string::npos ) end = mText.size();

            // Fit a prefix to this row. Break between words when possible,
            // but keep every character in an unbroken resource path.
            size_t limit = end - start;
            const char *row = mText.c_str() + start;
            if( mainFont->measureString( row, limit ) * mScale > mWidth ) {
                size_t low = 1;
                while( low < limit ) {
                    size_t mid = ( low + limit + 1 ) / 2;
                    if( mainFont->measureString( row, mid ) * mScale <= mWidth ) {
                        low = mid;
                        }
                    else {
                        limit = mid - 1;
                        }
                    }
                size_t space = mText.rfind( ' ', start + limit );
                if( space != std::string::npos && space > start ) limit = space - start;
                }
            mLines.emplace_back( mText, start, limit );
            mRows += mLines.back() == "~~" ? 0.5 : 1;
            start += limit;
            while( start < end && mText[start] == ' ' ) ++start;
            if( start == end ) start = end + 2;
            }

        // When height is tight, reflow at the smaller size so the full
        // available width still contributes to legibility.
        double fit = mHeight / ( mRows * spacing );
        if( mScale <= fit ) break;
        mScale = std::max( fit, mScale * 0.9 );
        }
    mSpacing = spacing * mScale;
    }


void MenuMessage::draw( doublePair inCenter ) const {
    if( empty() ) return;
    double scale = mainFont->hetuwGetScaleFactor();
    mainFont->hetuwSetScaleFactor( scale * mScale );
    inCenter.y += ( mRows - 1 ) * mSpacing / 2;
    for( const auto &line : mLines ) {
        if( line == "~~" ) {
            inCenter.y -= mSpacing / 2;
            continue;
            }
        mainFont->drawString( line.c_str(), inCenter, alignCenter );
        inCenter.y -= mSpacing;
        }
    mainFont->hetuwSetScaleFactor( scale );
    }


void drawMessage( const char *inTranslationKey, doublePair inCenter,
                  char inRed, double inFade ) {

    const char *inMessage = translate( inTranslationKey );
    
    

    if( inRed ) {
        setDrawColor( 1, 0, 0, inFade );
        }
    else {
        setDrawColor( 1, 1, 1, inFade );
        }
    

    if( strstr( inMessage, "##" ) != NULL ) {
        // multi-line message
            
        int numSubMessages;
        
        char **subMessages = split( inMessage, "##", &numSubMessages );
            
        
        doublePair thisMessagePos = inCenter;
        
        for( int i=0; i < numSubMessages; i++ ) {
            
            if( strcmp( subMessages[i], "~~" ) == 0 ) {
                // half-skip
                thisMessagePos.y += 15;
                }
            else {
                mainFont->drawString( subMessages[i], 
                                      thisMessagePos, messageAlign );
                }
            delete [] subMessages[i];

            thisMessagePos.y -= 30;
            }

        delete [] subMessages;
        }
    else {
        // just a single message

        mainFont->drawString( inMessage, inCenter, messageAlign );
        }

    }

