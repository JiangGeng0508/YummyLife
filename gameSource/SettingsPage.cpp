#include "SettingsPage.h"
#include "touchControls.h"


#include "minorGems/game/game.h"
#include "minorGems/game/Font.h"

#include "minorGems/util/SettingsManager.h"
#include "minorGems/util/stringUtils.h"

#include "yummyLife.h"

#include "minorGems/game/drawUtils.h"
#include "minorGems/system/Time.h"

#include "musicPlayer.h"
#include "soundBank.h"
#include "objectBank.h"
#include "buttonStyle.h"

#include "hetuwmod.h"

#include "steamCredentials.h"
#include "ExistingAccountPage.h"

#include "minorGems/io/file/File.h"


extern Font *mainFont;
extern Font *smallFont;
extern char gameLoadingFinished();

extern ExistingAccountPage *existingAccountPage;

extern float musicLoudness;

extern int targetFramesPerSecond;

// YummyLife: game mode, decides which servers the drop-down lists
extern char isAHAP;
extern char tholCompat;



SettingsPage::SettingsPage()
        : mSection( displaySection ),
          mSectionButtons{
              { mainFont, -464, 192, translateWithDefault( "settingsDisplay", "DISPLAY" ) },
              { mainFont, -464, 108, translateWithDefault( "settingsSound", "SOUND" ) },
              { mainFont, -464, 24, translateWithDefault( "settingsControls", "CONTROLS" ) },
              { mainFont, -464, -60, translateWithDefault( "settingsServer", "SERVER" ) },
              { mainFont, -464, -144, translateWithDefault( "settingsAccount", "ACCOUNT" ) }
              },
          mBackButton( mainFont, -464, -272, translate( "backButton" ) ),
          mEditAccountButton( mainFont, 372, 124, translate( "editAccount" ) ),
          mRestartButton( mainFont, 464, -272, translate( "restartButton" ) ),
          mRedetectButton( mainFont, 470, 192, translate( "redetectButton" ) ),
          mDeleteCacheButton( mainFont, 160, -84,
                              translateWithDefault( "deleteCacheButton", "DELETE CACHE" ) ),
          mGenerateCredsButton( mainFont, 160, 124,
                                translateWithDefault( "yummyLifeGenerateCredsButton",
                                                      "GENERATE CREDS" ) ),
          mTouchHelpButton( mainFont, 160, -160,
                            translateWithDefault( "touchHelpButton", "TOUCH HELP" ) ),
          mVsyncBox( 156, 56, 4 ),
          mFullscreenBox( 156, -12, 4 ),
          mBorderlessBox( 156, -80, 4 ),
          mTargetFrameRateField( mainFont, 200, 124, 3, false, "",
                                 "0123456789", NULL ),
          mMusicLoudnessSlider( mainFont, 188, 84, 4, 280, 30,
                                0.0, 1.0, translate( "musicLoudness" ) ),
          mSoundEffectsLoudnessSlider( mainFont, 188, -12, 4, 280, 30,
                                       0.0, 1.0, translate( "soundLoudness" ) ),
          mUseCustomServerBox( 156, 104, 4 ),
          mCustomServerAddressField( mainFont, 264, 12, 14, false,
                                     translate( "address" ), NULL, " " ),
          mCustomServerPortField( mainFont, 20, -80, 5, false,
                                  translate( "port" ), "0123456789", NULL ),
          mCopyButton( mainFont, 328, -80, translate( "copy" ) ),
          mPasteButton( mainFont, 504, -80, translate( "paste" ) ),
          mCursorScaleSlider( mainFont, 60, -48, 4, 300, 30,
                              1.0, 10.0, translate( "scale" ) ),
          mFilterSpritesBox( 156, -148, 4 ) {

    // Timed messages span both panes. Keep them below the divider and buttons.
    setCustomTipHeight( -330 );
    for( auto &button : mSectionButtons ) {
        button.setSize( 232, 60 );
        addComponent( &button );
        button.addActionListener( this );
        }

    for( auto *button : { &mBackButton, &mEditAccountButton, &mRestartButton,
                          &mRedetectButton, &mGenerateCredsButton, &mDeleteCacheButton,
                          &mTouchHelpButton, &mCopyButton, &mPasteButton } ) {
        setButtonStyle( button );
        addComponent( button );
        button->addActionListener( this );
        }
    mBackButton.setSize( 232, 60 );
    mRestartButton.setSize( 232, 60 );
    mRedetectButton.setSize( 220, 52 );
    mCopyButton.setSize( 152, 52 );
    mPasteButton.setSize( 152, 52 );
    mEditAccountButton.setSize( 360, 60 );
    mGenerateCredsButton.setSize( 360, 60 );
    mDeleteCacheButton.setSize( 360, 60 );
    mTouchHelpButton.setSize( 280, 60 );

    for( auto *box : { &mVsyncBox, &mFullscreenBox, &mBorderlessBox,
                       &mFilterSpritesBox, &mUseCustomServerBox } ) {
        addComponent( box );
        box->addActionListener( this );
        }

    mTargetFrameRateField.setWidth( 120 );
    mTargetFrameRateField.setFireOnLoseFocus( true );
    mCustomServerAddressField.setWidth( 632 );
    mCustomServerPortField.setWidth( 144 );
    for( auto *field : { &mTargetFrameRateField, &mCustomServerAddressField,
                         &mCustomServerPortField } ) {
        addComponent( field );
        field->addActionListener( this );
        field->setFireOnAnyTextChange( true );
        }

    const char *choiceList[] = { translate( "system" ), translate( "drawn" ),
                                 translate( "both" ) };
    mCursorModeSet = new RadioButtonSet( mainFont, 156, 120, 3, choiceList, true, 4 );
    addComponent( mCursorModeSet );
    mCursorModeSet->addActionListener( this );

    mCursorScaleSlider.toggleField( false );
    for( auto *slider : { &mMusicLoudnessSlider, &mSoundEffectsLoudnessSlider,
                          &mCursorScaleSlider } ) {
        addComponent( slider );
        slider->addActionListener( this );
        slider->setFillColor( Color( 1, 0.75, 0.2, 1 ) );
        }

    mBackButton.setMouseOverTip(
        translateWithDefault( "settingsBackTip", "SAVE SERVER SETTINGS AND GO BACK" ) );
    mRestartButton.setMouseOverTip(
        translateWithDefault( "restartSettingsTip", "RESTART TO APPLY DISPLAY SETTINGS" ) );
    mRedetectButton.setMouseOverTip(
        translateWithDefault( "redetectTip", "RESTART AND MEASURE THE FRAME RATE AGAIN" ) );
    mDeleteCacheButton.setMouseOverTip(
        translateWithDefault( "deleteCacheTip", "REBUILD GAME DATA CACHES ON NEXT START" ) );
    mGenerateCredsButton.setMouseOverTip(
        translateWithDefault( "yummyLifeGenerateCredsTip",
                              "REPLACE LOGIN DETAILS WITH YOUR STEAM ACCOUNT" ), true );
    mUseCustomServerBox.setMouseOverTip(
        translateWithDefault( "useCustomServerTip", "ENTER A SERVER ADDRESS AND PORT" ) );
    mUseCustomServerBox.setMouseOverTipB(
        translateWithDefault( "disableCustomServerTip", "RETURN TO AUTOMATIC SERVER SELECTION" ) );
    mVsyncBox.setMouseOverTip(
        translateWithDefault( "vsyncOnTip", "SYNC THE FRAME RATE TO YOUR DISPLAY" ) );
    mVsyncBox.setMouseOverTipB(
        translateWithDefault( "vsyncOffTip", "SET THE TARGET FRAME RATE MANUALLY" ) );
    mFullscreenBox.setMouseOverTip(
        translateWithDefault( "fullscreenOnTip", "SWITCH TO FULLSCREEN AFTER RESTART" ) );
    mFullscreenBox.setMouseOverTipB(
        translateWithDefault( "fullscreenOffTip", "SWITCH TO A WINDOW AFTER RESTART" ) );

    mBorderlessBox.setMouseOverTip(
        translateWithDefault( "borderlessOnTip", "USE A BORDERLESS FULLSCREEN WINDOW" ) );
    mBorderlessBox.setMouseOverTipB(
        translateWithDefault( "borderlessOffTip", "USE EXCLUSIVE FULLSCREEN" ) );
    mFilterSpritesBox.setMouseOverTip(
        translateWithDefault( "filterSpritesOnTip", "HIDE THE SPRITE IDS IN YOUR FILTER" ) );
    mFilterSpritesBox.setMouseOverTipB(
        translateWithDefault( "filterSpritesOffTip", "SHOW FILTERED SPRITES" ) );
    mCopyButton.setMouseOverTip(
        translateWithDefault( "copyServerTip", "COPY THE ADDRESS AND PORT" ) );
    mPasteButton.setMouseOverTip(
        translateWithDefault( "pasteServerTip", "PASTE AN ADDRESS WITH AN OPTIONAL PORT" ) );

    // The longest list (OHOL) fits between the heading and the restart row.
    mServerDropDown = new DropDownSet( mainFont, 160, 196, 0, NULL, 840 );
    mServerDropDown->setRowHeight( 34 );
    mServerDropDown->setDeferListDraw( true );
    mServerDropDown->setClosedLabel(
        translateWithDefault( "selectServerPreset", "SELECT PRESET" ) );
    addComponent( mServerDropDown );
    mServerDropDown->addActionListener( this );
    mNumServerChoices = 0;

    mOldFullscreenSetting = SettingsManager::getIntSetting( "fullscreen", 1 );
    mOldBorderlessSetting = SettingsManager::getIntSetting( "borderless", 0 );
    mFullscreenBox.setToggled( mOldFullscreenSetting );
    mBorderlessBox.setToggled( mOldBorderlessSetting );
    mVsyncBox.setToggled( getCountingOnVsync() );
    mTargetFrameRateField.setInt( targetFramesPerSecond );

    mTestSound = blankSoundUsage;
    mMusicStartTime = 0;
    }



