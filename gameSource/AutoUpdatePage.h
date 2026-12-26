#ifndef AUTO_UPDATE_PAGE_INCLUDED
#define AUTO_UPDATE_PAGE_INCLUDED

#include "GamePage.h"
#include "message.h"


class AutoUpdatePage : public GamePage {
        
    public:
        
        AutoUpdatePage();
        

        void draw( doublePair inViewCenter, double inViewSize ) override;
        void step() override;
        

        // defaults to false
        void setUseAHAPMessaging( char inAHAP );
        
        // defaults to true
        // set to false to disable re-launch
        void setAutoRelaunch( char inRelaunch );
        
        
    protected:
        
        char mUseAHAPMessaging;
        char mAutoRelaunch;
        MenuMessage mLabel;
        
    };

#endif

