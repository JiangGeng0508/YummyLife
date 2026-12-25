#ifndef HUD_LAYOUT_INCLUDED
#define HUD_LAYOUT_INCLUDED

#include "minorGems/game/Font.h"

#include <algorithm>

struct FoodPreview {
    int stored;
    int gain;
    int wasted;

    FoodPreview( int food, int capacity, int value )
        : stored( std::max( 0, food ) ),
          gain( std::max( 0, std::min( capacity - stored, value ) ) ),
          wasted( std::max( 0, value - gain ) ) {}

    bool fills( int box ) const {
        return box >= stored && box < stored + gain;
        }
    };


// The paper artwork and its animations use a 1280 x 720 canvas. Anchor its
// bottom edge to the view even on taller screens. Only convert to world units
// at draw time, so zooming never changes text wrapping or animation targets.
class HudLayout {
    public:
        static constexpr double panelHeight = 60;

        HudLayout( doublePair center, double width, double height, double zoom )
            : scale( zoom ),
              origin{ center.x, center.y - height / 2 + 360 * zoom },
              extraSide( width / zoom / 2 - 640 ),
              extraTop( height / zoom - 720 ) {}

        doublePair world( doublePair p ) const {
            return { origin.x + p.x * scale, origin.y + p.y * scale };
            }

        doublePair local( doublePair p ) const {
            return { ( p.x - origin.x ) / scale, ( p.y - origin.y ) / scale };
            }

        bool overTemperatureMeter( doublePair mouse ) const {
            doublePair p = local( mouse );
            return p.y >= -360 && p.y < -360 + panelHeight &&
                   p.x > 480 && p.x < 607;
            }

        void sprite( SpriteHandle image, doublePair p, double rotation = 0,
                     char flip = false ) const {
            drawSprite( image, world( p ), scale, rotation, flip );
            }

        // Measure at the original font size. Other parts of the game share
        // these fonts, including chat's character-by-character eraser.
        void text( Font *font, const char *s, doublePair p, TextAlignment align,
                   double maxWidth = 0, double size = 1 ) const {
            if( maxWidth > 0 ) {
                double width = font->measureString( s );
                if( width > 0 && width * size > maxWidth ) size = maxWidth / width;
                }
            double original = font->hetuwGetScaleFactor();
            font->hetuwSetScaleFactor( original * scale * size );
            font->drawString( s, world( p ), align );
            font->hetuwSetScaleFactor( original );
            }

        double scale;
        doublePair origin;
        double extraSide;
        double extraTop;
    };

#endif
