#ifdef MOBILE
#include "android/compat/androidApp.h"
#endif
#include "ExistingAccountPage.h"

#include "message.h"
#include "buttonStyle.h"

#include "accountHmac.h"

#include "lifeTokens.h"
#include "fitnessScore.h"

#include <algorithm>

#include "minorGems/game/Font.h"
#include "minorGems/game/game.h"

#include "minorGems/util/stringUtils.h"
#include "minorGems/util/SettingsManager.h"

#include "minorGems/crypto/hashes/sha1.h"


#include "minorGems/graphics/openGL/KeyboardHandlerGL.h"

#include "minorGems/util/random/JenkinsRandomSource.h"

#include "minorGems/formats/encodingUtils.h"
#include "minorGems/game/drawUtils.h"

#include "hetuwmod.h"
#include "yumRebirthComponent.h"
#include "yummyLife.h"

#define SAVE_ACCOUNT_TIMEOUT_SECONDS 8.0

static JenkinsRandomSource randSource;


extern Font *mainFont;
extern Font *smallFont;
extern char gameLoadingFinished();


extern char gamePlayingBack;

extern char *userEmail;
extern char *accountKey;
extern char isAHAP;
extern char tholCompat;


extern char loginEditOverride;

// YummyLife: Used for version checking
extern int versionNumber;
extern int softwareVersionNumber;
extern const char *yumSubVersion;

// These are only set when getModdedClientUpdateStatus() is called, and is successful
int latestMajorClientVersion = -1;
int latestMinorClientVersion = -1;
// Returns -1 for fail, 0 for up-to-date, 1 for minor update, 2 for major update
int getModdedClientUpdateStatus(){
    // Asks GitHub the first time only, the update page reuses the same answer
    int status = YummyLife::Updater::getUpdateStatus();
    const YummyLife::Updater::Release &latest = YummyLife::Updater::getLatestRelease();

    printf("YummyLife: Current version: %d%s, latest: %s\n", softwareVersionNumber, yumSubVersion, latest.tag.c_str());

    if(status < 0) return -1;

    // Update public vars:
    latestMajorClientVersion = latest.major;
    latestMinorClientVersion = latest.minor;

    return status;
}

void forceCompleteTutorial() {
    SettingsManager::setSetting( "tutorialDone", 2 );
}

// result destroyed by caller
static char *getLineageServerURL() {
    char *url;
    
    if( isAHAP ) {
        url = SettingsManager::getStringSetting( "ahapLineageServerURL", "" );
        }
    else {
        url = SettingsManager::getStringSetting( "lineageServerURL", "" );
        }
    
    return url;
    }



