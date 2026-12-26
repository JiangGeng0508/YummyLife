#include "buttonStyle.h"


static void setMenuBorder( Button *inButton ) {
    inButton->setBracketCoverLength( -1 );
    inButton->setHoverBorderColor( 1, 1, 1, 1 );
    inButton->setDragOverBorderColor( 1, 1, 1, 1 );
    inButton->setContentsShift( { 0, -2 } );
    }


void setButtonStyle( Button *inButton ) {
    setMenuBorder( inButton );
    inButton->setNoHoverColor( 0, 0, 0, 1 );
    inButton->setHoverColor( 0, 0, 0, 1 );
    inButton->setDragOverColor( 0, 0, 0, 1 );
    inButton->setFillColor( 1, 0.75, 0.2, 1 );
    inButton->setDragOverFillColor( 0.8, 0.6, 0.15, 1 );
    }


void setDarkButtonStyle( Button *inButton ) {
    setMenuBorder( inButton );
    inButton->setNoHoverColor( 0.75, 0.75, 0.75, 1 );
    inButton->setHoverColor( 1, 1, 1, 1 );
    inButton->setDragOverColor( 1, 1, 1, 1 );
    inButton->setFillColor( 0, 0, 0, 1 );
    inButton->setDragOverFillColor( 0.15, 0.15, 0.15, 1 );
    }