SettingsPage::~SettingsPage() {
    clearSoundUsage( &mTestSound );

    delete mCursorModeSet;
    delete mServerDropDown;
    }



// YummyLife: server drop-down

static char equalsIgnoreCase( const char *inA, const char *inB ) {
    while( *inA != '\0' && *inB != '\0' ) {
        char a = *inA;
        char b = *inB;
        if( a >= 'A' && a <= 'Z' ) {
            a += 'a' - 'A';
            }
        if( b >= 'A' && b <= 'Z' ) {
            b += 'a' - 'A';
            }
        if( a != b ) {
            return false;
            }
        inA++;
        inB++;
        }
    return *inA == *inB;
    }



void SettingsPage::addServerHeader( const char *inName ) {
    if( mNumServerChoices >= kMaxServerChoices ) {
        return;
        }
    mServerChoiceName[ mNumServerChoices ] = inName;
    mServerChoiceIsHeader[ mNumServerChoices ] = true;
    mServerChoiceAddress[ mNumServerChoices ] = NULL;
    mServerChoicePort[ mNumServerChoices ] = 0;
    mNumServerChoices++;
    }



void SettingsPage::addServerChoice( const char *inAddress, int inPort ) {
    if( mNumServerChoices >= kMaxServerChoices ) {
        return;
        }
    // listed by its address
    mServerChoiceName[ mNumServerChoices ] = inAddress;
    mServerChoiceIsHeader[ mNumServerChoices ] = false;
    mServerChoiceAddress[ mNumServerChoices ] = inAddress;
    mServerChoicePort[ mNumServerChoices ] = inPort;
    mNumServerChoices++;
    }



