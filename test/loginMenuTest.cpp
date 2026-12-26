// Linked into the Linux client by loginMenuTest.py. Drive the real page in a
// private data directory and exit before a login signal can start networking.
#include <SDL/SDL.h>
#include <EGL/egl.h>
#include <GL/gl.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>
#include <vector>

#include "gameSource/AutoUpdatePage.h"
#include "gameSource/ExistingAccountPage.h"
#include "gameSource/ExtendedMessagePage.h"
#include "gameSource/FinalMessagePage.h"
#include "gameSource/PollPage.h"
#include "gameSource/RebirthChoicePage.h"
#include "gameSource/SettingsPage.h"
#include "gameSource/TwinPage.h"
#include "gameSource/YumUpdatePage.h"
#include "gameSource/hetuwmod.h"
#include "gameSource/settingsToggle.h"
#include "gameSource/touchControls.h"
#include "gameSource/yummyLife.h"
#include "gameSource/fitnessScore.h"
#include "minorGems/game/game.h"
#include "minorGems/graphics/openGL/KeyboardHandlerGL.h"
#include "minorGems/util/SettingsManager.h"

extern GamePage *currentGamePage;
extern AutoUpdatePage *autoUpdatePage, *autoAHAPUpdatePage;
extern FinalMessagePage *finalMessagePage;
extern YumUpdatePage *yumUpdatePage;
extern Font *mainFont, *smallFont;
extern doublePair lastScreenViewCenter;
extern ExistingAccountPage *existingAccountPage;
extern ExtendedMessagePage *extendedMessagePage;
extern PollPage *pollPage;
extern RebirthChoicePage *rebirthChoicePage;
extern SettingsPage *settingsPage;
extern TwinPage *twinPage;
extern char hardToQuitMode, userReconnect;
extern void showDiedPage();
extern void showReconnectPage();
extern char tholCompat, isAHAP, loginEditOverride;
extern std::string getTholSpawnSuffix();


extern "C" const SDL_VideoInfo *__wrap_SDL_GetVideoInfo() {
    static SDL_VideoInfo info = {};
    info.current_w = 1280;
    info.current_h = 720;
    return &info;
    }

extern "C" SDL_Rect **__wrap_SDL_ListModes( SDL_PixelFormat *, Uint32 ) {
    return (SDL_Rect **)-1;
    }

extern "C" int __wrap_SDL_GL_GetAttribute( SDL_GLattr attr, int *out ) {
    *out = attr == SDL_GL_STENCIL_SIZE ? 8 : 0;
    return 0;
    }

extern "C" SDL_Surface *__real_SDL_SetVideoMode( int, int, int, Uint32 );

extern "C" SDL_Surface *__wrap_SDL_SetVideoMode( int w, int h, int, Uint32 ) {
    SDL_Surface *surface = __real_SDL_SetVideoMode( w, h, 32, SDL_SWSURFACE );
    EGLDisplay display = eglGetDisplay( EGL_DEFAULT_DISPLAY );
    assert( eglInitialize( display, nullptr, nullptr ) );
    assert( eglBindAPI( EGL_OPENGL_API ) );
    EGLint attrs[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
                       EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT,
                       EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8,
                       EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
                       EGL_NONE };
    EGLint size[] = { EGL_WIDTH, w, EGL_HEIGHT, h, EGL_NONE };
    EGLConfig config;
    EGLint n;
    assert( eglChooseConfig( display, attrs, &config, 1, &n ) && n == 1 );
    EGLContext ctx = eglCreateContext( display, config, EGL_NO_CONTEXT, nullptr );
    EGLSurface buffer = eglCreatePbufferSurface( display, config, size );
    assert( eglMakeCurrent( display, buffer, buffer, ctx ) );
    return surface;
    }


static std::string setting( const char *name ) {
    char *text = SettingsManager::getStringSetting( name, "" );
    std::string result( text );
    delete [] text;
    return result;
    }


