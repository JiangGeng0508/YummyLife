#include "YumUpdatePage.h"

#include "buttonStyle.h"

#include "minorGems/game/game.h"
#include "minorGems/game/drawUtils.h"
#include "minorGems/util/stringUtils.h"

#include <algorithm>
#include <cstdio>


extern Font *mainFont;
extern Font *smallFont;
extern doublePair lastScreenViewCenter;

extern int softwareVersionNumber;
extern const char *yumSubVersion;

// who is on screen right now, owned by game.cpp
extern GamePage *currentGamePage;

typedef YummyLife::Updater Updater;


YumUpdatePage *YumUpdatePage::sActivePage = NULL;


// the notes well, in page units
static const double sWellTop = 236;
static const double sTextLeft = -580;
static const double sTextRight = 548;
static const double sScrollbarX = 577;
static const char *sTitle = "YUMMYLIFE UPDATE";

static const double sBodyLineHeight = 26;
static const double sHeadingHeight = 48;

static const float sBodyColor = 0.9f;
static const float sHeadingColor[3] = { 0.98f, 0.80f, 0.32f };
// GitHub's look for `code`, roughly
static const float sCodeColor[3] = { 0.95f, 0.72f, 0.55f };



// The game font only has plain ASCII. Swap the typographic characters an
// editor likes to put in and drop anything else, emoji and so on.
static std::string toASCII( const std::string &inText ) {
    static const char *swaps[][2] = {
        { "\xE2\x80\x94", "-" },    // em dash
        { "\xE2\x80\x93", "-" },    // en dash
        { "\xE2\x80\x98", "'" }, { "\xE2\x80\x99", "'" },
        { "\xE2\x80\x9C", "\"" }, { "\xE2\x80\x9D", "\"" },
        { "\xE2\x80\xA6", "..." },
        };

    std::string out;
    size_t i = 0;

    while( i < inText.size() ) {
        unsigned char c = inText[i];

        if( c < 0x80 ) {
            if( c == '\t' ) out += "    ";
            else if( c >= 0x20 ) out += (char)c;
            i++;
            continue;
            }

        size_t length = ( c & 0xE0 ) == 0xC0 ? 2 : ( c & 0xF0 ) == 0xE0 ? 3 : 4;

        for( auto &swap : swaps ) {
            if( inText.compare( i, length, swap[0] ) == 0 ) {
                out += swap[1];
                break;
                }
            }
        i += length;
        }

    return out;
    }


static std::string trim( const std::string &inText ) {
    size_t start = inText.find_first_not_of( ' ' );
    if( start == std::string::npos ) return "";
    return inText.substr( start, inText.find_last_not_of( ' ' ) - start + 1 );
    }


// Only measure the part near the break, even on a very long unbroken URL.
static size_t fittingPrefix( Font *inFont, const char *inText, size_t inLength,
                            double inWidth ) {
    size_t low = 0, high = std::min<size_t>( 32, inLength );
    while( high < inLength && inFont->measureString( inText, high ) <= inWidth ) {
        low = high;
        high = std::min( high * 2, inLength );
        }
    while( low < high ) {
        size_t mid = ( low + high + 1 ) / 2;
        if( inFont->measureString( inText, mid ) <= inWidth ) low = mid;
        else high = mid - 1;
        }
    return low;
    }



// One word of a line, ready to be wrapped
struct Word {
    std::string text;
    int style;
    bool spaceBefore;
    };