ExistingAccountPage::ExistingAccountPage()
        : mEmailField( mainFont, -410, 92, 10, false,
                       tholCompat ? translateWithDefault( "username", "USERNAME:" )
                                  : translate( "email" ),
                       NULL,
                       // forbid only spaces and backslash and 
                       // single/double quotes 
                       "\"' \\" ),
          mKeyField( mainFont, -410, -12, 15, true,
                     translate( "accountKey" ),
                     // allow only ticket code characters
                     "23456789ABCDEFGHJKLMNPQRSTUVWXYZ-" ),
          mAtSignButton( mainFont, -84, 92, "@" ),
          mPasteButton( mainFont, -172, -12, translate( "paste" ), 'v', 'V' ),
          mPasteEmailButton( mainFont, -172, 92, translate( "paste" ), 'v', 'V' ),
          mDisableCustomServerButton( mainFont, 320, 204,
                                      translate( "disableCustomServer" ) ),
          mNextButton( mainFont, -320, -272,
                       translateWithDefault( "nextButton", "NEXT" ) ),
          mBackButton( mainFont, -454, -272, translate( "backButton" ) ),
          mLoginButton( mainFont, -186, -272,
                        translateWithDefault( "playButton", "PLAY" ) ),
          mFriendsButton( mainFont, -320, 84, translateWithDefault( "yummyLifeTwinsButton", "TWINS") ),
          mGenesButton( mainFont, -454, -120, translateWithDefault( "yummyLifeGenesButton", "LIFE DATA" ) ),
          mFamilyTreesButton( mainFont, -186, -120, translate( "familyTrees" ) ),
          mClearAccountButton( mainFont, -514, -120, translateWithDefault( "yummyLifeClearButton", "CLEAR") ),
          mChangeAccountButton( mainFont, -320, -120, translateWithDefault( "yummyLifeChangeAccountButton", "ACCNT MNGR") ),
          mShareAccountButton( mainFont, -126, -120, translateWithDefault( "yummyLifeShareAccountButton", "SHARE") ),
          mCancelButton( mainFont, 320, -272, translate( "quit" ) ),
          mSettingsButton( mainFont, 0, 0, translate( "settingsButton" ) ),
          mYumConfigButton( mainFont, 0, 0,
                            translateWithDefault( "yummyLifeConfigButton",
                                                  "CONFIG" ) ),
          mReviewButton( mainFont, -400, -200, 
                         translate( "postReviewButton" ) ),
          mRetryButton( mainFont, 212, 204, translate( "retryButton" ) ),
          mRedetectButton( mainFont, 428, 204, translate( "redetectButton" ) ),
          mViewAccountButton( mainFont, -514, -120, translate( "view" ) ),
          mTutorialButton( mainFont, 0, 0, translate( "tutorial" ) ),
          mTutOneButton( mainFont, 0, 0, translateWithDefault( "yummyLifeTutOneButton", "T#1" ) ),
          mTutTwoButton( mainFont, 0, 0, translateWithDefault( "yummyLifeTutTwoButton", "T#2" ) ),
          mServicesButton( mainFont, 0, 0, translateWithDefault( "services", "SERVICES" ) ),
          mAHAPSettingsButton( mainFont, 0, 0, translate( "ahapSettings" ) ),
          mNextImageButton( smallFont, 540, 104, translateWithDefault("yummyNextImageButton", "NEXT")),
          mPrevImageButton( smallFont, 100, 104, translateWithDefault("yummyPrevImageButton", "PREV")),
          mUpdateYummyLifeButton( mainFont, 0, 0, translateWithDefault("yummyUpdateYummyLifeButton", "UPDATE YUMMYLIFE")),

          mAcntPrevButton( mainFont, -550, 194, translateWithDefault( "accountPrev", "<" ) ),
          mAcntNextButton( mainFont, -490, 194, translateWithDefault( "accountNext", ">" ) ),
          mAcntSelectButton( mainFont, -406, 194, translateWithDefault( "accountSelect", "S" ) ),
          mAcntEditButton( mainFont, -346, 194, translateWithDefault( "accountEdit", "E" ) ),
          mAcntDeleteButton( mainFont, -286, 194, translateWithDefault( "accountDelete", "D" ) ),
          mAcntDeleteConfirmButton( mainFont, -286, 194, translateWithDefault( "accountDeleteConfirm", "?" ) ),
          mAcntNewButton( mainFont, -226, 194, translateWithDefault( "accountNew", "+" ) ),
          mAcntCloseButton( mainFont, -90, 194, translateWithDefault( "accountClose", "X" ) ),

          mAcntConfirmButton( mainFont, -196, -244, translateWithDefault( "accountConfirm", "Confirm" ) ),
          mAcntCancelButton( mainFont, -444, -244, translateWithDefault( "accountCancel", "Cancel" ) ),
          mAcntEmailField( mainFont, -270, 92, 8, false,
                           translate( "email" ),
                           NULL,
                           "\"' \\" ),
          mAcntKeyField( mainFont, -270, 16, 10, true,
                           translate( "accountKey" ),
                           "0123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-" ),
          mAcntNotesField( mainFont, -270, -60, 8, false,
                           translateWithDefault( "yummyLifeAccountNotesField", "NOTES" ),
                            NULL,
                            NULL ),

          mAcntPasteButton( mainFont, -500, 194, translate( "paste" ), 'v', 'V' ),
          mAccessTokenCopyButton( mainFont, -320, 92, translateWithDefault( "accessTokenCopy", "Copy Access Token" ) ),
          mDeleteSharedAccountButton( mainFont, -320, -148, translateWithDefault( "deleteSharedAccount", "Delete Shared Account" ) ),

          mTholSpawnModeButton( mainFont, -500, -60, "RANDOM" ),
          mTholFamilyField( mainFont, -232, -60, 7, true,
                            NULL,
                            // 2HOL family names are stored in caps
                            "ABCDEFGHIJKLMNOPQRSTUVWXYZ" ),
          mTholSeedField( mainFont, -232, -60, 7, false,
                          NULL,
                          NULL,
                          // spaces split and hash ends the LOGIN message
                          " #" ),

          mYumRebirth( mainFont, -200, -100, -10.0, -50.0 ),
          mPageActiveStartTime( 0 ),
          mFramesCounted( 0 ),
          mFPSMeasureDone( false ) {
    
    
    if( userEmail != NULL && accountKey != NULL ) {
        mEmailField.setText( userEmail );
        mKeyField.setText( accountKey );
        mPlayPane = userEmail[0] && accountKey[0];
        }

    mEmailField.setLabelTop( true );
    mKeyField.setLabelTop( true );
    mEmailField.setWidth( 340 );
    mKeyField.setWidth( 340 );
    mTholFamilyField.setWidth( 344 );
    mTholSeedField.setWidth( 344 );
    mAcntEmailField.setWidth( 360 );
    mAcntKeyField.setWidth( 360 );
    mAcntNotesField.setWidth( 360 );

    mPasteButton.setSize( 112, 48 );
    mPasteEmailButton.setSize( 112, 48 );
    mAtSignButton.setSize( 48, 48 );
    mNextButton.setSize( 520, 60 );
    mBackButton.setSize( 252, 60 );
    mLoginButton.setSize( 252, 60 );
    mFriendsButton.setSize( 520, 60 );
    mGenesButton.setSize( 252, 56 );
    mFamilyTreesButton.setSize( 252, 56 );
    mClearAccountButton.setSize( 132, 56 );
    mShareAccountButton.setSize( 132, 56 );
    mPrevImageButton.setSize( 80, 48 );
    mNextImageButton.setSize( 80, 48 );
    mRetryButton.setSize( 196, 52 );
    mRedetectButton.setSize( 196, 52 );
    for( TextButton *button : { &mAcntPrevButton, &mAcntNextButton,
                                &mAcntSelectButton, &mAcntEditButton,
                                &mAcntDeleteButton, &mAcntDeleteConfirmButton,
                                &mAcntNewButton, &mAcntCloseButton } ) {
        button->setSize( 52, 52 );
        }
    mAcntConfirmButton.setSize( 216, 56 );
    mAcntCancelButton.setSize( 216, 56 );

    setButtonStyle( &mNextButton );
    setButtonStyle( &mBackButton );
    setButtonStyle( &mLoginButton );
    setButtonStyle( &mFriendsButton );
    setButtonStyle( &mGenesButton );
    setButtonStyle( &mFamilyTreesButton );
    setButtonStyle( &mClearAccountButton );
    setButtonStyle( &mChangeAccountButton );
    setButtonStyle( &mShareAccountButton );
    setButtonStyle( &mCancelButton );
    setButtonStyle( &mSettingsButton );
    setButtonStyle( &mYumConfigButton );
    setButtonStyle( &mReviewButton );
    setButtonStyle( &mAtSignButton );
    setButtonStyle( &mPasteButton );
    setButtonStyle( &mPasteEmailButton );
    setButtonStyle( &mRetryButton );
    setButtonStyle( &mRedetectButton );
    setButtonStyle( &mViewAccountButton );
    setButtonStyle( &mTutorialButton );
    setButtonStyle( &mTutOneButton );
    setButtonStyle( &mTutTwoButton );
    setButtonStyle( &mServicesButton );
    setButtonStyle( &mAHAPSettingsButton );

    setDarkButtonStyle( &mNextImageButton );
    setDarkButtonStyle( &mPrevImageButton );

    setButtonStyle( &mUpdateYummyLifeButton );

    setButtonStyle( &mDisableCustomServerButton );

    setButtonStyle( &mAcntNextButton );
    setButtonStyle( &mAcntPrevButton );
    setButtonStyle( &mAcntDeleteButton );
    setButtonStyle( &mAcntDeleteConfirmButton );
    setButtonStyle( &mAcntSelectButton );
    setButtonStyle( &mAcntEditButton );
    setButtonStyle( &mAcntNewButton );
    setButtonStyle( &mAcntCloseButton );
    setButtonStyle( &mAcntConfirmButton );
    setButtonStyle( &mAcntCancelButton );
    setButtonStyle( &mAcntPasteButton );
    setButtonStyle( &mAccessTokenCopyButton );
    setButtonStyle( &mDeleteSharedAccountButton );
    setButtonStyle( &mTholSpawnModeButton );

    addComponent( &mNextButton );
    addComponent( &mBackButton );
    addComponent( &mLoginButton );
    addComponent( &mFriendsButton );
    addComponent( &mGenesButton );
    addComponent( &mFamilyTreesButton );
    addComponent( &mClearAccountButton );
    addComponent( &mChangeAccountButton );
    addComponent( &mShareAccountButton );
    addComponent( &mCancelButton );
    addComponent( &mSettingsButton );
    addComponent( &mYumConfigButton );
    // addComponent( &mReviewButton ); YummyLife: Disabled for now
    addComponent( &mAtSignButton );
    addComponent( &mPasteButton );
    addComponent( &mPasteEmailButton );
    addComponent( &mEmailField );
    addComponent( &mKeyField );
    addComponent( &mRetryButton );
    addComponent( &mRedetectButton );
    addComponent( &mDisableCustomServerButton );

    addComponent( &mViewAccountButton );
    addComponent( &mTutorialButton );
    addComponent( &mTutOneButton );
    addComponent( &mTutTwoButton );
    addComponent( &mServicesButton );
    addComponent( &mAHAPSettingsButton );

    addComponent( &mNextImageButton );
    addComponent( &mPrevImageButton );

    addComponent( &mUpdateYummyLifeButton );

    addComponent( &mAcntNextButton );
    addComponent( &mAcntPrevButton );
    addComponent( &mAcntDeleteButton );
    addComponent( &mAcntDeleteConfirmButton );
    addComponent( &mAcntSelectButton );
    addComponent( &mAcntEditButton );
    addComponent( &mAcntNewButton );
    addComponent( &mAcntCloseButton );
    addComponent( &mAcntConfirmButton );
    addComponent( &mAcntCancelButton );
    addComponent( &mAcntEmailField );
    addComponent( &mAcntKeyField );
    addComponent( &mAcntNotesField );
    addComponent( &mAcntPasteButton );
    addComponent( &mAccessTokenCopyButton );
    addComponent( &mDeleteSharedAccountButton );

    addComponent( &mTholSpawnModeButton );
    addComponent( &mTholFamilyField );
    addComponent( &mTholSeedField );

    //addComponent( &mYumRebirth ); Yummylife: Disabled for now
    
    mNextButton.addActionListener( this );
    mBackButton.addActionListener( this );
    mLoginButton.addActionListener( this );
    mFriendsButton.addActionListener( this );
    mGenesButton.addActionListener( this );
    mFamilyTreesButton.addActionListener( this );
    mClearAccountButton.addActionListener( this );
    mChangeAccountButton.addActionListener( this );
    mShareAccountButton.addActionListener( this );
    
    mCancelButton.addActionListener( this );
    mSettingsButton.addActionListener( this );
    mYumConfigButton.addActionListener( this );
    mReviewButton.addActionListener( this );
    
    mAtSignButton.addActionListener( this );
    mPasteButton.addActionListener( this );
    mPasteEmailButton.addActionListener( this );

    mRetryButton.addActionListener( this );
    mRedetectButton.addActionListener( this );

    mViewAccountButton.addActionListener( this );
    mTutorialButton.addActionListener( this );
    mTutOneButton.addActionListener( this );
    mTutTwoButton.addActionListener( this );
    mServicesButton.addActionListener( this );
    mAHAPSettingsButton.addActionListener( this );

    mAcntNextButton.addActionListener( this );
    mAcntPrevButton.addActionListener( this );
    mAcntDeleteButton.addActionListener( this );
    mAcntDeleteConfirmButton.addActionListener( this );
    mAcntSelectButton.addActionListener( this );
    mAcntEditButton.addActionListener( this );
    mAcntNewButton.addActionListener( this );
    mAcntCloseButton.addActionListener( this );
    mAcntConfirmButton.addActionListener( this );
    mAcntCancelButton.addActionListener( this );
    mAcntPasteButton.addActionListener( this );
    mAccessTokenCopyButton.addActionListener( this );
    mDeleteSharedAccountButton.addActionListener( this );
    mTholSpawnModeButton.addActionListener( this );

    char *tholFamily =
        SettingsManager::getStringSetting( "tholTargetFamily", "" );
    mTholFamilyField.setText( tholFamily );
    delete [] tholFamily;

    char *tholSeed = SettingsManager::getStringSetting( "tholSpawnSeed", "" );
    mTholSeedField.setText( tholSeed );
    delete [] tholSeed;

    mTholSpawnModeButton.setVisible( false );
    mTholFamilyField.setVisible( false );
    mTholSeedField.setVisible( false );
    updateTholSpawnMode();

    // YummyLife: Setup the Gallery control buttons
    mNextImageButton.addActionListener( this );
    mPrevImageButton.addActionListener( this );
    mNextImageButton.setDrawBackground(false);
    mPrevImageButton.setDrawBackground(false);

    mUpdateYummyLifeButton.addActionListener( this );

    mChangeGameButton = NULL;
#ifdef MOBILE
    mChangeGameButton = new TextButton( mainFont, 0, 0, "CHANGE GAME" );
    setButtonStyle( mChangeGameButton );
    addComponent( mChangeGameButton );
    mChangeGameButton->addActionListener( this );
#endif

    mDisableCustomServerButton.addActionListener( this );

    mRetryButton.setVisible( false );
    mRedetectButton.setVisible( false );
    mDisableCustomServerButton.setVisible( false );
    mTutorialButton.setVisible( false );
    mTutOneButton.setVisible( false );
    mTutTwoButton.setVisible( false );
    mUpdateYummyLifeButton.setVisible( false );

    mAcntNextButton.setVisible( false );
    mAcntPrevButton.setVisible( false );
    mAcntDeleteButton.setVisible( false );
    mAcntDeleteConfirmButton.setVisible( false );
    mAcntSelectButton.setVisible( false );
    mAcntEditButton.setVisible( false );
    mAcntNewButton.setVisible( false );
    mAcntCloseButton.setVisible( false );
    
    mAtSignButton.setMouseOverTip( translate( "atSignTip" ) );
    mSettingsButton.setMouseOverTip(
        translateWithDefault( "gameSettingsTip", "CHANGE GAME SETTINGS" ) );
    mCancelButton.setMouseOverTip(
        translateWithDefault( "quitGameTip", "CLOSE THE GAME" ), true );
    mPasteEmailButton.setMouseOverTip(
        translateWithDefault( "pasteEmailTip", "PASTE YOUR EMAIL ADDRESS" ) );
    mPasteButton.setMouseOverTip(
        translateWithDefault( "pasteKeyTip", "PASTE YOUR ACCOUNT KEY" ) );
    mViewAccountButton.setMouseOverTip(
        translateWithDefault( "viewAccountTip", "SHOW OR HIDE ACCOUNT DETAILS" ) );

    mNextButton.setMouseOverTip(
        translateWithDefault( "nextToGameTip", "CHOOSE HOW TO PLAY" ), true );
    mBackButton.setMouseOverTip(
        translateWithDefault( "backToAccountTip", "BACK TO ACCOUNT DETAILS" ), true );
    mLoginButton.setMouseOverTip(
        translateWithDefault( "yummyLifeLoginButtonTip", "PLAY ONLINE - GOOD LUCK <3" ), true );
    mClearAccountButton.setMouseOverTip( translate( "clearAccountTip" ) );
    mChangeAccountButton.setMouseOverTip( translateWithDefault( "yummyLifeChangeAccountButtonTip", "SWITCH TO A DIFFERENT ACCOUNT") );
    mShareAccountButton.setMouseOverTip( translateWithDefault( "yummyLifeShareAccountButtonTip", "SAFELY SHARE ACCOUNT WITH FRIENDS") );
    
    mFriendsButton.setMouseOverTip( translate( "friendsTip" ) );
    mGenesButton.setMouseOverTip( translate( "genesTip" ) );
    mFamilyTreesButton.setMouseOverTip( translate( "familyTreesTip" ) );

    mTutorialButton.setMouseOverTip( translateWithDefault("yummyLifeTutorialButtonTip", "CHOOSE A TUTORIAL"));
    mTutOneButton.setMouseOverTip( translateWithDefault("yummyLifeTutOneButtonTip", "PLAY TUTORIAL #1"));
    mTutTwoButton.setMouseOverTip( translateWithDefault("yummyLifeTutTwoButtonTip", "PLAY TUTORIAL #2"));

    mAcntNextButton.setMouseOverTip( translateWithDefault("yummyLifeAcntNextButtonTip", "NEXT ACCOUNT"));
    mAcntPrevButton.setMouseOverTip( translateWithDefault("yummyLifeAcntPrevButtonTip", "PREVIOUS ACCOUNT"));
    mAcntDeleteButton.setMouseOverTip( translateWithDefault("yummyLifeAcntDeleteButtonTip", "DELETE ACCOUNT"));
    mAcntDeleteConfirmButton.setMouseOverTip( translateWithDefault("yummyLifeAcntDeleteConfirmButtonTip", "CONFIRM DELETE"));
    mAcntSelectButton.setMouseOverTip( translateWithDefault("yummyLifeAcntSelectButtonTip", "SELECT ACCOUNT"));
    mAcntEditButton.setMouseOverTip( translateWithDefault("yummyLifeAcntEditButtonTip", "EDIT ACCOUNT"));
    mAcntNewButton.setMouseOverTip( translateWithDefault("yummyLifeAcntNewButtonTip", "NEW ACCOUNT"));
    mAcntCloseButton.setMouseOverTip( translateWithDefault("yummyLifeAcntCloseButtonTip", "CLOSE WINDOW"));
    
    
    mYumConfigButton.setMouseOverTip(
        translateWithDefault( "yummyLifeConfigButtonTip",
                              "YUMMYLIFE MOD SETTINGS" ) );
    mServicesButton.setMouseOverTip( translate( "servicesTip" ) );
    

    int reviewPosted = SettingsManager::getIntSetting( "reviewPosted", 0 );
    
    if( reviewPosted ) {
        mReviewButton.setLabelText( translate( "updateReviewButton" ) );
        }
    

    // YummyLife: Check for updates, and display button if needed
    if(HetuwMod::bCheckGitHubForUpdates) {
        int updateYummyLifeStatus = getModdedClientUpdateStatus(); // This function call may delay game start, usually less than 0.1 seconds
        if(updateYummyLifeStatus > 0) { // 1 or 2 means minor or major update available, set button visible and set tip
            mUpdateYummyLifeButton.setVisible(true);
            const char *updateType = (updateYummyLifeStatus == 1) ? "MINOR" : "MAJOR";
            char *tip = autoSprintf(translateWithDefault("updateAvailable", "%s UPDATE (v%d.%d)"), updateType, latestMajorClientVersion, latestMinorClientVersion);
            mUpdateYummyLifeButton.setMouseOverTip(tip);
            delete [] tip;
        }
    }

    // Timed notifications stay above the menu.
    setCustomTipHeight( 300 );
    setStatusPosition( true );
    
    // YummyLife: Initilize the gallery
    YummyLife::Gallery::initGallery("screenShots");

    // YummyLife: Initilize live resources (for gallery)
    if(HetuwMod::bAllowLiveResources) {
        string clientVersionTag = "v" + std::to_string(versionNumber) + string(yumSubVersion);
        YummyLife::LiveResources::initLiveResources(clientVersionTag.c_str());
    }

    // Couldn't load gallery, or no screenshots taken
    if(YummyLife::Gallery::getGallerySize() <= 0) {
        mNextImageButton.setVisible(false);
        mPrevImageButton.setVisible(false);
    }else{
        // Set bounds, and load a random image
        YummyLife::Gallery::setGalleryMaxDimensions( 340, 160 );
        YummyLife::Gallery::loadRandomGalleryImage();
    }

    YummyLife::AccountManager::loadSavedAccounts();
}
          
        
ExistingAccountPage::~ExistingAccountPage() {
    delete mChangeGameButton;
    }