void SettingsPage::buildServerDropDown() {
    mNumServerChoices = 0;

    const int port = 8005;

    addServerChoice( "localhost", port );

    if( tholCompat ) {
        // 2HOL: no public servers listed, just localhost
        }
    else if( isAHAP ) {
        addServerHeader( "Official AHAP" );
        addServerChoice( "ahap1.onehouronelife.com", port );
        addServerChoice( "ahap2.onehouronelife.com", port );
        }
    else {
        addServerHeader( "Official OHOL" );
        addServerChoice( "bigserver2.onehouronelife.com", port );
        addServerChoice( "friends.onehouronelife.com", port );
        addServerChoice( "oneday.onehouronelife.com", port );
        addServerChoice( "server1.onehouronelife.com", port );
        addServerChoice( "server2.onehouronelife.com", port );
        addServerChoice( "server7.onehouronelife.com", port );
        addServerChoice( "server12.onehouronelife.com", port );

        addServerHeader( "Non official OHOL" );
        addServerChoice( "vog.antinoid.com", port );
        addServerChoice( "openlifereborn.com", port );
        }

    mServerDropDown->setItems( mNumServerChoices, mServerChoiceName,
                               mServerChoiceIsHeader );
    }



void SettingsPage::syncServerDropDown() {
    // The saved address may already be localhost. Selecting that same preset
    // must still turn on custom servers when automatic selection was in use.
    if( !mUseCustomServerBox.getToggled() ) {
        mServerDropDown->setSelectedItem( -1 );
        return;
        }
    char *address = mCustomServerAddressField.getText();
    int port = mCustomServerPortField.getInt();

    int match = -1;

    for( int i=0; i<mNumServerChoices; i++ ) {
        if( mServerChoiceAddress[i] != NULL &&
            mServerChoicePort[i] == port &&
            equalsIgnoreCase( mServerChoiceAddress[i], address ) ) {
            match = i;
            break;
            }
        }
    delete [] address;

    mServerDropDown->setSelectedItem( match );
    }