// Turns inline markdown into words: `code` (and ``code with a ` in it``),
// **bold**, [links](url) keep just their text, and \ escapes.
static std::vector<Word> parseInline( const std::string &inText, int inBaseStyle,
                                      int inBoldStyle, int inCodeStyle ) {
    std::vector<Word> words;
    std::string current;
    bool spaceBefore = false;
    bool bold = false;

    auto endWord = [&]( int inStyle ) {
        if( !current.empty() ) {
            words.push_back( { current, inStyle, spaceBefore } );
            spaceBefore = false;
            current = "";
            }
        };

    size_t i = 0;
    while( i < inText.size() ) {
        char c = inText[i];
        int style = bold ? inBoldStyle : inBaseStyle;

        if( c == ' ' ) {
            endWord( style );
            spaceBefore = true;
            i++;
            }
        else if( c == '\\' && i + 1 < inText.size() && ispunct( inText[i + 1] ) ) {
            current += inText[i + 1];
            i += 2;
            }
        else if( c == '*' && inText.compare( i, 2, "**" ) == 0 &&
                 ( bold || inText.find( "**", i + 2 ) != std::string::npos ) ) {
            // only opens when it gets closed again
            endWord( style );
            bold = !bold;
            i += 2;
            }
        else if( c == '[' && inText.find( "](", i ) != std::string::npos &&
                 inText.find( ')', inText.find( "](", i ) ) != std::string::npos ) {
            size_t textEnd = inText.find( "](", i );
            current += inText.substr( i + 1, textEnd - i - 1 );
            i = inText.find( ')', textEnd ) + 1;
            }
        else if( c == '`' ) {
            // the closing run of backticks has to be as long as the opening one
            size_t run = inText.find_first_not_of( '`', i );
            if( run == std::string::npos ) run = inText.size();
            std::string ticks = inText.substr( i, run - i );

            size_t close = run;
            while( ( close = inText.find( ticks, close ) ) != std::string::npos &&
                   close + ticks.size() < inText.size() &&
                   inText[close + ticks.size()] == '`' ) {
                close = inText.find_first_not_of( '`', close );
                }

            if( close == std::string::npos ) {
                // never closed, so they were just backticks
                current += ticks;
                i = run;
                continue;
                }

            std::string code = inText.substr( run, close - run );
            // `` ` `` - one space either side is padding, not content
            if( code.size() >= 2 && code.front() == ' ' && code.back() == ' ' &&
                code.find_first_not_of( ' ' ) != std::string::npos ) {
                code = code.substr( 1, code.size() - 2 );
                }

            endWord( style );
            for( size_t start = 0; start <= code.size(); ) {
                size_t end = code.find( ' ', start );
                if( end == std::string::npos ) end = code.size();
                current = code.substr( start, end - start );
                endWord( inCodeStyle );
                if( end < code.size() ) spaceBefore = true;
                start = end + 1;
                }
            i = close + ticks.size();
            }
        else {
            current += c;
            i++;
            }
        }

    endWord( bold ? inBoldStyle : inBaseStyle );
    return words;
    }



YumUpdatePage::YumUpdatePage()
        : mNotesHeight( 0 ), mScroll( 0 ), mRelaunchCountdown( -1 ),
          mBackButton( mainFont, -400, -272, "BACK" ),
          mBrowserButton( mainFont, 400, -272, "OPEN IN BROWSER" ),
          mUpdateButton( mainFont, 0, -272, "UPDATE NOW" ) {

    setDarkButtonStyle( &mBackButton );
    setButtonStyle( &mUpdateButton );
    TextButton *buttons[] = { &mBackButton, &mBrowserButton, &mUpdateButton };
    for( TextButton *button : buttons ) {
        button->setSize( 360, 60 );
        addComponent( button );
        button->addActionListener( this );
        }
    }


YumUpdatePage::~YumUpdatePage() {
    if( sActivePage == this ) sActivePage = NULL;
    }



void YumUpdatePage::addGap( double inHeight, bool inRule ) {
    Line line = {};
    line.isRule = inRule;
    line.top = mNotesHeight;
    line.height = inHeight;
    mLines.push_back( line );
    mNotesHeight += inHeight;
    }