void ExistingAccountPage::clearFields() {
    mEmailField.setText( "" );
    mKeyField.setText( "" );
    mPlayPane = false;
    }



void ExistingAccountPage::showReviewButton( char inShow ) {
    mReviewButton.setVisible( inShow );
    }



void ExistingAccountPage::showDisableCustomServerButton( char inShow ) {
    mOfferDisableServer = inShow;
    mDisableCustomServerButton.setVisible( inShow && !mRetryButton.isVisible() );
    }




static std::string fieldText( TextField &field ) {
    char *text = field.getText();
    std::string result( text );
    delete [] text;
    return result;
    }


// TextField holds a global focus pointer, even if a parent hides it.
static void showField( TextField &field, bool visible ) {
    if( !visible && field.isFocused() ) field.unfocus();
    field.setVisible( visible );
    }


void ExistingAccountPage::makeActive( char inFresh ) {
    mYumRebirth.onMakeActive();
    mFramesCounted = 0;
    mPageActiveStartTime = game_getCurrentTime();

    if( SettingsManager::getIntSetting( "skipFPSMeasure", 0 ) ) {
        mFPSMeasureDone = true;
        }
    else if( mRetryButton.isVisible() ) {
        mFPSMeasureDone = false;
        }
    mRetryButton.setVisible( false );
    mRedetectButton.setVisible( false );
    // Quick load allows login while the banks load in the background.
    mCanStart = mFPSMeasureDone || !gameLoadingFinished();
    if( mFPSMeasureDone ) {
        triggerLifeTokenUpdate();
        triggerFitnessScoreUpdate();
        }

    char *url = getLineageServerURL();
    mLineageAvailable = url[0] && isURLLaunchSupported();
    delete [] url;

    showEditAccountWindow = false;
    showChangeAccountWindow = false;
    inSaveAccountProcess = false;
    confirmDeleteAccount = false;
    mTutOneButton.setVisible( false );
    mTutTwoButton.setVisible( false );

    mSteamAccount = SettingsManager::getIntSetting( "useSteamUpdate", 0 ) &&
                    !loginEditOverride;
    if( loginEditOverride ) {
        loginEditOverride = false;
        showPlayPane( false );
        if( mEmailField.isVisible() ) {
            mKeyField.setContentsHidden( false );
            mEmailField.focus();
            updateFieldButtons();
            }
        }
    else {
        // Visiting settings or cancelling TWINS preserves the current step.
        showPlayPane( mPlayPane );
        }
    }