// Exercise the real page router without downloading files or restarting.
static float updateProgress;
static int updateResult, updateClears, relaunches;
static char updateWriteError;

extern "C" float __wrap__Z17getUpdateProgressv() { return updateProgress; }
extern "C" int __wrap__Z10stepUpdatev() { return updateResult; }
extern "C" void __wrap__Z11clearUpdatev() { ++updateClears; }
extern "C" char __wrap__Z19wasUpdateWriteErrorv() { return updateWriteError; }

extern "C" char __wrap__Z12relaunchGamev() {
    ++relaunches;
    return false;
    }


// The mod updater has its own release lookup, worker and process launcher.
using ModUpdater = YummyLife::Updater;
static ModUpdater::Release release;
static ModUpdater::State modState = ModUpdater::IDLE;
static std::string modReason, modError, openedURL;
static long long modDone, modTotal;
static int modStarts, modRestarts;

extern "C" int __wrap__ZN9YummyLife7Updater15getUpdateStatusEv() {
    release.tag = "v439.2";
    release.valid = true;
    release.major = 439;
    release.minor = 2;
    return 2;
    }

extern "C" const ModUpdater::Release &__wrap__ZN9YummyLife7Updater16getLatestReleaseEv() {
    return release;
    }

extern "C" bool __wrap__ZN9YummyLife7Updater13canSelfUpdateEPNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE(
        std::string *reason ) {
    *reason = modReason;
    return modReason.empty();
    }

extern "C" ModUpdater::State __wrap__ZN9YummyLife7Updater8getStateEv() {
    return modState;
    }

extern "C" std::string __wrap__ZN9YummyLife7Updater8getErrorB5cxx11Ev() {
    return modError;
    }

extern "C" void __wrap__ZN9YummyLife7Updater11getProgressEPxS1_( long long *done,
                                                              long long *total ) {
    *done = modDone;
    *total = modTotal;
    }

extern "C" void __wrap__ZN9YummyLife7Updater11startUpdateEv() {
    assert( modReason.empty() && ( modState == ModUpdater::IDLE ||
                                  modState == ModUpdater::FAILED ) );
    ++modStarts;
    modState = ModUpdater::DOWNLOADING;
    }

extern "C" void __wrap__ZN9YummyLife7Updater8relaunchEv() { ++modRestarts; }
extern "C" void __wrap__Z9launchURLPc( char *url ) { openedURL = url; }


static void click( int x, int y ) {
    currentGamePage->base_pointerMove( x, y );
    currentGamePage->base_pointerDown( x, y );
    currentGamePage->base_pointerUp( x, y );
    currentGamePage->base_step();
    }


static void type( const char *text ) {
    while( *text ) {
        currentGamePage->base_keyDown( *text );
        currentGamePage->base_keyUp( *text++ );
        }
    }


static void draw() {
    setViewCenterPosition( 0, 0 );
    currentGamePage->base_draw( { 0, 0 }, 1280 );
    assert( glGetError() == GL_NO_ERROR );
    }


// Keep the current camera so a missing transition back to menu coordinates
// can't be hidden by the usual draw() helper.
static std::vector<unsigned char> messageFrame( int margin = 128 ) {
    double scale = mainFont->hetuwGetScaleFactor();
    double smallScale = smallFont->hetuwGetScaleFactor();
    glClearColor( 0, 0, 0, 1 );
    glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT );
    currentGamePage->base_draw( lastScreenViewCenter, 1280 );
    assert( mainFont->hetuwGetScaleFactor() == scale );
    assert( smallFont->hetuwGetScaleFactor() == smallScale );
    GLint view[4];
    glGetIntegerv( GL_VIEWPORT, view );
    std::vector<unsigned char> pixels( view[2] * view[3] * 4 );
    glReadPixels( view[0], view[1], view[2], view[3], GL_RGBA, GL_UNSIGNED_BYTE,
                  pixels.data() );
    assert( glGetError() == GL_NO_ERROR );

    // A long path must wrap inside the menu, leaving both margins clear.
    // The black frame of a page still using the world camera must also fail.
    int visible = 0;
    int side = view[2] * margin / 1280;
    for( int y = 0; y < view[3]; ++y ) {
        for( int x = 0; x < view[2]; ++x ) {
            if( pixels[4 * ( y * view[2] + x )] > 100 ) {
                assert( x > side && x < view[2] - side );
                ++visible;
                }
            }
        }
    assert( visible > 100 );
    return pixels;
    }