void YumUpdatePage::addText( const std::string &inMarkdown, Font *inFont,
                             float inR, float inG, float inB,
                             double inIndent, double inLineHeight,
                             bool inBullet ) {

    std::vector<Word> words = parseInline( inMarkdown, PLAIN, BOLD, CODE );
    if( words.empty() ) return;

    double spaceWidth = inFont->measureString( " " ) + 2 * inFont->getCharSpacing();
    double left = sTextLeft + inIndent;

    Line line = {};
    line.font = inFont;
    line.r = inR;
    line.g = inG;
    line.b = inB;
    line.height = inLineHeight;
    line.bulletX = inBullet ? left - 16 : 0;

    auto finishLine = [&]() {
        line.top = mNotesHeight;
        mLines.push_back( line );
        mNotesHeight += inLineHeight;
        line.pieces.clear();
        line.bulletX = 0;
        };

    double x = left;

    for( const Word &word : words ) {
        Style style = (Style)word.style;
        double width = inFont->measureString( word.text.c_str() );
        double right = sTextRight - ( style == CODE ? 4 : 0 );

        if( !line.pieces.empty() ) {
            Piece &previous = line.pieces.back();
            if( previous.style == style ) {
                // Kerning and character spacing apply to the joined run.
                std::string joined = previous.text;
                if( word.spaceBefore ) joined += ' ';
                joined += word.text;
                double joinedWidth = inFont->measureString( joined.c_str() );
                if( previous.x + joinedWidth <= right ) {
                    previous.text.swap( joined );
                    previous.width = joinedWidth;
                    x = previous.x + joinedWidth;
                    continue;
                    }
                finishLine();
                x = left;
                }
            else {
                x += word.spaceBefore ? spaceWidth : inFont->getCharSpacing();
                if( style == CODE || previous.style == CODE ) x += 6;
                if( x + width > right ) {
                    finishLine();
                    x = left;
                    }
                }
            }

        // A single word can exceed the whole row. Keep its style on every
        // continuation, but leave the bullet on the first line only.
        size_t start = 0;
        do {
            size_t length = word.text.size() - start;
            if( start > 0 || width > right - x ) {
                length = fittingPrefix( inFont, word.text.c_str() + start,
                                        length, right - x );
                if( length == 0 ) length = 1;
                width = inFont->measureString( word.text.c_str() + start, length );
                }
            line.pieces.push_back( { word.text.substr( start, length ),
                                     style, x, width } );
            start += length;
            x += width;
            if( start == word.text.size() ) break;
            finishLine();
            x = left;
            } while( true );
        }

    finishLine();
    }


void YumUpdatePage::layoutNotes( const std::string &inMarkdown ) {
    mLines.clear();
    mNotesHeight = 0;

    bool lastWasGap = true;     // so the notes never start with a gap
    size_t start = 0;

    while( start <= inMarkdown.size() ) {
        size_t end = inMarkdown.find( '\n', start );
        if( end == std::string::npos ) end = inMarkdown.size();

        std::string text = toASCII( inMarkdown.substr( start, end - start ) );
        start = end + 1;

        std::string trimmed = trim( text );
        size_t indent = text.find_first_not_of( ' ' );

        if( trimmed.empty() ) {
            if( !lastWasGap && !mLines.empty() ) addGap( 12, false );
            lastWasGap = true;
            continue;
            }

        // --- or longer
        if( trimmed.size() >= 3 &&
            trimmed.find_first_not_of( '-' ) == std::string::npos ) {
            addGap( 20, true );
            lastWasGap = true;
            continue;
            }

        lastWasGap = false;

        size_t hashes = trimmed.find_first_not_of( '#' );

        if( hashes > 0 && hashes <= 6 && trimmed[hashes] == ' ' ) {
            std::string heading = trim( trimmed.substr( hashes ) );
            if( mNotesHeight > 0 ) addGap( 10, false );

            if( hashes == 1 ) {
                addText( heading, mainFont, 1, 1, 1, 0, sHeadingHeight, false );
                }
            else {
                size_t before = mLines.size();
                addText( heading, smallFont, sHeadingColor[0], sHeadingColor[1],
                         sHeadingColor[2], 0, hashes == 2 ? 32 : 30, false );
                if( hashes == 2 && mLines.size() > before ) {
                    mLines.back().underline = true;
                    }
                }
            }
        else if( trimmed.size() >= 2 && trimmed[1] == ' ' &&
                 ( trimmed[0] == '-' || trimmed[0] == '*' || trimmed[0] == '+' ) ) {
            // Limit malformed indentation so the text still has room.
            double offset = 26 * ( 1 + std::min<size_t>( indent / 2, 8 ) );
            addText( trim( trimmed.substr( 2 ) ), smallFont, sBodyColor,
                     sBodyColor, sBodyColor, offset,
                     sBodyLineHeight, true );
            }
        else if( trimmed[0] == '>' ) {
            addText( trim( trimmed.substr( 1 ) ), smallFont, 0.65f, 0.65f,
                     0.65f, 20, sBodyLineHeight, false );
            }
        else {
            addText( trimmed, smallFont, sBodyColor, sBodyColor, sBodyColor,
                     0, sBodyLineHeight, false );
            }
        }

    if( mLines.empty() ) {
        addText( "This release has no notes.", smallFont, 0.6f, 0.6f, 0.6f,
                 0, sBodyLineHeight, false );
        }
    }



