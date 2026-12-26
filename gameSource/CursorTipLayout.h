#ifndef CURSOR_TIP_LAYOUT_INCLUDED
#define CURSOR_TIP_LAYOUT_INCLUDED

#include "PageComponent.h"

#include <algorithm>
#include <string>
#include <vector>


// All coordinates are in menu units, with positive y pointing up.
struct CursorTipLayout {
    std::vector<std::string> lines;
    double left, top, width, height;
    double scale, lineHeight;
    static constexpr double paddingX = 10;
    static constexpr double paddingY = 5;

    template<class Measure>
    CursorTipLayout( const CursorTip &tip,
                     doublePair center, double viewWidth, double viewHeight,
                     double fontHeight, Measure measure ) {
        const double margin = 8;
        const double gap = 6;
        double xMin = center.x - viewWidth / 2 + margin;
        double xMax = center.x + viewWidth / 2 - margin;
        double yMin = center.y - viewHeight / 2 + margin;
        double yMax = center.y + viewHeight / 2 - margin;
        const double maxWidth = std::min( 480.0, viewWidth - 2 * (margin + paddingX) );
        std::string text( tip.text );
        std::string line;
        size_t start = 0;
        while( start < text.size() ) {
            // Preserve explicit message breaks, then wrap at word boundaries.
            size_t end = text.find( "##", start );
            std::string part = text.substr( start, end - start );
            if( part == "~~" ) part.clear();
            size_t word = 0;
            while( word < part.size() ) {
                size_t space = part.find( ' ', word );
                std::string next = part.substr( word, space - word );
                std::string joined = line.empty() ? next : line + " " + next;
                if( !line.empty() && measure( joined ) > maxWidth ) {
                    lines.push_back( line );
                    line = next;
                    }
                else {
                    line = joined;
                    }
                if( space == std::string::npos ) break;
                word = space + 1;
                }
            lines.push_back( line );
            line.clear();
            if( end == std::string::npos ) break;
            start = end + 2;
            }

        // A long unbroken label or an unusually tall translation still fits.
        double widest = 0;
        for( const auto &s : lines ) widest = std::max( widest, measure( s ) );
        scale = widest > maxWidth ? maxWidth / widest : 1;
        lineHeight = fontHeight + 4;
        double maxHeight = std::max( tip.bottom - yMin, yMax - tip.top )
                           - gap - 2 * paddingY;
        if( lineHeight * lines.size() * scale > maxHeight ) {
            scale = maxHeight / ( lineHeight * lines.size() );
            }
        lineHeight *= scale;
        width = widest * scale + 2 * paddingX;
        height = lineHeight * lines.size() + 2 * paddingY;

        left = tip.x + 16;
        top = tip.bottom - gap;
        if( left + width > xMax ) left = tip.x - 16 - width;
        double above = tip.top + gap + height;
        if( top - height < yMin || ( tip.preferAbove && above <= yMax ) ) {
            top = above;
            }
        left = std::max( xMin, std::min( left, xMax - width ) );
        top = std::min( yMax, std::max( top, yMin + height ) );
        }
    };

#endif