void ExistingAccountPage::makeNotActive() {
    for( TextField *field : { &mEmailField, &mKeyField, &mTholFamilyField,
                              &mTholSeedField, &mAcntEmailField, &mAcntKeyField,
                              &mAcntNotesField } ) {
        field->unfocus();
        }
    }


void ExistingAccountPage::setSignal( const char *inSignal ) {
    // The game switches pages directly when consuming a signal.
    makeNotActive();
    GamePage::setSignal( inSignal );
    }


void ExistingAccountPage::showPlayPane( bool inPlay ) {
    mPlayPane = inPlay;
    // NEXT does not commit credentials. Do not show another account's
    // history or sign a family tree link with its key while editing.
    mShowLocalStats = inPlay && userEmail && userEmail[0] && accountKey &&
                      fieldText( mEmailField ) == userEmail &&
                      fieldText( mKeyField ) == accountKey &&
                      YummyLife::AccountManager::loginSharedAccountIndex == -1;
    mHideAccount = true;
    mViewAccountButton.setLabelText( translate( "view" ) );
    mViewAccountButton.setSize( 132, 56 );
    updateMenu();
    if( mEmailField.isVisible() ) {
        bool emptyEmail = fieldText( mEmailField ).empty();
        bool emptyKey = fieldText( mKeyField ).empty();
        mEmailField.unfocus();
        mKeyField.unfocus();
        mEmailField.setContentsHidden( !emptyEmail );
        mKeyField.setContentsHidden( !emptyKey );
        if( emptyEmail ) mEmailField.focus();
        else if( emptyKey ) mKeyField.focus();
        updateFieldButtons();
        }
    }


void ExistingAccountPage::updateFieldButtons() {
    bool clipboard = isClipboardSupported();
    mPasteButton.setVisible( clipboard && mKeyField.isFocused() );
    mPasteEmailButton.setVisible( clipboard && mEmailField.isFocused() );
    mAtSignButton.setVisible( mEmailField.isFocused() );
    mAcntPasteButton.setVisible( clipboard && !inSaveAccountProcess &&
        ( mAcntEmailField.isFocused() || mAcntKeyField.isFocused() ||
          mAcntNotesField.isFocused() ) );
    }


void ExistingAccountPage::updateLifeButtons() {
    bool show = mLoginButton.isVisible() && !tholCompat && mShowLocalStats;
    bool genes = show && isFitnessScoreReady();
    bool trees = show && mLineageAvailable;
    mGenesButton.setVisible( genes );
    mFamilyTreesButton.setVisible( trees );
    mGenesButton.setPosition( trees ? -454 : -320, -120 );
    mFamilyTreesButton.setPosition( genes ? -186 : -320, -120 );
    }


void ExistingAccountPage::updateMenu() {
    bool dialog = showChangeAccountWindow || showEditAccountWindow;
    bool account = !dialog && !mPlayPane;
    bool play = !dialog && mPlayPane;
    bool shared = YummyLife::AccountManager::loginSharedAccountIndex != -1;
    bool share = !shared && HetuwMod::bEnableSharedAccountFeatures;

    showField( mEmailField, account && !mSteamAccount && !shared );
    showField( mKeyField, mEmailField.isVisible() );
    mViewAccountButton.setVisible( account && mSteamAccount && !shared );
    mClearAccountButton.setVisible( account && ( !mSteamAccount || shared ) );
    mChangeAccountButton.setVisible( account );
    mChangeAccountButton.setPosition( share ? -320 : -248, -120 );
    mChangeAccountButton.setSize( share ? 232 : 376, 56 );
    mShareAccountButton.setVisible( account && share );
    mNextButton.setVisible( account );
    mBackButton.setVisible( play );
    mLoginButton.setVisible( play && mCanStart );
    mFriendsButton.setVisible( play && mCanStart );
    updateLifeButtons();

    bool spawn = play && tholCompat;
    mTholSpawnModeButton.setVisible( spawn );
    showField( mTholFamilyField, spawn && mTholSpawnMode == 1 );
    showField( mTholSeedField, spawn && mTholSpawnMode == 2 );

    mAcntCloseButton.setVisible( dialog );
    mAcntNewButton.setVisible( showChangeAccountWindow );
    bool list = showChangeAccountWindow && hoveredAccountIndex >= 0;
    mAcntNextButton.setVisible( list );
    mAcntPrevButton.setVisible( list );
    mAcntDeleteButton.setVisible( list && !confirmDeleteAccount );
    mAcntDeleteConfirmButton.setVisible( list && confirmDeleteAccount );
    mAcntSelectButton.setVisible( list );
    mAcntEditButton.setVisible( list );

    bool edit = showEditAccountWindow;
    bool token = edit && editAccountIndex >= 0 &&
        YummyLife::AccountManager::accounts[editAccountIndex].type ==
        YummyLife::AccountManager::Account::SHARED;
    showField( mAcntEmailField, edit && !token );
    showField( mAcntKeyField, edit );
    showField( mAcntNotesField, edit );
    mAcntCancelButton.setVisible( edit );
    mAcntConfirmButton.setVisible( edit && !inSaveAccountProcess );
    mAccessTokenCopyButton.setVisible( token );
    mDeleteSharedAccountButton.setVisible( token &&
        YummyLife::AccountManager::accounts[editAccountIndex].isOwner );

    layoutRightPane();
    updateFieldButtons();
    }


void ExistingAccountPage::layoutRightPane() {
    bool enabled = !showChangeAccountWindow && !showEditAccountWindow;
    bool gallery = YummyLife::Gallery::getGallerySize() > 0;
    mNextImageButton.setVisible( gallery );
    mPrevImageButton.setVisible( gallery );
    mAHAPSettingsButton.setVisible( isAHAP );
    mTutorialButton.setVisible( true );
    mDisableCustomServerButton.setVisible( mOfferDisableServer && !mRetryButton.isVisible() );
    mDisableCustomServerButton.setActive( enabled );
    mRetryButton.setActive( enabled );
    mRedetectButton.setActive( enabled );

    // Leave room for the gallery by pairing related actions on those menus.
    // Anchor QUIT to the same baseline as PLAY on every platform.
    struct Row { TextButton *left, *right; };
    Row rows[8];
    int count = 0;
    rows[count++] = { &mSettingsButton, gallery ? &mYumConfigButton : nullptr };
    if( !gallery ) rows[count++] = { &mYumConfigButton, nullptr };
    rows[count++] = { &mTutorialButton, nullptr };
    rows[count++] = { &mServicesButton,
                      gallery && isAHAP ? &mAHAPSettingsButton : nullptr };
    if( isAHAP && !gallery ) rows[count++] = { &mAHAPSettingsButton, nullptr };
    if( mChangeGameButton ) rows[count++] = { mChangeGameButton, nullptr };
    if( mUpdateYummyLifeButton.isVisible() ) {
        rows[count++] = { &mUpdateYummyLifeButton, nullptr };
        }
    rows[count++] = { &mCancelButton, nullptr };

    double spacing = ( gallery ? 256.0 : 400.0 ) / ( count - 1 );
    // Leave a line of space for the hover tip wherever the row count allows.
    double height = std::max( 44.0, std::min( 60.0, spacing - 36 ) );
    for( int i=0; i<count; i++ ) {
        double y = -272 + ( count - 1 - i ) * spacing;
        Row row = rows[i];
        row.left->setPosition( row.right ? 186 : 320, y );
        double width = row.left == &mUpdateYummyLifeButton ? 380 : 320;
        row.left->setSize( row.right ? 252 : width, height );
        row.left->setActive( enabled );
        if( row.right ) {
            row.right->setPosition( 454, y );
            row.right->setSize( 252, height );
            row.right->setActive( enabled );
            }
        }
    double y = mTutorialButton.getPosition().y;
    mTutOneButton.setPosition( 104, y );
    mTutTwoButton.setPosition( 536, y );
    for( TextButton *button : { &mTutOneButton, &mTutTwoButton } ) {
        button->setSize( 88, height );
        button->setActive( enabled && mCanStart );
        }
    mTutorialButton.setActive( enabled && mCanStart );
    }


void ExistingAccountPage::setChangeAccountWindow( bool open, int hover ) {
    showChangeAccountWindow = open;
    confirmDeleteAccount = false;
    if( open ) {
        showEditAccountWindow = false;
        selectedAccountIndex = YummyLife::AccountManager::loginSharedAccountIndex;
        if( selectedAccountIndex == -1 ) {
            selectedAccountIndex = YummyLife::AccountManager::findMatchingLocalAccount(
                fieldText( mEmailField ).c_str(), fieldText( mKeyField ).c_str() );
            }
        int count = YummyLife::AccountManager::accounts.size();
        if( hover >= 0 ) hoveredAccountIndex = hover;
        if( hoveredAccountIndex < 0 || hoveredAccountIndex >= count ) {
            hoveredAccountIndex = count ? std::max( 0, selectedAccountIndex ) : -1;
            }
        updateMenu();
        }
    else {
        showPlayPane( mPlayPane );
        }
    }