static void testUpdates() {
    auto progressFrame = []( AutoUpdatePage *page, float progress ) {
        updateProgress = progress;
        currentGamePage = page;
        page->base_makeActive( true );
        return messageFrame();
        };
    auto empty = progressFrame( autoUpdatePage, 0 );
    assert( progressFrame( autoUpdatePage, -1 ) == empty );
    assert( progressFrame( autoUpdatePage, std::numeric_limits<float>::quiet_NaN() ) == empty );
    auto half = progressFrame( autoUpdatePage, 0.5f );
    auto full = progressFrame( autoUpdatePage, 1 );
    assert( half != empty && half != full && progressFrame( autoUpdatePage, 2 ) == full );
    assert( progressFrame( autoAHAPUpdatePage, 0.5f ) != half );
    assert( progressFrame( autoAHAPUpdatePage, 1 ) != full );

    auto &message = *finalMessagePage;
    auto checkResult = [&]( AutoUpdatePage *page, int result, bool writeError,
                            const char *signal, const char *key ) {
        int starts = relaunches;
        int clears = updateClears;
        currentGamePage = page;
        page->base_makeActive( true );
        updateResult = 0;
        page->base_step();
        assert( currentGamePage == page && updateClears == clears );
        updateResult = result;
        updateWriteError = writeError;
        drawFrame( true );
        assert( page->checkSignal( signal ) && currentGamePage == &message );
        assert( updateClears == clears + 1 && relaunches == starts + ( result == 1 ) );
        auto actual = messageFrame();
        message.setMessageKey( key );
        assert( messageFrame() == actual );
        };
    for( auto *page : { autoUpdatePage, autoAHAPUpdatePage } ) {
        checkResult( page, -1, false, "failed", "upgradeMessage" );
        checkResult( page, -1, true, "writeError", "updateWritePermissionMessage" );
        checkResult( page, 1, false, "relaunchFailed", "manualRestartMessage" );
        }

    // AHAP can apply content before loading, without launching a new process.
    int starts = relaunches;
    int clears = updateClears;
    currentGamePage = autoAHAPUpdatePage;
    autoAHAPUpdatePage->setAutoRelaunch( false );
    autoAHAPUpdatePage->base_makeActive( true );
    updateResult = 1;
    autoAHAPUpdatePage->base_step();
    assert( autoAHAPUpdatePage->checkSignal( "updateDone" ) );
    assert( relaunches == starts && updateClears == clears + 1 );
    autoAHAPUpdatePage->setAutoRelaunch( true );

    currentGamePage = &message;
    message.setMessageKey( "loadingMapFailedMessage" );
    message.base_makeActive( true );
    auto noDetail = messageFrame();
    message.setSubMessage( ( "MISSING FILE##sprites/" + std::string( 160, 'W' ) +
                             ".tga####TRY AGAIN" ).c_str() );
    assert( messageFrame() != noDetail );
    click( 0, -128 );
    assert( !message.checkSignal( "quit" ) );
    click( 0, -208 );
    assert( message.checkSignal( "quit" ) );
    message.setMessageKey( "loadingMapFailedMessage" );
    lastScreenViewCenter = { 2400, -1700 };
    setViewCenterPosition( lastScreenViewCenter.x, lastScreenViewCenter.y );
    message.base_makeActive( true );
    assert( lastScreenViewCenter.x == 0 && lastScreenViewCenter.y == 0 );
    assert( messageFrame() == noDetail );
    message.base_pointerDown( 0, -128 );
    message.base_pointerDrag( 400, 0 );
    message.base_pointerUp( 400, 0 );
    assert( !message.checkSignal( "quit" ) );
    click( 0, -128 );
    assert( message.checkSignal( "quit" ) );
    fprintf( stderr, "updates and final messages passed\n" );
    }