void SettingsPage::updatePage() {
    for( int i=0; i<numSections; i++ ) {
        TextButton *button = &mSectionButtons[i];
        if( i == mSection ) setButtonStyle( button );
        else setDarkButtonStyle( button );
        }

    bool display = mSection == displaySection;
    mRedetectButton.setVisible( display );
    mTargetFrameRateField.setVisible( display && !mVsyncBox.getToggled() );
    mVsyncBox.setVisible( display );
    mFullscreenBox.setVisible( display );
    mBorderlessBox.setVisible( display && mFullscreenBox.getToggled() );
#ifdef MOBILE
    mFilterSpritesBox.setVisible( false );
#else
    mFilterSpritesBox.setVisible( display );
#endif

    mMusicLoudnessSlider.setVisible( mSection == soundSection );
    mSoundEffectsLoudnessSlider.setVisible( mSection == soundSection );

    bool controls = mSection == controlsSection;
    mCursorModeSet->setVisible( controls );
    mCursorScaleSlider.setVisible( controls && getCursorMode() > 0 );
    mTouchHelpButton.setVisible( controls && TouchControls::enabled );

    bool server = mSection == serverSection;
    bool custom = server && mUseCustomServerBox.getToggled();
    mServerDropDown->setVisible( server );
    mUseCustomServerBox.setVisible( server );
    mCustomServerAddressField.setVisible( custom );
    mCustomServerPortField.setVisible( custom );
    bool clipboard = custom && isClipboardSupported();
    mCopyButton.setVisible( clipboard );
    mPasteButton.setVisible( clipboard );

    bool account = mSection == accountSection;
    bool edit = account && SettingsManager::getIntSetting( "useSteamUpdate", 0 );
    mGenerateCredsButton.setVisible( account );
    mGenerateCredsButton.setPosition( edit ? -52 : 160, 124 );
    mEditAccountButton.setVisible( edit );
    mDeleteCacheButton.setVisible( account );
    if( account ) updateCacheButton();
    checkRestartButtonVisibility();
    }



void SettingsPage::updateCacheButton() {
    // The banks can finish loading while the account section is open.
    bool ready = gameLoadingFinished();
    if( mDeleteCacheButton.isActive() == ready ) return;
    mDeleteCacheButton.setActive( ready );
    if( ready ) setButtonStyle( &mDeleteCacheButton );
    else setDarkButtonStyle( &mDeleteCacheButton );
    }



void SettingsPage::checkRestartButtonVisibility() {
    // Changing sections hides the FPS field without discarding its setting.
    mRestartButton.setVisible(
        getCountingOnVsync() != mVsyncBox.getToggled() ||
        mOldFullscreenSetting != mFullscreenBox.getToggled() ||
        mOldBorderlessSetting != mBorderlessBox.getToggled() ||
        ( !mVsyncBox.getToggled() &&
          mTargetFrameRateField.getInt() != targetFramesPerSecond ) );
    }



void SettingsPage::pointerDown( float inX, float inY ) {
    // Mouse capture alone does not stop keystrokes going to a focused field.
    if( mServerDropDown->isOpen() ) {
        mCustomServerAddressField.unfocus();
        mCustomServerPortField.unfocus();
        }
    }



void SettingsPage::keyDown( unsigned char inASCII ) {
    if( inASCII == 9 && mCustomServerAddressField.isVisible() &&
        !mServerDropDown->isOpen() ) {
        if( mCustomServerAddressField.isFocused() ) {
            mCustomServerPortField.focus();
            }
        else {
            mCustomServerAddressField.focus();
            }
        }
    }