void ExistingAccountPage::setEditAccountWindow( bool open, int accountIndex ) {
    showEditAccountWindow = open;
    if( open ) {
        showChangeAccountWindow = false;
        YummyLife::AccountManager::Account acc;
        editAccountIndex = YummyLife::AccountManager::findAccountByIndex(
            accountIndex, &acc );
        bool shared = editAccountIndex != -1 && acc.type == acc.SHARED;
        mAcntEmailField.setText( acc.email.c_str() );
        mAcntKeyField.setText( shared ? acc.account_access_token.c_str()
                                      : acc.key.c_str() );
        mAcntNotesField.setText( acc.notes.c_str() );
        updateMenu();
        if( shared ) mAcntKeyField.focus();
        else mAcntEmailField.focus();
        updateFieldButtons();
        }
    else {
        inSaveAccountProcess = false;
        updateMenu();
        }
    }


void ExistingAccountPage::onAccountDeleteConfirmed() {
    printf("Deleting account at index %d\n", hoveredAccountIndex);
    bool result = YummyLife::AccountManager::deleteAccountAtIndex(hoveredAccountIndex);
    if(!result) {
        printf("Failed to delete account at index %d\n", hoveredAccountIndex);
        displayTipMessage("Failed to delete account.", "red", 4000);
        return;
    }
    int &shared = YummyLife::AccountManager::loginSharedAccountIndex;
    if( shared == hoveredAccountIndex ) {
        updateLoginInfo( "", "" );
        }
    else if( shared > hoveredAccountIndex ) shared--;
    // Adjust hovered index
    if(hoveredAccountIndex >= (int)YummyLife::AccountManager::accounts.size()) {
        hoveredAccountIndex = (int)YummyLife::AccountManager::accounts.size() - 1;
    }
    YummyLife::AccountManager::saveAccounts();
    setEditAccountWindow(false);
    setChangeAccountWindow(true, hoveredAccountIndex); // Refresh
}
void ExistingAccountPage::onAccountDeleteCancelled() {
    confirmDeleteAccount = false;
    mAcntDeleteButton.setVisible(true);
    mAcntDeleteConfirmButton.setVisible(false);
}
void ExistingAccountPage::onAccountDeleteStarted() {
    confirmDeleteAccount = true;
    mAcntDeleteButton.setVisible(false);
    mAcntDeleteConfirmButton.setVisible(true);
}


void ExistingAccountPage::step() {
    updateFieldButtons();
    updateLifeButtons();

    if( inSaveAccountProcess ) {
        const char *name = getLeaderboardName();
        bool timedOut = game_getCurrentTime() - accountSaveStartTime >= SAVE_ACCOUNT_TIMEOUT_SECONDS;
        if( timedOut || name ) {
            auto &account = YummyLife::AccountManager::accounts[editAccountIndex];
            account.leaderboardName = name ? name : "";
            YummyLife::AccountManager::saveAccounts();
            setEditAccountWindow( false );
            setChangeAccountWindow( true, editAccountIndex );
            }
        }
    }