static void testModUpdate() {
    auto &page = *yumUpdatePage;
    auto open = [&]() {
        assert( currentGamePage == existingAccountPage );
        assert( !YumUpdatePage::handleScroll( -1 ) );
        click( 320, isAHAP ? -205 : -192 );
        assert( existingAccountPage->checkSignal( "yumUpdate" ) );
        drawFrame( true );
        assert( currentGamePage == &page );
        };
    auto frame = []() { return messageFrame( 48 ); };
    auto scroll = [&]( int key ) {
        page.base_specialKeyDown( key );
        page.base_specialKeyUp( key );
        };

    release.notes = "## ****\n";  // empty after parsing the inline markup
    open();
    auto empty = frame();
    release.notes.clear();
    page.base_makeActive( true );
    assert( frame() == empty );
    click( 400, -272 );
    assert( openedURL == "https://github.com/olliez-mods/YummyLife/releases/latest" );
    type( "\x1b" );
    assert( page.checkSignal( "back" ) );
    drawFrame( true );

    release.pageURL = "https://example.invalid/releases/test";
    release.tag += std::string( 120, 'W' );
    release.notes = "# Changes\n- `" + std::string( 180, 'W' ) + "`\n" +
                    std::string( 120, ' ' ) + "- **Nested** [link](url)\n";
    for( int i=0; i<40; ++i ) release.notes += "- Row " + std::to_string( i ) + "\n";
    release.notes += "## End of notes";
    modReason = "cannot write to /" + std::string( 200, 'W' );
    open();
    auto blocked = frame();
    click( 0, -272 );
    assert( !modStarts && !page.checkSignal( "back" ) && frame() == blocked );
    click( 400, -272 );
    assert( openedURL == release.pageURL );
    click( -400, -272 );
    drawFrame( true );

    modReason.clear();
    openedURL.clear();
    open();
    auto top = frame();
    assert( top != blocked );
    scroll( MG_KEY_DOWN );
    assert( frame() != top );
    scroll( MG_KEY_UP );
    assert( frame() == top );
    scroll( MG_KEY_PAGE_DOWN );
    auto middle = frame();
    assert( middle != top );
    page.base_makeActive( false );
    assert( frame() == middle );
    scroll( MG_KEY_PAGE_UP );
    assert( frame() == top );
    assert( YumUpdatePage::handleScroll( -1 ) && frame() != top );
    for( int i=0; i<10; ++i ) scroll( MG_KEY_PAGE_DOWN );
    auto bottom = frame();
    assert( bottom != middle && YumUpdatePage::handleScroll( -1 ) && frame() == bottom );
    lastScreenViewCenter = { 1800, -2500 };
    setViewCenterPosition( lastScreenViewCenter.x, lastScreenViewCenter.y );
    page.base_makeActive( true );
    assert( frame() == top );
    page.base_pointerDown( 0, -272 );
    page.base_pointerDrag( 0, 100 );
    page.base_pointerUp( 0, 100 );
    assert( !modStarts && frame() == top );

    click( 0, -272 );
    assert( modStarts == 1 );
    type( "\x1b" );
    for( int x : { -400, 0, 400 } ) click( x, -272 );
    assert( !page.checkSignal( "back" ) && openedURL.empty() && modStarts == 1 );
    auto progress = [&]( long long done, long long total ) {
        modDone = done;
        modTotal = total;
        page.base_step();
        return frame();
        };
    const int mb = 1 << 20;
    auto unknown = progress( mb, 0 );
    assert( unknown == progress( mb, -1 ) && unknown != progress( 2 * mb, 0 ) );
    auto zero = progress( 0, 4 * mb );
    assert( zero == progress( -mb, 4 * mb ) && zero != unknown );
    auto full = progress( 4 * mb, 4 * mb );
    auto half = progress( 2 * mb, 4 * mb );
    assert( half != zero && half != full && progress( 5 * mb, 4 * mb ) == full );
    // Check the bar itself. A changing download label alone would also
    // produce distinct frames if the fill were missing or stuck.
    GLint view[4];
    glGetIntegerv( GL_VIEWPORT, view );
    int row = ( 360 - 292 ) * view[3] / 720;
    for( int x : { -90, 90 } ) {
        int pixel = 4 * ( row * view[2] + ( 640 + x ) * view[2] / 1280 );
        assert( unknown[pixel] == 0 && zero[pixel] == 0 && full[pixel] > 180 );
        assert( half[pixel] == ( x < 0 ? full[pixel] : zero[pixel] ) );
        }
    assert( progress( 4 * mb - 1, 4 * mb ) != full );
    const long long largest = std::numeric_limits<long long>::max();
    assert( progress( largest - 1, largest ) != progress( largest, largest ) );

    modError = "could not write " + std::string( 240, 'W' );
    modState = ModUpdater::FAILED;
    page.base_step();
    assert( frame() != top );
    for( int i=0; i<10; ++i ) scroll( MG_KEY_PAGE_DOWN );
    click( 0, -272 );
    assert( modStarts == 2 );
    auto retry = progress( 0, 4 * mb );
    assert( retry != zero && YumUpdatePage::handleScroll( -1 ) && retry == frame() );
    modState = ModUpdater::INSTALLING;
    page.base_step();
    type( "\x1b" );
    auto installing = frame();
    assert( !page.checkSignal( "back" ) && installing != retry );
    modState = ModUpdater::DONE;
    for( int i=0; i<3; ++i ) {
        drawFrame( true );
        assert( currentGamePage == &page && !modRestarts && frame() != installing );
        }
    drawFrame( true );
    assert( modRestarts == 1 && page.checkSignal( "relaunchFailed" ) );
    assert( currentGamePage == finalMessagePage && !YumUpdatePage::handleScroll( 1 ) );
    auto manual = messageFrame();
    finalMessagePage->setMessageKey( "manualRestartMessage" );
    assert( manual == messageFrame() );
    fprintf( stderr, "mod update passed\n" );
    }


