#ifndef YUM_UPDATE_PAGE_INCLUDED
#define YUM_UPDATE_PAGE_INCLUDED

#include <string>
#include <vector>

#include "GamePage.h"
#include "TextButton.h"
#include "message.h"
#include "yummyLife.h"

#include "minorGems/game/Font.h"
#include "minorGems/ui/event/ActionListener.h"


// YummyLife: reached from UPDATE YUMMYLIFE on the login screen. Shows the
// latest release's notes, then either opens the release in the browser or
// updates in place and restarts (YummyLife::Updater).
//
// The notes are GitHub markdown, with only what release notes actually use
// understood: headings, bullets, --- rules, `code`, **bold**, link text and
// > quotes. Anything else shows as written.
class YumUpdatePage : public GamePage, public ActionListener {

    public:

        YumUpdatePage();
        ~YumUpdatePage();

        virtual void draw( doublePair inViewCenter, double inViewSize );
        virtual void step();

        virtual void actionPerformed( GUIComponent *inTarget );

        virtual void makeActive( char inFresh );

        virtual void keyDown( unsigned char inASCII );
        virtual void specialKeyDown( int inKeyCode );

        // the mouse wheel never reaches a GamePage, so HetuwMod hands it over
        // while this page is the one on screen
        virtual void pointerDown( float inX, float inY );
        virtual void pointerDrag( float inX, float inY );

        static bool handleScroll( int inDir );

    protected:

        enum Style { PLAIN, CODE, BOLD };

        // a run of same-styled text on one laid-out line
        struct Piece {
            std::string text;
            Style style;
            double x;
            double width;
            };

        struct Line {
            bool isRule;
            Font *font;
            float r, g, b;
            double top;             // distance down from the top of the notes
            double height;
            std::vector<Piece> pieces;
            double bulletX;         // 0 for no bullet
            bool underline;         // a rule under a section heading
            };

        std::vector<Line> mLines;
        double mNotesHeight;
        double mScroll;             // how far down the notes we are

        std::string mVersions;
        std::string mCannotUpdateReason;
        MenuMessage mNotice{ 1120, 60 };
        YummyLife::Updater::State mState = YummyLife::Updater::IDLE;
        int mRelaunchCountdown;     // frames left before restarting

        TextButton mBackButton;
        TextButton mBrowserButton;
        TextButton mUpdateButton;

        void layoutNotes( const std::string &inMarkdown );
        void addText( const std::string &inMarkdown, Font *inFont,
                      float inR, float inG, float inB,
                      double inIndent, double inLineHeight, bool inBullet );
        void addGap( double inHeight, bool inRule );

        void scrollBy( double inAmount );
        double notesBottom() const;
        double maxScroll() const;

        bool mDraggingNotes = false;
        float mLastDragY = 0;     // phones scroll the notes by dragging

        bool isBusy() const;
        void updateStatus( bool inForce = false );
        void drawProgress();

        static YumUpdatePage *sActivePage;
    };

#endif