void ExistingAccountPage::actionPerformed( GUIComponent *inTarget ) {
#ifdef MOBILE
    if( inTarget == mChangeGameButton ) {
        androidChangeGame();
        return;
        }
#endif
    if( inTarget == &mNextButton ) {
        showPlayPane( true );
        }
    else if( inTarget == &mBackButton ) {
        showPlayPane( false );
        }
    else if( inTarget == &mLoginButton ) {
        forceCompleteTutorial();
        processLogin( true, "done" );
        }
    else if( inTarget == &mTutorialButton ) {
        bool v = mTutOneButton.isVisible();
        mTutOneButton.setVisible(!v);
        mTutTwoButton.setVisible(!v);
        }
    else if( inTarget == &mTutOneButton ) {
        forceCompleteTutorial();
        processLogin( true, "tutorial1" );
        }
    else if( inTarget == &mTutTwoButton ) {
        forceCompleteTutorial();
        processLogin( true, "tutorial2" );
        }
    else if( inTarget == &mTholSpawnModeButton ) {
        int mode = ( mTholSpawnMode + 1 ) % 3;
        SettingsManager::setSetting( "tholSpawnMode", mode );
        updateTholSpawnMode();
        updateMenu();
        if( mode == 1 ) mTholFamilyField.focus();
        else if( mode == 2 ) mTholSeedField.focus();
        }
    else if( inTarget == &mServicesButton ) {
        setSignal( "services" );
        }
    else if( inTarget == &mAHAPSettingsButton ) {
        setSignal( "ahapSettings" );
        }
    else if( inTarget == &mClearAccountButton ) {
        SettingsManager::setSetting( "email", "" );
        SettingsManager::setSetting( "accountKey", "" );
        SettingsManager::setSetting( "loginSuccess", 0 );
        SettingsManager::setSetting( "twinCode", "" );

        updateLoginInfo( "", "" );
        showPlayPane( false );
        }
    else if( inTarget == &mFriendsButton ) {
        processLogin( true, "friends" );
        }
    else if( inTarget == &mGenesButton ) {
        setSignal( "genes" );
        }
    else if( inTarget == &mFamilyTreesButton ) {
        char *url = getLineageServerURL();

        if( strcmp( url, "" ) != 0 ) {
            char *email = mEmailField.getText();
            
            char *string_to_hash = 
                autoSprintf( "%d", 
                             randSource.getRandomBoundedInt( 0, 2000000000 ) );
             
            char *pureKey = getPureAccountKey();
            
            char *ticket_hash = hmac_sha1( pureKey, string_to_hash );

            delete [] pureKey;

            char *lowerEmail = stringToLowerCase( email );

            char *emailHash = computeSHA1Digest( lowerEmail );

            delete [] lowerEmail;

            char *fullURL = autoSprintf( "%s?action=front_page&email_sha1=%s"
                                         "&ticket_hash=%s"
                                         "&string_to_hash=%s",
                                         url, emailHash, 
                                         ticket_hash, string_to_hash );
            delete [] email;
            delete [] emailHash;
            delete [] ticket_hash;
            delete [] string_to_hash;
            
            launchURL( fullURL );
            delete [] fullURL;
            }
        delete [] url;
        }
    else if( inTarget == &mViewAccountButton ) {
        if( mHideAccount ) {
            mViewAccountButton.setLabelText( translate( "hide" ) );
            }
        else {
            mViewAccountButton.setLabelText( translate( "view" ) );
            }
        mViewAccountButton.setSize( 132, 56 );
        mHideAccount = ! mHideAccount;
        }
    else if( inTarget == &mCancelButton ) {
        setSignal( "quit" );
        }
    else if( inTarget == &mSettingsButton ) {
        setSignal( "settings" );
        }
    else if( inTarget == &mYumConfigButton ) {
        setSignal( "yumSettings" );
        }
    else if( inTarget == &mReviewButton ) {
        if( userEmail != NULL ) {
            delete [] userEmail;
            }
        userEmail = mEmailField.getText();
        
        if( accountKey != NULL ) {
            delete [] accountKey;
            }
        accountKey = mKeyField.getText();
        
        setSignal( "review" );
        }
    else if( inTarget == &mAtSignButton ) {
        mEmailField.insertCharacter( '@' );
        }
    else if( inTarget == &mPasteButton ) {
        char *clipboardText = getClipboardText();
        
        mKeyField.setText( clipboardText );
    
        delete [] clipboardText;
        }
    else if( inTarget == &mPasteEmailButton ) {
        char *clipboardText = getClipboardText();
        
        mEmailField.setText( clipboardText );
    
        delete [] clipboardText;
        }
    else if( inTarget == &mRetryButton ) {
        mFPSMeasureDone = false;
        mPageActiveStartTime = game_getCurrentTime();
        mFramesCounted = 0;
        
        mRetryButton.setVisible( false );
        mRedetectButton.setVisible( false );
        
        setStatus( NULL, false );
        mCanStart = false;
        updateMenu();
        }
    else if( inTarget == &mRedetectButton ) {
        SettingsManager::setSetting( "targetFrameRate", -1 );
        SettingsManager::setSetting( "countingOnVsync", -1 );
        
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
    else if( inTarget == &mDisableCustomServerButton ) {
        SettingsManager::setSetting( "useCustomServer", 0 );
        showDisableCustomServerButton( false );
        processLogin( true, "done" );
        }
    else if( inTarget == &mNextImageButton) {
        YummyLife::Gallery::loadNextGalleryImage();
        } 
    else if( inTarget == &mPrevImageButton) {
        YummyLife::Gallery::loadPreviousGalleryImage();
        }
    else if( inTarget == &mUpdateYummyLifeButton) {
        // release notes, then the browser or an in-place update
        setSignal( "yumUpdate" );
        }
    else if( inTarget == &mChangeAccountButton ) {
        setChangeAccountWindow( true );
        }
    else if( inTarget == &mShareAccountButton ) {

        std::string email = fieldText( mEmailField );
        std::string key = fieldText( mKeyField );
        if(email.empty() || key.empty()) {
            printf("Cannot share an account untill an email and key is loaded");
            displayTipMessage("Load an account before sharing.", "red", 4000);
            return;
        }

        const char *leaderboardNameRaw = getLeaderboardName();
        if(leaderboardNameRaw == NULL || leaderboardNameRaw[0] == '\0') {
            printf("Cannot share an account unless there is a leaderboard name available.");
            displayTipMessage("No leaderboard name - try logging in first.", "red", 4000);
            return;
        }
        std::string leaderboardName = leaderboardNameRaw;

        int accountIndex;
        bool createAccountSuccess = YummyLife::AccountManager::createSharedAccount(email.c_str(), key.c_str(), leaderboardName.c_str(), accountIndex);

        if(!createAccountSuccess) {
            printf("Failed to create shared account. Please check your network connection and that your account details are correct.\n");
            displayTipMessage("Failed to create shared account. Check connection & details.", "red", 5000);
            return;
        }

        YummyLife::AccountManager::Account &newAccount = YummyLife::AccountManager::accounts[accountIndex];
        printf("Created new shared account, Email: %s, LeaderboardName: %s\n", newAccount.email.c_str(), newAccount.leaderboardName.c_str());
        displayTipMessage("Shared account created! Copy the token to share.", "green", 5000);

        // Open edit window for the new account so they can set a note, and copy the access token to share with friends
        selectAccountAtIndex(accountIndex);
        setEditAccountWindow(true, accountIndex);
    }
    else if (inTarget == &mAcntCloseButton) {
        setEditAccountWindow(false, -1);
        setChangeAccountWindow(false);
        inSaveAccountProcess = false;
        }
    else if( inTarget == &mAcntCancelButton ) {
        setEditAccountWindow(false, -1);
        setChangeAccountWindow(true);
        inSaveAccountProcess = false;
        }
    else if(inTarget == &mAcntPasteButton) {
        char *clipboardText = getClipboardText();
        if(mAcntEmailField.isFocused()) mAcntEmailField.setText( clipboardText );
        else if(mAcntKeyField.isFocused()) mAcntKeyField.setText( clipboardText );
        else if(mAcntNotesField.isFocused()) mAcntNotesField.setText( clipboardText );
        delete [] clipboardText;
        }
    else if(inTarget == &mAccessTokenCopyButton) {
        std::string tokenToCopy = fieldText( mAcntKeyField );
        setClipboardText("");
        if(!tokenToCopy.empty()) {
            setClipboardText(tokenToCopy.c_str());
            printf("Access token copied to clipboard.\n");
            displayTipMessage("Access token copied to clipboard.", "green", 3000);
        }
    }
    else if(inTarget == &mDeleteSharedAccountButton) {
        deleteOwnedSharedAccount();
    }
    else if(inTarget == &mAcntNextButton) {
        onAccountDeleteCancelled();
        if(hoveredAccountIndex != -1) {
            if(hoveredAccountIndex < (int)YummyLife::AccountManager::accounts.size() - 1) {
                hoveredAccountIndex++;
                }
            }
        }
    else if(inTarget == &mAcntPrevButton) {
        onAccountDeleteCancelled();
        if(hoveredAccountIndex != -1) {
            if(hoveredAccountIndex > 0) {
                hoveredAccountIndex--;
                }
            }
        }
    else if(inTarget == &mAcntSelectButton) {
        if(hoveredAccountIndex != -1) {
            selectAccountAtIndex(hoveredAccountIndex);
            setChangeAccountWindow(false);
            }
        }
    else if(inTarget == &mAcntEditButton) {
        if(hoveredAccountIndex != -1) {
            setEditAccountWindow(true, hoveredAccountIndex);
            }
        }
    else if(inTarget == &mAcntNewButton) {
        hoveredAccountIndex = -1; // Not hovering any existing account, new account
        setEditAccountWindow(true, hoveredAccountIndex);
    }
    else if( inTarget == &mAcntDeleteButton ) {
        if(hoveredAccountIndex != -1) {
            onAccountDeleteStarted();
            }
        }
    else if( inTarget == &mAcntDeleteConfirmButton ) {
        if(hoveredAccountIndex != -1) {
            YummyLife::AccountManager::Account acc;
            int r = YummyLife::AccountManager::findAccountByIndex(hoveredAccountIndex, &acc);
            if(r == -1) {
                printf("Error finding account at index %d for deletion.\n", hoveredAccountIndex);
                displayTipMessage("Error: account not found.", "red", 4000);
                onAccountDeleteCancelled();
                return;
            }
            // If it's a shared account that we own, we need to delete it from the server as well, otherwise just delete locally
            if(acc.type == acc.SHARED && acc.isOwner) {
                deleteOwnedSharedAccount();
            } else {
                onAccountDeleteConfirmed();
            }
        }
    }
    else if( inTarget == &mAcntConfirmButton ) {
        const std::string email = fieldText( mAcntEmailField );
        const std::string key = fieldText( mAcntKeyField );
        const std::string notes = fieldText( mAcntNotesField );
        // New account
        if(hoveredAccountIndex == -1) {

            // Check if we are creating a local or shared account based on key/token field
            bool isLocal = key.size() != 36;

            if(isLocal && (email.empty() || key.empty())) {
                printf("Local accounts must have both email and key provided.\n");
                displayTipMessage("Email and key are both required.", "red", 4000);
                return;
            }
            if(isLocal) {
                int newIndex = YummyLife::AccountManager::addAccountLocal(
                    email.c_str(),
                    key.c_str(),
                    notes.c_str()
                );
                if(newIndex == -1) {
                    printf("Failed to add new local account.\n");
                    displayTipMessage("Failed to add account.", "red", 4000);
                    setEditAccountWindow(true, -1);
                    return;
                }

                printf("Adding new local account at index %d\n", newIndex);
                mAcntConfirmButton.setVisible(false);
                accountSaveStartTime = game_getCurrentTime();
                inSaveAccountProcess = true;
                editAccountIndex = newIndex;
                selectAccountAtIndex(newIndex);
                // Account is saved after we get the leaderboard name or timeout in step()
            } else { // Shared account

                std::string account_email;
                std::string account_leaderboard_name;
                int account_usesleft;
                double expires_at;
                printf("Fetching shared account details from OHOLCurse\n");
                const char* token = YummyLife::AccountManager::standerdizeToken(key.c_str());
                bool fetchResult = YummyLife::AccountManager::fetchSharedAccountInfo(token, account_email, account_leaderboard_name, account_usesleft, expires_at);
                free( const_cast<char *>( token ) );
                if(!fetchResult) {
                    printf("Failed to fetch shared account info. Please check the access token and your network connection.\n");
                    displayTipMessage("Invalid token or no connection.", "red", 5000);
                    return;
                }
                printf("Fetched shared account info: email=%s, leaderboardName=%s, usesLeft=%d, expiresAt=%.0f\n", account_email.c_str(), account_leaderboard_name.c_str(), account_usesleft, expires_at);

                // Accounts added this way CANNOT have owner tokens added
                int newIndex = YummyLife::AccountManager::addAccountShared(
                    key.c_str(),
                    notes.c_str(),
                    account_leaderboard_name.c_str()
                );

                if(newIndex == -1) {
                    printf("Failed to add new shared account.\n");
                    displayTipMessage("Failed to add shared account.", "red", 4000);
                    setEditAccountWindow(true, -1);
                    return;
                }

                printf("Adding new shared account at index %d\n", newIndex);
                mAcntConfirmButton.setVisible(false);
                selectAccountAtIndex(newIndex);
                setEditAccountWindow(false, newIndex);
                setChangeAccountWindow(true, newIndex);
                YummyLife::AccountManager::saveAccounts();
                displayTipMessage("Shared account added!", "green", 3000);
            }
        } else { // Save changes to existing account
            YummyLife::AccountManager::Account &acc = YummyLife::AccountManager::accounts[hoveredAccountIndex];
            if(acc.type == acc.LOCAL) {
                acc.email = email;
                acc.key = key;
                acc.notes = notes;

                mAcntConfirmButton.setVisible(false);

                printf("Saving changes to local account index %d\n", hoveredAccountIndex);
                selectAccountAtIndex(hoveredAccountIndex);
                accountSaveStartTime = game_getCurrentTime();
                inSaveAccountProcess = true;
                editAccountIndex = hoveredAccountIndex;
                // Account is saved after we get the leaderboard name or timeout in step()
            } else if(acc.type == acc.SHARED) {
                if(key.empty()) {
                    printf("Shared accounts must have an access token.\n");
                    displayTipMessage("An access token is required.", "red", 4000);
                    return;
                }

                std::string account_email;
                std::string account_leaderboard_name;
                int account_usesleft;
                double expires_at;
                printf("Fetching shared account details from OHOLCurse\n");
                const char* token = YummyLife::AccountManager::standerdizeToken(key.c_str());
                bool fetchResult = YummyLife::AccountManager::fetchSharedAccountInfo(token, account_email, account_leaderboard_name, account_usesleft, expires_at);
                free( const_cast<char *>( token ) );
                if(!fetchResult) {
                    printf("Failed to fetch shared account info. Please check the access token and your network connection.\n");
                    displayTipMessage("Invalid token or no connection.", "red", 5000);
                    return;
                }
                printf("Fetched shared account info: email=%s, leaderboardName=%s, usesLeft=%d, expiresAt=%.0f\n", account_email.c_str(), account_leaderboard_name.c_str(), account_usesleft, expires_at);

                acc.account_access_token = key;
                acc.notes = notes;

                selectAccountAtIndex(hoveredAccountIndex);
                setEditAccountWindow(false, hoveredAccountIndex);
                setChangeAccountWindow(true);
                YummyLife::AccountManager::saveAccounts();
                displayTipMessage("Shared account updated!", "green", 3000);
                YummyLife::AccountManager::saveAccounts();
            }
        }
    }
}

// YummyLife: 2HOL's server reads a spawn target from the end of the LOGIN
// email: "email|SEED" hashes to a spawn spot, "email:FAMILY" only lets you be
// born to a fertile of that family (rejected if there is none).  It strips
// the suffix before checking the account.  Empty when not in 2HOL mode.
std::string getTholSpawnSuffix() {
    if( ! tholCompat ) return "";

    int mode = SettingsManager::getIntSetting( "tholSpawnMode", 0 );

    const char *settingName;
    char delim;

    if( mode == 1 ) {
        settingName = "tholTargetFamily";
        delim = ':';
    } else if( mode == 2 ) {
        settingName = "tholSpawnSeed";
        delim = '|';
    } else {
        return "";
    }

    char *value = SettingsManager::getStringSetting( settingName, "" );
    std::string suffix;
    if( strlen( value ) > 0 ) {
        suffix = delim;
        suffix += value;
    }
    delete [] value;

    return suffix;
}

// sets the mode button's label and tip for the saved mode
void ExistingAccountPage::updateTholSpawnMode() {
    int mode = SettingsManager::getIntSetting( "tholSpawnMode", 0 );
    if( mode < 0 || mode > 2 ) mode = 0;

    const char *label = "RANDOM";
    const char *tip = "SPAWN ANYWHERE - CLICK TO TARGET A FAMILY OR SEED";
    if( mode == 1 ) {
        label = "FAMILY";
        tip = "BE BORN INTO THIS FAMILY - FAILS IF IT HAS NO FERTILES";
    }
    else if( mode == 2 ) {
        label = "SEED";
        tip = "SPAWN CODE, CASE SENSITIVE - SAME CODE, SAME SPAWN SPOT";
    }
    mTholSpawnModeButton.setLabelText( label );
    mTholSpawnModeButton.setMouseOverTip( tip );
    mTholSpawnModeButton.setSize( 160, 48 );

    mTholSpawnMode = mode;
}

void ExistingAccountPage::saveTholSpawnFields() {
    char *family = mTholFamilyField.getText();
    char *trimmedFamily = trimWhitespace( family );
    SettingsManager::setSetting( "tholTargetFamily", trimmedFamily );
    delete [] family;
    delete [] trimmedFamily;

    char *seed = mTholSeedField.getText();
    SettingsManager::setSetting( "tholSpawnSeed", seed );
    delete [] seed;
}


void ExistingAccountPage::switchFields( bool inReverse ) {
    TextField *fields[] = { &mEmailField, &mKeyField, &mTholFamilyField,
                            &mTholSeedField, &mAcntEmailField, &mAcntKeyField,
                            &mAcntNotesField };
    const int count = sizeof fields / sizeof fields[0];
    int current = inReverse ? 0 : count - 1;
    for( int i=0; i<count; ++i ) {
        if( fields[i]->isFocused() ) current = i;
        }
    for( int i=0; i<count; ++i ) {
        current = ( current + ( inReverse ? count - 1 : 1 ) ) % count;
        if( fields[current]->isVisible() && fields[current]->isActive() ) {
            fields[current]->focus();
            updateFieldButtons();
            break;
            }
        }
    }


void ExistingAccountPage::keyDown( unsigned char inASCII ) {
    if( isAnySignalSet() ) return;
    if( inASCII == 9 ) {
        switchFields( isShiftKeyDown() );
        return;
        }
    if( inASCII != 10 && inASCII != 13 ) return;
    if( showChangeAccountWindow || showEditAccountWindow ) return;

    if( mEmailField.isFocused() ) {
        switchFields();
        }
    else if( mNextButton.isVisible() ) {
        actionPerformed( &mNextButton );
        }
    else if( mLoginButton.isVisible() ) {
        actionPerformed( &mLoginButton );
        }
    }


void ExistingAccountPage::specialKeyDown( int inKeyCode ) {
    if( inKeyCode == MG_KEY_DOWN || inKeyCode == MG_KEY_UP ) {
        switchFields( inKeyCode == MG_KEY_UP );
        }
    }


void ExistingAccountPage::deleteOwnedSharedAccount() {
    // Delete shared account from server, then delete locally
    if(hoveredAccountIndex == -1) {
        printf("No account selected to delete.\n");
        displayTipMessage("No account selected.", "red", 3000);
        return;
    }
    YummyLife::AccountManager::Account &acc = YummyLife::AccountManager::accounts[hoveredAccountIndex];
    if(acc.type != acc.SHARED) {
        printf("Selected account is not a shared account.\n");
        displayTipMessage("Not a shared account.", "red", 3000);
        return;
    }
    if(!acc.isOwner) {
        printf("Only the owner of a shared account can delete it.\n");
        displayTipMessage("Only the owner can delete a shared account.", "red", 4000);
        return;
    }

    bool deleteSuccess = YummyLife::AccountManager::editSharedAccount(acc.owner_access_token.c_str(), "delete");
    if(!deleteSuccess) {
        printf("Failed to delete shared account from server. Please check your network connection and try again.\n");
        displayTipMessage("Failed to delete from server. Check connection.", "red", 5000);
        return;
    }
    printf("Shared account deleted from server successfully. Deleting locally...\n");
    displayTipMessage("Shared account deleted.", "green", 3000);
    onAccountDeleteConfirmed();
}

// A shared account can supply a name even when the fitness server is off.
// Drop both the old display data and any outstanding requests for it.
static void resetAccountStats() {
    freeLifeTokens();
    initLifeTokens();
    freeFitnessScore();
    initFitnessScore();
    }


// YummyLife: Store email and key, and optionally save to settings
void ExistingAccountPage::updateLoginInfo( const char *inEmail, const char *inKey, bool saveToSettings ) {
    resetAccountStats();
    mEmailField.setText( inEmail );
    mKeyField.setText( inKey );
    YummyLife::AccountManager::loginSharedAccountIndex = -1;
    mPlayPane = inEmail[0] && inKey[0];

    if( userEmail != NULL ) delete [] userEmail;
    userEmail = stringDuplicate( inEmail );
        
    if( accountKey != NULL ) delete [] accountKey;
    accountKey = stringDuplicate( inKey );

    if( saveToSettings ) {
        SettingsManager::setSetting( "email", userEmail );
        SettingsManager::setSetting( "accountKey", accountKey );
    }
}

void ExistingAccountPage::selectAccountAtIndex(int index) {
    if(index < 0 || index >= (int)YummyLife::AccountManager::accounts.size()) return;
    YummyLife::AccountManager::Account acc = YummyLife::AccountManager::accounts[index];
    if(acc.type == acc.LOCAL && acc.email != "" && acc.key != "") {
        updateLoginInfo( acc.email.c_str(), acc.key.c_str(), true );
        printf("Switched to local account: %s\n", acc.leaderboardName.c_str());

        // Update leaderboard info
        triggerLifeTokenUpdate();
        triggerFitnessScoreUpdate();
    }
    if(acc.type == acc.SHARED && acc.account_access_token != "") {
        updateLoginInfo( "", "", false ); // Shared accounts don't have email/key, so clear those fields and DON'T save to settings
        forceSetLeaderboardName( acc.leaderboardName.c_str() ); // Set leaderboard name directly

        YummyLife::AccountManager::loginSharedAccountIndex = index;
        mPlayPane = true;
        printf("Switched to shared account\n");
    }
    selectedAccountIndex = index;
    hoveredAccountIndex = index;
}


void ExistingAccountPage::processLogin( char inStore, const char *inSignal ) {
    char *email = mEmailField.getText();
    char *key = mKeyField.getText();
    if( YummyLife::AccountManager::loginSharedAccountIndex == -1 &&
        ( !userEmail || !accountKey || strcmp( email, userEmail ) != 0 ||
          strcmp( key, accountKey ) != 0 ) ) {
        resetAccountStats();
        }

    delete [] userEmail;
    userEmail = email;
    delete [] accountKey;
    accountKey = key;

    saveTholSpawnFields();

    // Do not store in settings if logging in with a shared account, since those don't use email/key
    if( !gamePlayingBack && YummyLife::AccountManager::loginSharedAccountIndex == -1 ) {
        
        if( inStore ) {
            SettingsManager::setSetting( "email", userEmail );
            SettingsManager::setSetting( "accountKey", accountKey );
            }
        else {
            SettingsManager::setSetting( "email", "" );
            SettingsManager::setSetting( "accountKey", "" );
            }
        }
    
                
    setSignal( inSignal );
    }



void ExistingAccountPage::measureFPS() {
    if( mFPSMeasureDone ) return;
    if( !gameLoadingFinished() ) {
        // Don't measure frames while the banks are loading.
        mPageActiveStartTime = game_getCurrentTime();
        mFramesCounted = 0;
        return;
        }

    const double settleTime = 0.1;
    double elapsed = game_getCurrentTime() - mPageActiveStartTime - settleTime;
    if( elapsed > 0 ) ++mFramesCounted;
    if( elapsed <= 1 ) return;

    double fps = mFramesCounted / elapsed;
    int target = SettingsManager::getIntSetting( "targetFrameRate", -1 );
    mFPSMeasureDone = true;
    mCanStart = target > 0 && fabs( fps - target ) <= target * 0.1;
    if( mCanStart ) {
        triggerLifeTokenUpdate();
        triggerFitnessScoreUpdate();
        }
    else {
        char *message = autoSprintf( translate( "fpsErrorLogin" ), fps, target );
        setStatusDirect( message, true );
        delete [] message;
        mRetryButton.setVisible( true );
        mRedetectButton.setVisible( true );
        }
    updateMenu();
    }


// Account names, notes and Steam credentials can be much longer than a pane.
static void drawMenuText( const char *text, doublePair pos, double width,
                          TextAlignment alignment = alignCenter ) {
    double scale = mainFont->hetuwGetScaleFactor();
    double measured = mainFont->measureString( text );
    if( measured > width ) mainFont->hetuwSetScaleFactor( scale * width / measured );
    mainFont->drawString( text, pos, alignment );
    mainFont->hetuwSetScaleFactor( scale );
    }


static void drawStep( const char *label, double x, bool selected ) {
    if( selected ) setDrawColor( 1, 0.75, 0.2, 1 );
    else setDrawColor( 0.6, 0.6, 0.6, 1 );
    drawMenuText( label, { x, 212 }, 252 );
    drawRect( x - 126, 184, x + 126, selected ? 188 : 186 );
    }


void ExistingAccountPage::drawUnderComponents( doublePair inViewCenter,
                                               double inViewSize ) {
    measureFPS();

    if( !isStatusShowing() && !mTimedTipMessage && !mTip && !mLastTipFade ) {
        setDrawColor( 1, 0.92, 0.75, 1 );
        drawMenuText( getWindowTitle(), { 0, 300 }, 1152 );
        }

    setDrawColor( 0.32, 0.30, 0.26, 1 );
    drawRect( -1, -302, 1, 230 );

    if( !mRetryButton.isVisible() && !mDisableCustomServerButton.isVisible() ) {
        setDrawColor( 1, 0.75, 0.2, 1 );
        drawMenuText( translate( "menu" ), { 320, 212 }, 320 );
        drawRect( 60, 184, 580, 186 );
        }
    if( mNextImageButton.isVisible() ) {
        setDrawColor( 1, 1, 1, 1 );
        YummyLife::Gallery::drawGallery( { 320, 104 } );
        }

    // Keep requests advancing while the account list or editor covers the
    // left pane. Saving a local account waits for the leaderboard name.
    bool play = mLoginButton.isVisible();
    bool shared = YummyLife::AccountManager::loginSharedAccountIndex != -1;
    if( !play || !mShowLocalStats || tholCompat ) stepActiveRequest();
    if( !play || !mShowLocalStats ) getNumLifeTokens();

    if( showEditAccountWindow || showChangeAccountWindow ) {
        drawAccountWindow();
        return;
        }

    drawStep( translateWithDefault( "accountStep", "1  ACCOUNT" ), -454, !mPlayPane );
    drawStep( translateWithDefault( "playStep", "2  PLAY" ), -186, mPlayPane );

    setDrawColor( 1, 1, 1, 1 );
    if( !mPlayPane ) {
        if( shared ) {
            drawMenuText( translateWithDefault( "sharedAccount", "SHARED ACCOUNT" ),
                          { -320, 92 }, 520 );
            const char *name = getLeaderboardName();
            if( name ) drawMenuText( name, { -320, -12 }, 520 );
            }
        else if( mSteamAccount ) {
            std::string email = fieldText( mEmailField );
            std::string key = fieldText( mKeyField );
            size_t suffix = email.find( "@steamgames.com" );
            bool steamID = suffix != std::string::npos;
            if( steamID ) email.resize( suffix );
            if( mHideAccount ) {
                email.assign( std::min<size_t>( 13, email.size() ), steamID ? 'X' : 'x' );
                for( char &c : key ) if( c != '-' ) c = 'X';
                }
            drawMenuText( translate( steamID ? "steamID" : "email" ), { -320, 136 }, 520 );
            drawMenuText( email.c_str(), { -320, 92 }, 520 );
            drawMenuText( translate( "accountKey" ), { -320, 32 }, 520 );
            drawMenuText( key.c_str(), { -320, -12 }, 520 );
            }
        return;
        }

    if( mFriendsButton.isVisible() ) {
        drawMenuText( translateWithDefault( "playWithFriends", "PLAY WITH FRIENDS?" ),
                      { -320, 140 }, 520 );
        }
    if( tholCompat ) {
        drawMenuText( translateWithDefault( "whereToSpawn", "WHERE TO SPAWN?" ),
                      { -320, 0 }, 520 );
        if( mTholSpawnMode == 0 ) {
            drawMenuText( translateWithDefault( "randomSpawn", "ANY FAMILY" ),
                          { -232, -60 }, 344 );
            }
        const char *hint = translateWithDefault( "changeSpawn", "CLICK RANDOM TO CHANGE" );
        if( mTholSpawnMode == 1 ) {
            hint = translateWithDefault( "familySpawn", "ENTER A FAMILY NAME" );
            }
        else if( mTholSpawnMode == 2 ) {
            hint = translateWithDefault( "seedSpawn", "ENTER A CASE-SENSITIVE SPAWN CODE" );
            }
        setDrawColor( 0.8, 0.8, 0.8, 1 );
        smallFont->drawString( hint, { -320, -148 }, alignCenter );
        }
    else if( play && ( shared || mShowLocalStats ) ) {
        const char *name = getLeaderboardName();
        if( name ) drawMenuText( name, { -320, 8 }, 520 );
        if( !shared ) drawFitnessScore( { -320, -30 } );
        }
    if( play && mShowLocalStats ) drawTokenMessage( { -300, -182 } );
    }


void ExistingAccountPage::drawAccountWindow() {
    // Draw the background before the components so each control draws once.
    setDrawColor( 0.13, 0.13, 0.17, 1 );
    drawRect( -604, -304, -36, 236 );
    setDrawColor( 1, 1, 1, 1 );
    if( showEditAccountWindow ) {
        if( inSaveAccountProcess ) {
            drawMenuText( translateWithDefault( "yummyLifeSavingAccountMessage",
                                                 "Leaderboard Name..." ),
                          { -320, -128 }, 520 );
            char *seconds = autoSprintf( "Timeout: %.1f/%.0fs",
                game_getCurrentTime() - accountSaveStartTime, SAVE_ACCOUNT_TIMEOUT_SECONDS );
            drawMenuText( seconds, { -320, -168 }, 520 );
            delete [] seconds;
            }
        return;
        }

    const int total = YummyLife::AccountManager::accounts.size();
    if( total == 0 ) {
        drawMenuText( translateWithDefault( "emptyAccountList", "NO SAVED ACCOUNTS" ),
                      { -320, -16 }, 520 );
        return;
        }
    const int visible = std::min( 6, total );
    int start = std::max( 0, std::min( total - visible, hoveredAccountIndex - visible / 2 ) );
    for( int i=0; i<visible; ++i ) {
        int index = start + i;
        const auto &account = YummyLife::AccountManager::accounts[index];
        double y = 112 - i * 72;

        if( index == hoveredAccountIndex ) {
            setDrawColor( 1, 0.75, 0.2, 0.25 );
            drawRect( -592, y - 46, -48, y + 20 );
            }
        setDrawColor( 1, 1, 1, 1 );
        if( index == hoveredAccountIndex ) setDrawColor( 1, 0.8, 0.3, 1 );
        if( index == selectedAccountIndex ) {
            setDrawColor( 0.5, 1, 0.5, 1 );
            mainFont->drawString( "*", { -80, y }, alignCenter );
            }
        drawMenuText( account.leaderboardName.empty() ? "N/A" : account.leaderboardName.c_str(),
                      { -580, y }, 400, alignLeft );
        drawMenuText( account.notes.empty() ? "-----" : account.notes.c_str(),
                      { -580, y - 30 }, 400, alignLeft );
        if( account.type == account.SHARED ) {
            if( account.isOwner ) setDrawColor( 1, 0.8, 0, 1 );
            else setDrawColor( 0, 0.8, 1, 1 );
            mainFont->drawString( account.isOwner ? "[O]" : "[S]", { -128, y }, alignCenter );
            }
        }
    setDrawColor( 1, 1, 1, 1 );
    if( start > 0 ) mainFont->drawString( "^", { -64, 132 }, alignCenter );
    if( start + visible < total ) mainFont->drawString( "v", { -64, -276 }, alignCenter );
    }