void SettingsPage::actionPerformed( GUIComponent *inTarget ) {
    for( int i=0; i<numSections; i++ ) {
        if( inTarget == &mSectionButtons[i] ) {
            if( i == mSection ) return;
            // Includes the text fields nested inside the volume sliders.
            TextField::unfocusAll();
            if( mSection == soundSection ) {
                setMusicLoudness( 0 );
                mMusicStartTime = 0;
                }
            mSection = static_cast<Section>( i );
            updatePage();
            return;
            }
        }

    if( inTarget == &mBackButton ) {
        SettingsManager::setSetting( "useCustomServer", (int)mUseCustomServerBox.getToggled() );
        char *address = mCustomServerAddressField.getText();
        
        SettingsManager::setSetting( "customServerAddress", address );
        delete [] address;
        
        SettingsManager::setSetting( "customServerPort",
                                     mCustomServerPortField.getInt() );
        
        setSignal( "back" );
        }
    else if( inTarget == &mEditAccountButton ) {
        
        setSignal( "editAccount" );
        }
    else if( inTarget == &mTargetFrameRateField ) {
        int newValue = mTargetFrameRateField.getInt();
        if( newValue <= 0 ) {
            if( mTargetFrameRateField.isFocused() ) return;
            // Don't leave an empty field or a partial edit as the saved rate.
            newValue = targetFramesPerSecond;
            mTargetFrameRateField.setInt( newValue );
            }
        else if( !mTargetFrameRateField.isFocused() ) {
            // A valid rate was saved while typing. Focus alone changes nothing.
            return;
            }
        SettingsManager::setSetting( "halfFrameRate", 0 );
        SettingsManager::setSetting( "targetFrameRate", newValue );
        checkRestartButtonVisibility();
        }
    else if( inTarget == &mVsyncBox ) {
        int newSetting = mVsyncBox.getToggled();
        SettingsManager::setSetting( "countingOnVsync", newSetting );
        if( newSetting ) {
            mTargetFrameRateField.unfocus();
            mTargetFrameRateField.setInt( targetFramesPerSecond );
            SettingsManager::setSetting( "halfFrameRate", 0 );
            SettingsManager::setSetting( "targetFrameRate", targetFramesPerSecond );
            }
        updatePage();
        }
    else if( inTarget == &mFullscreenBox ) {
        int newSetting = mFullscreenBox.getToggled();
        
        SettingsManager::setSetting( "fullscreen", newSetting );
        
        if( ! newSetting ) {
            // can't be borderless if not fullscreen
            SettingsManager::setSetting( "borderless", 0 );
            mBorderlessBox.setToggled( false );
            }
        updatePage();
        }
    else if( inTarget == &mBorderlessBox ) {
        int newSetting = mBorderlessBox.getToggled();
        
        SettingsManager::setSetting( "borderless", newSetting );
        
        checkRestartButtonVisibility();
        }
    else if( inTarget == &mRedetectButton || inTarget == &mRestartButton ) {
        // Finish the edit before requesting a new measurement, even if the
        // platform cannot relaunch and we have to show a restart message.
        mTargetFrameRateField.unfocus();
        if( inTarget == &mRedetectButton ) {
            SettingsManager::setSetting( "countingOnVsync", -1 );
            SettingsManager::setSetting( "targetFrameRate", -1 );
            }
        else if( mVsyncBox.getToggled() ) {
            // Restart is only visible for a changed display mode or rate.
            // Keep a manual rate, but re-measure when using vsync.
            SettingsManager::setSetting( "targetFrameRate", -1 );
            }

        if( !relaunchGame() ) {
            printf( "Relaunch failed\n" );
            }
        else {
            printf( "Relaunched... but did not exit?\n" );
            }
        setSignal( "relaunchFailed" );
        }
    else if( inTarget == &mDeleteCacheButton && ! gameLoadingFinished() ) {
        // the banks are still reading these files in the background
        }
    else if( inTarget == &mDeleteCacheButton ) {
        const char *cacheDirs[] = {
            "animations", "objects", "categories",
            "sounds", "sprites", "transitions"
        };
        int numDirs = 6;

        int numDeleted = 0;
        printf( "YummyLife: Deleting cache files...\n" );
        
        for( int d = 0; d < numDirs; d++ ) {
            File dir( NULL, cacheDirs[d] );

            int numFiles = 0;
            File **children = dir.getChildFiles( &numFiles );

            bool anyDeleted = false;

            if( children != NULL ) {
                for( int i = 0; i < numFiles; i++ ) {
                    char *name = children[i]->getFileName();

                    int nameLen = strlen( name );
                    int suffixLen = strlen( "cache.fcz" );

                    if( nameLen >= suffixLen &&
                        strcmp( name + nameLen - suffixLen, "cache.fcz" ) == 0 ) {

                        char *fullName = children[i]->getFullFileName();
                        printf( "Deleting cache file: %s\n", fullName );
                        delete [] fullName;
                        
                        children[i]->remove();
                        anyDeleted = true;
                        numDeleted++;
                    }
                    
                    delete [] name;
                    delete children[i];
                }
                delete [] children;
            }
            if( ! anyDeleted ) printf( "No cache files found in %s\n", cacheDirs[d] );
        }
        printf( "YummyLife: Deleted %d cache files\n", numDeleted );
    }
    else if( inTarget == &mGenerateCredsButton ) {
        // Asks Steam who this is and trades that for an account
        if( fetchSteamCredentials() ) {
            char *email = SettingsManager::getStringSetting( "email", "" );
            char *key = SettingsManager::getStringSetting( "accountKey", "" );

            // Steam saved the settings. Apply them to the login page too.
            existingAccountPage->updateLoginInfo( email, key );

            delete [] email;
            delete [] key;

            displayTipMessage( "New account details generated from Steam.", "green", 5000 );
            }
        else {
            displayTipMessage( "Could not reach Steam. See gameLog.txt.", "red", 5000 );
            }
        }
    else if( inTarget == &mSoundEffectsLoudnessSlider ) {
        setMusicLoudness( 0 );
        mMusicStartTime = 0;
        
        if( ! mSoundEffectsLoudnessSlider.isPointerDown() ) {
            
            setSoundEffectsLoudness( 
                mSoundEffectsLoudnessSlider.getValue() );
        
            if( mTestSound.numSubSounds > 0 ) {
                doublePair pos = { 0, 0 };
                
                playSound( mTestSound, pos );
                }
            }
        }    
    else if( inTarget == &mMusicLoudnessSlider ) {
        if( !mMusicLoudnessSlider.isPointerDown() ) {
            musicLoudness = mMusicLoudnessSlider.getValue();
            SettingsManager::setSetting( "musicLoudness", musicLoudness );
            }

        if( Time::getCurrentTime() - mMusicStartTime > 25 ) {
            instantStopMusic();
            restartMusic( 9.0, 1.0/60.0, true );
            mMusicStartTime = Time::getCurrentTime();
            }
        setMusicLoudness( mMusicLoudnessSlider.getValue(), true );
        }
    else if( inTarget == &mUseCustomServerBox ) {
        mCustomServerAddressField.unfocus();
        mCustomServerPortField.unfocus();
        syncServerDropDown();
        updatePage();
        }
    else if( inTarget == mServerDropDown ) {
        int choice = mServerDropDown->getSelectedItem();

        if( choice >= 0 && choice < mNumServerChoices &&
            mServerChoiceAddress[ choice ] != NULL ) {

            mCustomServerAddressField.setText(
                mServerChoiceAddress[ choice ] );
            mCustomServerPortField.setInt( mServerChoicePort[ choice ] );

            // picking a server means we want to use it
            mUseCustomServerBox.setToggled( true );
            updatePage();
            }
        }
    else if( inTarget == &mCustomServerAddressField ||
             inTarget == &mCustomServerPortField ) {
        syncServerDropDown();
        }
    else if( inTarget == &mCopyButton ) {
        char *address = mCustomServerAddressField.getText();
        
        char *fullAddress = autoSprintf( "%s:%d", address,
                                         mCustomServerPortField.getInt() );
        delete [] address;
        
        setClipboardText( fullAddress );
        
        delete [] fullAddress;
        }
    else if( inTarget == &mPasteButton ) {
        char *text = getClipboardText();

        char *trimmed = trimWhitespace( text );
        
        delete [] text;
        

        char setWithPort = false;
        
        if( strstr( trimmed, ":" ) != NULL ) {
            char addressBuff[100];
            int port = 0;
            
            int numRead = sscanf( trimmed, "%99[^:]:%d", addressBuff, &port );
            
            if( numRead == 2 ) {
                setWithPort = true;
                
                char *trimmedAddr = trimWhitespace( addressBuff );
                
                // terminate at first space, if any
                char *spacePos = strstr( trimmedAddr, " " );
                if( spacePos != NULL ) {
                    spacePos[0] = '\0';
                    }

                mCustomServerAddressField.setText( trimmedAddr );

                delete [] trimmedAddr;
                
                mCustomServerPortField.setInt( port );
                }
            }
        
        if( ! setWithPort ) {
            // treat the whole thing as an address
            
            // terminate at first space, if any
            char *spacePos = strstr( trimmed, " " );
            
            if( spacePos != NULL ) {
                spacePos[0] = '\0';
                }
            mCustomServerAddressField.setText( trimmed );
            }
        delete [] trimmed;

        syncServerDropDown();
        }
    else if( inTarget == mCursorModeSet ) {
        setCursorMode( mCursorModeSet->getSelectedItem() );
        
        mCursorScaleSlider.setValue( getEmulatedCursorScale() );
        updatePage();
        }
    else if( inTarget == &mCursorScaleSlider ) {
        setEmulatedCursorScale( mCursorScaleSlider.getValue() );
        }
    else if( inTarget == &mFilterSpritesBox ) {
        HetuwMod::filterSprites = mFilterSpritesBox.getToggled();
        }
    else if( inTarget == &mTouchHelpButton ) {
        setSignal( "touchHelp" );
        }
    }




