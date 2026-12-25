// Run from the repository root with
// c++ -std=c++14 -I. test/hudLayoutTest.cpp -o /tmp/hudLayoutTest && /tmp/hudLayoutTest
#include "gameSource/HudLayout.h"

#include <cassert>
#include <cmath>

static void checkView( double width, double height, double zoom ) {
    // The renderer rounds world dimensions down to whole units.
    width = std::floor( width * zoom );
    height = std::floor( height * zoom );
    doublePair center = { -923.25, 1641.75 };
    HudLayout hud( center, width, height, zoom );
    double bottom = center.y - height / 2;
    assert( hud.world( { 0, -360 } ).y == bottom );
    assert( hud.world( { -590, -334 } ).y == bottom + 26 * zoom );
    assert( hud.world( { 546, -319 } ).x == center.x + 546 * zoom );
    assert( std::abs( hud.world( { 640 + hud.extraSide, 0 } ).x -
                      ( center.x + width / 2 ) ) < 1e-8 );
    assert( std::abs( hud.world( { 0, 360 + hud.extraTop } ).y -
                      ( center.y + height / 2 ) ) < 1e-8 );

    // Test the meter against independent mouse coordinates, not a round trip.
    assert( hud.overTemperatureMeter( { center.x + 546 * zoom, bottom + 25 * zoom } ) );
    assert( !hud.overTemperatureMeter( { center.x + 478 * zoom, bottom + 25 * zoom } ) );
    assert( !hud.overTemperatureMeter( { center.x + 610 * zoom, bottom + 25 * zoom } ) );
    assert( !hud.overTemperatureMeter( { center.x + 546 * zoom, bottom + 65 * zoom } ) );
    assert( !hud.overTemperatureMeter( { center.x + 546 * zoom, bottom - 1 } ) );
    }

int main() {
    for( double z : { 1., 1.25, 1.5, 2., 2.5, 3., 3.75, 4.75, 6., 7.5, 9.25, 10. } ) {
        checkView( 1280, 720, z );
        checkView( 1559, 720, z );
        checkView( 1280, 961, z );
        }

    for( int capacity=0; capacity<=20; capacity++ ) {
        for( int stored=0; stored<=21; stored++ ) {
            for( int value=0; value<=30; value++ ) {
                FoodPreview preview( stored, capacity, value );
                int count = 0;
                for( int i=0; i<22; i++ ) {
                    bool expected = i >= stored && i < capacity && i < stored + value;
                    assert( preview.fills( i ) == expected );
                    if( expected ) count++;
                    }
                assert( preview.gain == count );
                assert( preview.wasted == value - count );
                }
            }
        }
    }
