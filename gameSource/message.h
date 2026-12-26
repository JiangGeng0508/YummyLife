#ifndef GAME_MESSAGE_INCLUDED
#define GAME_MESSAGE_INCLUDED

#include "minorGems/game/doublePair.h"
#include "minorGems/game/Font.h"

#include <string>
#include <vector>


// defaults to alignCenter
void setMessageAlign( TextAlignment inAlign );

TextAlignment getMessageAlign();



// draws multi-line message (lines separated by ##) using a translation key
// top line centered on inCenter
void drawMessage( const char *inTranslationKey, doublePair inCenter,
                  char inRed = false, double inFade = 1.0 );


// Center a translated message in a fixed area using the current draw color.
// Lay out long filenames and explicit ##/~~ breaks only when the text changes.
class MenuMessage {
    public:
        MenuMessage( double inWidth, double inHeight )
            : mWidth( inWidth ), mHeight( inHeight ) {}

        void setText( const char *inText );
        bool empty() const { return mLines.empty(); }
        void draw( doublePair inCenter ) const;

    private:
        double mWidth, mHeight;
        std::string mText;
        std::vector<std::string> mLines;
        double mScale = 1;
        double mSpacing = 0;
        double mRows = 0;
    };

#endif