static void testSettings() {
    auto &page = *settingsPage;
    currentGamePage = &page;
    page.base_makeActive( true );
    draw();

    click( 248, 124 );  // target frame rate
    type( "\b\b75" );
    assert( setting( "targetFrameRate" ) == "75" );
    click( -464, 108 ); // sound
    assert( !TextField::isAnyFocused() );
    type( "1" );
    assert( setting( "targetFrameRate" ) == "75" );
    draw();
    click( 464, -272 ); // restart remains available on other sections
    assert( page.checkSignal( "relaunchFailed" ) );
    assert( setting( "targetFrameRate" ) == "75" );

    page.base_makeActive( true );
    click( 188, 84 );   // nested volume field
    assert( TextField::isAnyFocused() );
    click( -464, 192 ); // display
    assert( !TextField::isAnyFocused() );
    click( 200, 124 );
    click( 156, 56 );   // vsync hides manual input
    assert( !TextField::isAnyFocused() && setting( "targetFrameRate" ) == "60" );
    click( 156, -12 );  // fullscreen
    click( 156, -80 );  // borderless
    assert( setting( "borderless" ) == "1" );
    draw();
    click( 156, -12 );
    click( 156, 56 );
    click( 464, -272 );
    assert( setting( "borderless" ) == "0" && !page.checkSignal( "relaunchFailed" ) );

    click( -464, -60 ); // server, initially automatic
    click( 264, 12 );
    assert( !TextField::isAnyFocused() );
    click( 160, 196 );
    click( 160, 162 );  // localhost also enables custom mode
    click( 264, 12 );
    assert( TextField::isAnyFocused() );
    click( 160, 196 );
    type( "x\t" );
    assert( !TextField::isAnyFocused() );
    draw();
    click( -464, -272 ); // first click only dismisses the list
    assert( !page.checkSignal( "back" ) );
    click( 160, 196 );
    click( 264, 12 );    // a list row or outside click above the address field
    assert( !TextField::isAnyFocused() );
    click( 160, 196 );
    click( 160, 162 );
    click( 160, 196 );
    page.base_specialKeyDown( MG_KEY_DOWN ); // skip group headers
    type( "\r" );
    click( -464, -272 );
    assert( page.checkSignal( "back" ) && setting( "useCustomServer" ) == "1" );
    assert( setting( "customServerAddress" ) ==
            ( tholCompat ? "localhost" : isAHAP ? "ahap1.onehouronelife.com" :
              "bigserver2.onehouronelife.com" ) );

    page.base_makeActive( true );
    type( "\t\t\b7" ); // address, port
    assert( TextField::isAnyFocused() );
    click( 156, 104 );   // collapse custom fields without losing edits
    assert( !TextField::isAnyFocused() );
    click( 156, 104 );
    TouchControls::enabled = true;
    click( -464, 24 );   // controls
    click( 156, 80 );
    assert( getCursorMode() == 1 );
    draw();
    click( 160, -160 );
    assert( page.checkSignal( "touchHelp" ) );
    page.base_makeActive( false );
    assert( !page.checkSignal( "touchHelp" ) );
    click( -464, -272 );
    assert( page.checkSignal( "back" ) && setting( "customServerPort" ) == "8007" );

    page.base_makeActive( true );
    click( -464, -144 ); // Steam edit is enabled by the login test
    draw();
    click( 372, 124 );
    assert( page.checkSignal( "editAccount" ) && !TextField::isAnyFocused() );
    fprintf( stderr, "settings menu passed\n" );
    }