static void drawSettingLabel( const char *inText, double inY ) {
    mainFont->drawString( inText, { 120, inY - 2 }, alignRight );
    }



void SettingsPage::draw( doublePair inViewCenter, double inViewSize ) {
    const char *title = NULL;
    switch( mSection ) {
        case displaySection:
            title = translateWithDefault( "displayTitle", "DISPLAY AND FRAME RATE" );
            break;
        case soundSection:
            title = translateWithDefault( "soundTitle", "SOUND VOLUME" );
            break;
        case controlsSection:
            title = translateWithDefault( "controlsTitle", "POINTER CONTROLS" );
            break;
        case serverSection:
            if( tholCompat ) title = translateWithDefault( "tholServerTitle", "2HOL SERVERS" );
            else if( isAHAP ) title = translateWithDefault( "ahapServerTitle", "AHAP SERVERS" );
            else title = translateWithDefault( "oholServerTitle", "OHOL SERVERS" );
            break;
        case accountSection:
            title = translateWithDefault( "accountTitle", "ACCOUNT AND CACHE" );
            break;
        case numSections:
            return;
        }

    setDrawColor( 0.32, 0.30, 0.26, 1 );
    drawRect( -305, -302, -303, 302 );
    setDrawColor( 1, 0.92, 0.75, 1 );
    mainFont->drawString( translate( "settingsButton" ), { -464, 280 }, alignCenter );
    setDrawColor( 1, 0.75, 0.2, 1 );
    mainFont->drawString( title, { 160, 280 }, alignCenter );
    drawRect( -260, 248, 580, 250 );

    if( mRestartButton.isVisible() ) {
        smallFont->drawString(
            translateWithDefault( "restartSettingsNote", "RESTART TO APPLY DISPLAY CHANGES" ),
            { 316, -272 }, alignRight );
        }

    setDrawColor( 1, 1, 1, 1 );
    if( mSection == displaySection ) {
        drawSettingLabel( translate( "currentFPS" ), 192 );
        char *fps = autoSprintf( "%.2f", getRecentFrameRate() );
        mainFont->drawString( fps, { 140, 190 }, alignLeft );
        delete [] fps;

        drawSettingLabel( translate( "targetFPS" ), mTargetFrameRateField.getPosition().y );
        if( mVsyncBox.getToggled() ) {
            char *target = autoSprintf( "%d", targetFramesPerSecond );
            mainFont->drawString( target, { 140, 122 }, alignLeft );
            delete [] target;
            }
        drawSettingLabel( translate( "vsyncOn" ), mVsyncBox.getPosition().y );
        drawSettingLabel( translate( "fullscreen" ), mFullscreenBox.getPosition().y );
        if( mBorderlessBox.isVisible() ) {
            drawSettingLabel( translate( "borderless" ), mBorderlessBox.getPosition().y );
            }
        if( mFilterSpritesBox.isVisible() ) {
            drawSettingLabel( translateWithDefault( "filterSprites", "FILTER SPRITE IDS" ),
                              mFilterSpritesBox.getPosition().y );
            }
        }
    else if( mSection == controlsSection ) {
        drawSettingLabel( translate( "cursor" ), mCursorModeSet->getPosition().y );
        if( mCursorScaleSlider.isVisible() ) {
            double y = mCursorScaleSlider.getPosition().y;
            drawSettingLabel( translate( "scale" ), y );
            char *scale = autoSprintf( "%.1fx", mCursorScaleSlider.getValue() );
            mainFont->drawString( scale, { 464, y - 2 }, alignLeft );
            delete [] scale;
            }
        }
    else if( mSection == serverSection ) {
        drawSettingLabel( translate( "useCustomServer" ), mUseCustomServerBox.getPosition().y );
        setDrawColor( 0.8, 0.8, 0.8, 1 );
        if( mUseCustomServerBox.getToggled() ) {
            smallFont->drawString(
                translateWithDefault( "saveServerNote", "BACK SAVES YOUR SERVER SETTINGS" ),
                { 160, -152 }, alignCenter );
            }
        else {
            smallFont->drawString(
                translateWithDefault( "automaticServerNote", "SERVER SELECTION IS AUTOMATIC" ),
                { 160, 12 }, alignCenter );
            }
        // Draw the list above the labels as well as the input fields.
        mServerDropDown->drawOpenList();
        }
    else if( mSection == accountSection ) {
        setDrawColor( 0.32, 0.30, 0.26, 1 );
        drawRect( -260, 0, 580, 2 );
        setDrawColor( 0.8, 0.8, 0.8, 1 );
        smallFont->drawString(
            translateWithDefault( "steamReplaceNote",
                                  "GENERATING STEAM CREDENTIALS REPLACES YOUR SAVED LOGIN" ),
            { 160, 56 }, alignCenter );
        smallFont->drawString(
            mDeleteCacheButton.isActive() ?
                translateWithDefault( "deleteCacheTip", "REBUILD GAME DATA CACHES ON NEXT START" ) :
                translateWithDefault( "cacheLoadingNote", "AVAILABLE AFTER GAME DATA LOADS" ),
            { 160, -152 }, alignCenter );
        }
    }