bool YumUpdatePage::isBusy() const {
    return mState == Updater::DOWNLOADING || mState == Updater::INSTALLING ||
           mState == Updater::DONE;
    }


void YumUpdatePage::updateStatus( bool inForce ) {
    // The worker can advance between drawing the controls and the notes.
    // Use one snapshot for the buttons, notice, scroll range and progress.
    Updater::State state = Updater::getState();
    if( !inForce && state == mState ) return;
    mState = state;

    mBackButton.setVisible( !isBusy() );
    mBrowserButton.setVisible( !isBusy() );
    mUpdateButton.setVisible( !isBusy() && mCannotUpdateReason.empty() );
    mUpdateButton.setLabelText( state == Updater::FAILED ? "TRY AGAIN" : "UPDATE NOW" );
    mUpdateButton.setSize( 360, 60 );

    std::string notice;
    if( state == Updater::FAILED ) {
        notice = "Update failed: " + Updater::getError();
        }
    else if( !isBusy() && !mCannotUpdateReason.empty() ) {
        notice = "Can't update from here: " + mCannotUpdateReason;
        }
    mNotice.setText( notice.c_str() );
    mScroll = std::min( mScroll, maxScroll() );
    }


void YumUpdatePage::makeActive( char inFresh ) {
    sActivePage = this;

    mCannotUpdateReason = "";
    if( !Updater::canSelfUpdate( &mCannotUpdateReason ) &&
        mCannotUpdateReason.empty() ) {
        mCannotUpdateReason = "this copy can't update itself";
        }
    if( mCannotUpdateReason.empty() ) setDarkButtonStyle( &mBrowserButton );
    else setButtonStyle( &mBrowserButton );

    if( inFresh ) {
        lastScreenViewCenter = { 0, 0 };
        setViewCenterPosition( 0, 0 );
        const Updater::Release &release = Updater::getLatestRelease();
        mVersions = "v" + std::to_string( softwareVersionNumber ) + yumSubVersion +
                    "  ->  " + toASCII( release.tag );
        double available = 580 - sTextLeft - mainFont->measureString( sTitle ) - 80;
        if( smallFont->measureString( mVersions.c_str() ) > available ) {
            available -= smallFont->measureString( "..." ) + smallFont->getCharSpacing();
            mVersions.resize( fittingPrefix( smallFont, mVersions.c_str(),
                                             mVersions.size(), available ) );
            mVersions += "...";
            }
        layoutNotes( release.notes );
        mScroll = 0;
        mDraggingNotes = false;
        mRelaunchCountdown = -1;
        }

    updateStatus( true );
    }



double YumUpdatePage::notesBottom() const {
    return mNotice.empty() ? -220 : -150;
    }


double YumUpdatePage::maxScroll() const {
    double extra = mNotesHeight - ( sWellTop - notesBottom() );
    return extra > 0 ? extra : 0;
    }


void YumUpdatePage::scrollBy( double inAmount ) {
    mScroll += inAmount;
    if( mScroll > maxScroll() ) mScroll = maxScroll();
    if( mScroll < 0 ) mScroll = 0;
    }