static void testRebirth() {
    // Exercise the real page router. No credentials means the poll can
    // finish locally. Never advance a frame with a connection signal set.
    existingAccountPage->updateLoginInfo( "", "", false );
    HetuwMod::iDeathScreenOpacity = 0;
    userReconnect = true;
    showDiedPage();
    assert( currentGamePage == extendedMessagePage && !userReconnect );
    extendedMessagePage->setSubMessage( "AGE:  60 YEARS####CAUSE:  OLD AGE" );
    draw();
    click( 0, -212 ); // only offered on disconnect
    assert( !extendedMessagePage->checkSignal( "menu" ) );
    type( "\r" );
    assert( extendedMessagePage->checkSignal( "done" ) );
    drawFrame( true );
    assert( currentGamePage == pollPage && pollPage->checkSignal( "done" ) );
    click( 526, -300 ); // no submit button on the skipped poll frame
    drawFrame( true );
    auto &page = *rebirthChoicePage;
    assert( currentGamePage == &page );
    draw();

    page.base_pointerDown( 0, 64 );
    page.base_pointerDrag( 0, -32 );
    page.base_pointerUp( 0, -32 );
    assert( !page.checkSignal( "reborn" ) && !page.checkSignal( "settings" ) );
    type( "\n" );
    assert( page.checkSignal( "reborn" ) );
    page.base_makeActive( true );
    click( 0, 64 );
    assert( page.checkSignal( "reborn" ) );

    // The buttons must reflect shared choices before any intervening draw.
    page.base_makeActive( true );
    auto keep = yumRebirthComponent::evaluateLife;
    click( 256, 64 );   // auto /die
    click( 256, -12 );  // arctic
    click( 424, -12 );  // female
    click( 424, -147 ); // main area
    assert( keep( 'F', true, false ) && !keep( 'C', true, false ) );
    assert( !keep( 'F', false, false ) && !keep( 'F', true, true ) );
    draw();
    click( -408, 64 );
    assert( page.checkSignal( "friends" ) );
    drawFrame( true );
    assert( currentGamePage == twinPage );
    click( 360, -115 ); // male on the twins page
    assert( keep( 'F', false, false ) && !keep( 'F', true, false ) );
    click( -400, -280 );
    drawFrame( true );
    assert( currentGamePage == existingAccountPage );

    currentGamePage = &page;
    page.base_makeActive( true );
    click( 424, -72 ); // deselect male
    assert( keep( 'F', true, false ) && keep( 'F', false, false ) );
    click( 256, 64 );
    click( 256, -12 ); // hidden
    assert( keep( 'C', true, true ) );
    click( 256, 64 );
    assert( !keep( 'C', true, false ) );
    click( 256, 64 );

    click( -408, -32 );
    assert( page.checkSignal( "genes" ) );
    page.showReviewButton( false );
    page.base_makeActive( true );
    click( -408, -128 );
    assert( !page.checkSignal( "review" ) );
    page.showReviewButton( true );
    SettingsManager::setSetting( "reviewPosted", 1 );
    page.base_makeActive( true );
    click( -408, -128 );
    assert( page.checkSignal( "review" ) );

    useContentSettings();
    int tutorial = SettingsManager::getIntSetting( "tutorialEnabled", 0 );
    useMainSettings();
    page.base_makeActive( true );
    click( -408, -224 );
    assert( !!page.checkSignal( "tutorial" ) == !!tutorial );
    SettingsManager::setSetting( "tutorialDone", 0 );
    page.base_makeActive( true );
    draw();
    type( "\r" );
    assert( page.checkSignal( tutorial ? "tutorial" : "reborn" ) );
    page.base_makeActive( true );
    click( 0, 64 );
    assert( page.checkSignal( tutorial ? "tutorial" : "reborn" ) );

    hardToQuitMode = true;
    {
        RebirthChoicePage kiosk;
        currentGamePage = &kiosk;
        kiosk.base_makeActive( true );
        draw();
        click( 0, -128 );
        click( 0, -32 );
        click( -408, 64 );
        assert( !kiosk.checkSignal( "menu" ) && !kiosk.checkSignal( "settings" ) &&
                !kiosk.checkSignal( "friends" ) );
        click( 0, -200 );
        assert( kiosk.checkSignal( tutorial ? "tutorial" : "reborn" ) );
        SettingsManager::setSetting( "tutorialDone", 2 );
        kiosk.base_makeActive( true );
        type( "\r" );
        assert( kiosk.checkSignal( "reborn" ) );
        currentGamePage = &page;
    }
    hardToQuitMode = false;
    page.base_makeActive( true );
    click( 0, -224 );
    assert( page.checkSignal( "quit" ) );
    page.base_makeActive( true );
    click( 0, -128 );
    assert( page.checkSignal( "menu" ) );
    page.base_makeActive( true );
    click( 0, -32 );
    drawFrame( true );
    assert( currentGamePage == settingsPage );
    click( -464, -272 );
    drawFrame( true );
    assert( currentGamePage == existingAccountPage );

    showReconnectPage();
    assert( currentGamePage == extendedMessagePage && userReconnect );
    draw();
    click( 0, -128 );
    assert( extendedMessagePage->checkSignal( "done" ) );
    showReconnectPage();
    click( 0, -212 );
    drawFrame( true );
    assert( currentGamePage == existingAccountPage && !userReconnect );
    assert( glGetError() == GL_NO_ERROR );
    fprintf( stderr, "death and rebirth passed\n" );
    }