void SettingsPage::step() {
    if( mTestSound.numSubSounds > 0 ) {
        markSoundUsageLive( mTestSound );
        }
    stepMusicPlayer();
    if( mDeleteCacheButton.isVisible() ) updateCacheButton();
    }





void SettingsPage::makeActive( char inFresh ) {
    // back from the touch help, its signal would send us straight there again
    clearSignal();

    if( inFresh ) {        
        setSoundLoudness( 1.0 );
        resumePlayingSoundSprites();

        int mode = getCursorMode();
        
        mCursorModeSet->setSelectedItem( mode );
        mCursorScaleSlider.setValue( getEmulatedCursorScale() );


        int useCustomServer = 
            SettingsManager::getIntSetting( "useCustomServer", 0 );
        
        mUseCustomServerBox.setToggled( useCustomServer );


        mFilterSpritesBox.setToggled( HetuwMod::filterSprites );
        

        char *address = 
            SettingsManager::getStringSetting( "customServerAddress",
                                               "localhost" );
        
        int port = SettingsManager::getIntSetting( "customServerPort", 8005 );
        
        mCustomServerAddressField.setText( address );
        mCustomServerPortField.setInt( port );
        
        delete [] address;

        // game mode may have changed what servers we list
        buildServerDropDown();
        syncServerDropDown();
        


        mMusicLoudnessSlider.setValue( musicLoudness );
        mSoundEffectsLoudnessSlider.setValue( getSoundEffectsLoudness() );
        setMusicLoudness( 0 );
        mMusicStartTime = 0;
        
        int tryCount = 0;
        
        // no test sound if the objects are still loading in the background
        while( mTestSound.numSubSounds == 0 && tryCount < 10 &&
               gameLoadingFinished() ) {

            int oID = getRandomPersonObject();

            if( oID > 0 ) {
                ObjectRecord *r = getObject( oID );
                if( r->usingSound.numSubSounds >= 1 ) {
                    mTestSound = copyUsage( r->usingSound );
                    // constrain to only first subsound                    
                    mTestSound.numSubSounds = 1;
                    // play it at full volume
                    mTestSound.volumes[0] = 1.0;
                    }
                }
            tryCount ++;
            }
        
        }
    updatePage();
    }



void SettingsPage::makeNotActive() {
    mServerDropDown->close();
    TextField::unfocusAll();
    setMusicLoudness( 0 );
    mMusicStartTime = 0;
    }



void SettingsPage::setSignal( const char *inSignal ) {
    // game.cpp changes the current page directly upon receiving a signal.
    makeNotActive();
    GamePage::setSignal( inSignal );
    }
