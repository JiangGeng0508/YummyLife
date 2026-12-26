// Run from the repository root on Linux:
// c++ -std=c++14 -I. test/menuButtonTest.cpp gameSource/{Button,PageComponent,buttonStyle}.cpp minorGems/io/linux/TypeIOLinux.cpp -o /tmp/menuButtonTest && /tmp/menuButtonTest
#include "gameSource/buttonStyle.h"
#include "gameSource/CursorTipLayout.h"

#include <cassert>
#include <cstring>

// Record the actual button draw calls without requiring an OpenGL context.
static doublePair center = { 0, 0 };
static FloatColor color;
static std::vector<FloatColor> rects;
doublePair getViewCenterPosition() { return center; }
void setViewCenterPosition( float x, float y ) { center = { x, y }; }
void setDrawColor( FloatColor c ) { color = c; }
void setDrawColor( float r, float g, float b, float a ) { color = { r, g, b, a }; }
void drawRect( double, double, double, double ) { rects.push_back( color ); }

class Panel : public PageComponent {
    public:
        Panel( double x, double y ) : PageComponent( x, y ) {}
        using PageComponent::addComponent;
        using PageComponent::getCursorTip;
        using PageComponent::setHogMouseEvents;
    };

class ClickCounter : public ActionListener {
    public:
        int count = 0;
        void actionPerformed( GUIComponent * ) override { ++count; }
    };

static void checkButton() {
    Panel page( 0, 0 ), nested( 300, -200 ), popup( 0, 0 );
    Button button( 200, -80, 120, 64, 4 );
    ClickCounter clicks;
    button.addActionListener( &clicks );
    page.addComponent( &nested );
    page.addComponent( &popup );
    nested.addComponent( &button );
    setButtonStyle( &button );
    button.setMouseOverTip( "PLAY" );
    CursorTip tip;
    assert( !page.getCursorTip( tip ) );
    page.base_draw( center, 1280 );
    assert( rects.size() == 2 && rects[0].r == 0.5f );
    assert( rects[1].r == 1 && rects[1].g == 0.75f && rects[1].b == 0.2f );
    assert( color.r == 0 && color.g == 0 && color.b == 0 );

    page.base_pointerMove( 521, -285 );
    assert( page.getCursorTip( tip ) );
    assert( tip.x == 521 && tip.top == -248 && tip.bottom == -312 );
    assert( strcmp( tip.text, "PLAY" ) == 0 );
    rects.clear();
    page.base_draw( center, 1280 );
    assert( rects[0].r == 1 && rects[1].g == 0.75f );
    assert( center.x == 0 && center.y == 0 );
    popup.setHogMouseEvents( true );
    assert( !page.getCursorTip( tip ) );
    popup.setHogMouseEvents( false );
    button.setMouseOverTip( "CHANGED", true );
    assert( page.getCursorTip( tip ) && strcmp( tip.text, "CHANGED" ) == 0 );
    assert( tip.preferAbove );

    page.base_pointerDown( 521, -285 );
    assert( !page.getCursorTip( tip ) );
    rects.clear();
    page.base_draw( center, 1280 );
    assert( rects[0].r == 1 && rects[1].g == 0.6f );
    page.base_pointerDrag( 0, 0 );
    page.base_pointerUp( 0, 0 );
    assert( clicks.count == 0 && !button.isMouseOver() );
    page.base_pointerDown( 500, -280 );
    button.setActive( false );
    button.setActive( true );
    page.base_pointerUp( 500, -280 );
    assert( clicks.count == 0 && !page.getCursorTip( tip ) );
    page.base_pointerDown( 500, -280 );
    page.base_pointerUp( 500, -280 );
    assert( clicks.count == 1 );
    button.setVisible( false );
    assert( !page.getCursorTip( tip ) );
    button.setVisible( true );
    assert( !page.getCursorTip( tip ) );
    page.base_pointerMove( 500, -280 );
    page.base_clearState();
    assert( !page.getCursorTip( tip ) );
    }

static double measure( const std::string &s ) { return 10.0 * s.size(); }

static void checkLayout() {
    const std::string longWord( 100, 'A' );
    for( int x : { -639, -500, 0, 535, 639 } ) {
        for( int y : { -327, -280, 0, 275, 327 } ) {
            CursorTip tip = { "FIRST LINE##SECOND LINE", x + 0.5, y + 32., y - 32. };
            CursorTipLayout layout( tip, center, 1280, 720, 16, measure );
            assert( layout.lines.size() == 2 && layout.lines[1] == "SECOND LINE" );
            assert( layout.left >= -632 && layout.left + layout.width <= 632 );
            assert( layout.top <= 352 && layout.top - layout.height >= -352 );
            assert( layout.top < tip.bottom || layout.top - layout.height > tip.top );
            if( x > 500 ) assert( layout.left + layout.width < x );
            if( x < 0 ) assert( layout.left > x );
            }
        }
    CursorTip tip = { "PLAY WITH FRIENDS OR CHOOSE A FAMILY AND A SPAWN POINT", 0, 32, -32 };
    CursorTipLayout wrapped( tip, center, 1280, 720, 16, measure );
    assert( wrapped.lines.size() == 2 && wrapped.scale == 1 );
    assert( wrapped.lines[0] + " " + wrapped.lines[1] == tip.text );
    tip.preferAbove = true;
    CursorTipLayout above( tip, center, 1280, 720, 16, measure );
    assert( above.top - above.height > tip.top );
    tip.top = 350;
    tip.bottom = 286;
    CursorTipLayout below( tip, center, 1280, 720, 16, measure );
    assert( below.top < tip.bottom );
    tip.text = longWord.c_str();
    CursorTipLayout fitted( tip, center, 1280, 720, 16, measure );
    assert( fitted.width <= 500 && fitted.scale > 0 && fitted.scale < 1 );
    }

int main() {
    checkButton();
    checkLayout();
    }