extern "C" void __wrap_SDL_GL_SwapBuffers() {
    if( !currentGamePage || currentGamePage != existingAccountPage ) return;
    fprintf( stderr, "menu mode: %s\n", HetuwMod::getGameModeName() );
    auto &page = *existingAccountPage;
    assert( TextField::isAnyFocused() );
    click( -320, -120 );  // manager
    assert( !TextField::isAnyFocused() );
    click( -226, 194 );   // new local account
    type( "other\tZZ\tnotes\r" );
    draw();
    assert( !page.checkSignal( "done" ) );
    click( -444, -244 );  // cancel
    assert( !TextField::isAnyFocused() );
    click( -90, 194 );    // close

    type( "test" );
    click( -84, 92 );     // @
    type( "example.invalid\tAB" );
    page.base_specialKeyDown( MG_KEY_UP );
    type( "z" );
    page.base_specialKeyDown( MG_KEY_DOWN );
    type( "CD\t\rEF\r" );
    assert( !TextField::isAnyFocused() && !page.checkSignal( "done" ) );
    assert( setting( "email" ).empty() && setting( "accountKey" ).empty() );
    draw();
    type( "ignored\t" );
    click( -454, -272 );  // back, with both fields masked
    assert( !TextField::isAnyFocused() );
    click( -320, -272 );  // next
    page.base_pointerDown( -186, -272 );
    page.base_pointerDrag( 0, 0 );
    page.base_pointerUp( 0, 0 );
    assert( !page.checkSignal( "done" ) );

    if( tholCompat ) {
        click( -500, -60 );
        type( "Oak7" );
        click( -454, -272 );
        type( "ignored" );
        click( -320, -272 );
        type( "\t\r" );
        assert( page.checkSignal( "done" ) && getTholSpawnSuffix() == ":OAK" );
        page.base_makeActive( true );
        click( -500, -60 );
        type( "Red #Fox\r" );
        assert( page.checkSignal( "done" ) && getTholSpawnSuffix() == "|RedFox" );
        page.base_makeActive( true );
        click( -500, -60 );
        assert( !TextField::isAnyFocused() && getTholSpawnSuffix().empty() );
        }
    type( "\r" );
    assert( page.checkSignal( "done" ) );
    assert( setting( "email" ) == "test@example.invalidz" );
    assert( setting( "accountKey" ) == "ABCDEF" );
    page.base_makeActive( true );
    click( -320, 84 );
    assert( page.checkSignal( "friends" ) );

    // Selecting a shared account must leave saved local credentials intact.
    using Accounts = YummyLife::AccountManager;
    Accounts::addAccountShared( "fake-token", "note", "SHARED" );
    page.base_makeActive( true );
    click( -454, -272 );
    click( -320, -120 );
    click( -406, 194 );
    assert( Accounts::loginSharedAccountIndex == 0 );
    assert( getLeaderboardName() && std::string( getLeaderboardName() ) == "SHARED" );
    click( -186, -272 );
    assert( page.checkSignal( "done" ) && setting( "accountKey" ) == "ABCDEF" );

    page.updateLoginInfo( "1234@steamgames.com", "2222-AAAA" );
    SettingsManager::setSetting( "useSteamUpdate", 1 );
    page.base_makeActive( true );
    assert( Accounts::loginSharedAccountIndex == -1 );
    assert( getLeaderboardName() == nullptr );
    click( -454, -272 );
    type( "\t" );
    assert( !TextField::isAnyFocused() );
    click( -514, -120 );  // view
    draw();
    loginEditOverride = true;
    page.base_makeActive( true );
    assert( !loginEditOverride && TextField::isAnyFocused() );
    click( -514, -120 );  // clear
    assert( setting( "email" ).empty() && setting( "accountKey" ).empty() );
    draw();
    click( 320, 128 );
    assert( page.checkSignal( "settings" ) && !TextField::isAnyFocused() );
    testSettings();
    testRebirth();
    testModUpdate();
    testUpdates();
    fprintf( stderr, "login menu passed\n" );
    fflush( nullptr );
    std::_Exit( 0 );
    }