void YumUpdatePage::pointerDown( float inX, float inY ) {
    mDraggingNotes = inY >= notesBottom() && inY <= sWellTop;
    mLastDragY = inY;
    }


void YumUpdatePage::pointerDrag( float inX, float inY ) {
#ifdef MOBILE
    // the notes follow the finger
    if( mDraggingNotes ) scrollBy( inY - mLastDragY );
#endif
    mLastDragY = inY;
    }


bool YumUpdatePage::handleScroll( int inDir ) {
    // nothing in game.cpp calls base_makeNotActive, so ask who is actually on
    // screen rather than trusting a flag
    if( sActivePage == NULL || currentGamePage != (GamePage *)sActivePage ) {
        return false;
        }

    sActivePage->scrollBy( -inDir * sBodyLineHeight * 3 );
    return true;
    }


void YumUpdatePage::keyDown( unsigned char inASCII ) {
    if( inASCII == 27 && !isBusy() ) setSignal( "back" );
    }


void YumUpdatePage::specialKeyDown( int inKeyCode ) {
    // Only full lines are drawn. Overlap by the tallest line so Page Down
    // never skips a heading that straddled the bottom of the previous page.
    double page = sWellTop - notesBottom() - sHeadingHeight;

    switch( inKeyCode ) {
        case MG_KEY_UP:        scrollBy( -sBodyLineHeight ); break;
        case MG_KEY_DOWN:      scrollBy( sBodyLineHeight ); break;
        case MG_KEY_PAGE_UP:   scrollBy( -page ); break;
        case MG_KEY_PAGE_DOWN: scrollBy( page ); break;
        }
    }



void YumUpdatePage::actionPerformed( GUIComponent *inTarget ) {
    if( isBusy() ) return;

    if( inTarget == &mBackButton ) {
        setSignal( "back" );
        }
    else if( inTarget == &mBrowserButton ) {
        std::string url = Updater::getLatestRelease().pageURL;
        if( url.empty() ) {
            url = "https://github.com/olliez-mods/YummyLife/releases/latest";
            }
        char *urlCopy = stringDuplicate( url.c_str() );
        launchURL( urlCopy );
        delete [] urlCopy;
        }
    else if( inTarget == &mUpdateButton && mCannotUpdateReason.empty() ) {
        Updater::startUpdate();
        updateStatus( true );
        }
    }


void YumUpdatePage::step() {
    updateStatus();

    if( mState != Updater::DONE ) return;

    // a few frames so "Restarting..." gets drawn before the window goes
    if( mRelaunchCountdown < 0 ) mRelaunchCountdown = 3;
    if( mRelaunchCountdown-- > 0 ) return;

    // only comes back if starting the new copy failed; the new version is
    // already in place, so a manual restart picks it up
    Updater::relaunch();
    setSignal( "relaunchFailed" );
    }



void YumUpdatePage::draw( doublePair inViewCenter, double inViewSize ) {
    doublePair pos;

    setDrawColor( 1, 0.75, 0.2, 1 );
    mainFont->drawString( sTitle, { sTextLeft, 286 }, alignLeft );
    drawRect( sTextLeft, 252, 580, 254 );
    setDrawColor( 1, 0.92, 0.75, 1 );
    smallFont->drawString( mVersions.c_str(), { 580, 286 }, alignRight );

    double bottom = notesBottom();
    double viewHeight = sWellTop - bottom;
    setDrawColor( 0.32, 0.30, 0.26, 1 );
    drawRect( sTextLeft, bottom - 10, 580, bottom - 8 );

    for( const Line &line : mLines ) {
        // only lines that fit entirely in the well, there's no clipping
        if( line.top < mScroll - 0.5 ) continue;
        if( line.top + line.height > mScroll + viewHeight + 0.5 ) break;

        double centerY = sWellTop - ( line.top - mScroll ) - line.height / 2;

        if( line.isRule ) {
            setDrawColor( 1, 1, 1, 0.25 );
            drawRect( sTextLeft, centerY - 0.5, sTextRight, centerY + 0.5 );
            }

        if( line.bulletX != 0 ) {
            setDrawColor( line.r, line.g, line.b, 0.8 );
            doublePair dot = { line.bulletX, centerY };
            drawSquare( dot, 2.5 );
            }

        for( const Piece &piece : line.pieces ) {
            // text sits a little under the middle of its line
            pos.x = piece.x;
            pos.y = centerY - 4;

            if( piece.style == CODE ) {
                setDrawColor( 1, 1, 1, 0.12 );
                drawRect( piece.x - 4, centerY - 11,
                          piece.x + piece.width + 4, centerY + 11 );
                setDrawColor( sCodeColor[0], sCodeColor[1], sCodeColor[2], 1 );
                }
            else {
                setDrawColor( line.r, line.g, line.b, 1 );
                }

            line.font->drawString( piece.text.c_str(), pos, alignLeft );

            // the font has no bold, so draw it again a hair to the right
            if( piece.style == BOLD ) {
                pos.x += 1.2;
                line.font->drawString( piece.text.c_str(), pos, alignLeft );
                }
            }

        if( line.underline ) {
            setDrawColor( line.r, line.g, line.b, 0.35 );
            double y = centerY - line.height / 2 + 2;
            drawRect( sTextLeft, y - 0.5, sTextRight, y + 0.5 );
            }
        }

    // ---- scrollbar, to show there's more ----
    if( maxScroll() > 0 ) {
        setDrawColor( 1, 1, 1, 0.16 );
        drawRect( sScrollbarX - 3, bottom, sScrollbarX + 3, sWellTop );

        double thumbHeight = viewHeight * viewHeight / mNotesHeight;
        if( thumbHeight < 30 ) thumbHeight = 30;
        double thumbTop = sWellTop -
            ( mScroll / maxScroll() ) * ( viewHeight - thumbHeight );

        setDrawColor( 1, 0.75, 0.2, 1 );
        drawRect( sScrollbarX - 3, thumbTop - thumbHeight,
                  sScrollbarX + 3, thumbTop );
        }

    if( isBusy() ) {
        drawProgress();
        }
    else if( !mNotice.empty() ) {
        if( mState == Updater::FAILED ) setDrawColor( 1, 0.45f, 0.4f, 1 );
        else setDrawColor( 0.8, 0.8, 0.8, 1 );
        mNotice.draw( { 0, -198 } );
        }
    }



void YumUpdatePage::drawProgress() {
    char progress[128];
    const char *status;
    double fraction = 1;
    bool showBar = true;
    if( mState == Updater::DOWNLOADING ) {
        long long done, total;
        Updater::getProgress( &done, &total );
        status = progress;
        done = std::max( 0LL, done );
        if( total > 0 ) {
            done = std::min( done, total );
            fraction = (double)done / total;
            int percent = done == total ? 100 : std::min( 99, (int)( fraction * 100 ) );
            snprintf( progress, sizeof progress, "DOWNLOADING   %.1f / %.1f MB   (%d%%)",
                      done / 1048576.0, total / 1048576.0, percent );
            }
        else {
            // No size estimate. Report bytes received without a fake total.
            showBar = false;
            snprintf( progress, sizeof progress, "DOWNLOADING   %.1f MB RECEIVED",
                      done / 1048576.0 );
            }
        }
    else {
        status = mState == Updater::INSTALLING ? "INSTALLING..." : "RESTARTING...";
        }

    setDrawColor( 1, 0.75, 0.2, 1 );
    Font *font = mainFont->measureString( status ) > 1120 ? smallFont : mainFont;
    font->drawString( status, { 0, showBar ? -254.0 : -272.0 }, alignCenter );
    if( !showBar ) return;

    setDrawColor( 1, 1, 1, 1 );
    drawRect( -180, -302, 180, -282 );
    setDrawColor( 0, 0, 0, 1 );
    drawRect( -178, -300, 178, -284 );
    setDrawColor( 0.8, 0.8, 0.8, 1 );
    drawRect( -178, -300, -178 + 356 * fraction, -284 );
    }
