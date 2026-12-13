#include "regions.h"
#include <algorithm>

namespace Smart {
namespace {
int contrast(QRgb a,QRgb b){
    return std::max({qAbs(qRed(a)-qRed(b)),qAbs(qGreen(a)-qGreen(b)),qAbs(qBlue(a)-qBlue(b))});
}
// Scan for straight discontinuities, with a quiet side to reject texture inside photos.
struct Axis {
    const QImage &im;
    bool vertical;
    int first,last,lo,hi;
    QRgb pixel(int x,int y)const{
        return reinterpret_cast<const QRgb*>(im.constScanLine(vertical?y:x))[vertical?x:y];
    }
    bool line(int x,int a,int b)const{
        if(x==first || x==last+1)return true;
        const int inset=qMin(12,(b-a)/4);
        auto edge=[&](int y){return contrast(pixel(x-1,y),pixel(x,y))>=8;};
        if(!edge(a+inset) || !edge(b-inset))return false;
        int n=0,hits=0,quiet=0;
        QRgb left=0,right=0;
        for(int y=a;y<=b;y+=qMax(1,(b-a)/24)){
            const auto l=pixel(x-1,y),r=pixel(x,y);
            if(contrast(l,r)>=8)++hits;
            if(!n || contrast(l,left)<6 || contrast(r,right)<6)++quiet;
            left=l;right=r;++n;
        }
        return hits*10>=n*7 && quiet*10>=n*6;
    }
    QList<int> edges(int x,int y,int step)const{
        QList<int> hits;
        QList<QPair<int,int>> ranked;
        const int end=step<0?first:last+1;
        for(int i=x+(step>0);i!=end;i+=step){
            // Adjacent rays survive grid intersections and isolated matching pixels.
            auto visible=[&](int at){return contrast(pixel(i-1,at),pixel(i,at))>=8;};
            if(!visible(y) && !visible(qMax(lo,y-4)) && !visible(qMin(hi,y+4)))continue;
            auto support=[&](int reach){
                return (y+reach<=hi && line(i,y,y+reach)) || (y-reach>=lo && line(i,y-reach,y));
            };
            if(!line(i,qMax(lo,y-14),qMin(hi,y+14)) && !support(28))continue;
            const int strength=support(180)?3:support(90)?2:support(42)?1:0;
            if(!ranked.isEmpty() && qAbs(i-ranked.last().second)<=2){
                if(strength>=ranked.last().first)ranked.last()={strength,i};
            }else ranked.append({strength,i});
        }
        // Preserve strong distant edges even across many short parallel strokes.
        for(int n=0;n<qMin(2,ranked.size());++n)hits<<ranked[n].second;
        std::stable_sort(ranked.begin(),ranked.end(),[](auto a,auto b){return a.first>b.first;});
        for(const auto &item:ranked){
            // Keep the far border of large grids as well as nearby candidates.
            if(hits.contains(item.second))continue;
            if(hits.size()<8)hits<<item.second;
            else if(item.first==ranked.first().first)hits.last()=item.second;
        }
        hits<<end;
        return hits;
    }
};
}
QList<QRect> regions(const QImage &im,QRect w,QPoint p){
    w=w.intersected(im.rect());
    if(!w.contains(p))return {};
    if(im.depth()!=32)return {w};
    Axis x{im,true,w.left(),w.right(),w.top(),w.bottom()},y{im,false,w.top(),w.bottom(),w.left(),w.right()};
    auto left=x.edges(p.x(),p.y(),-1),right=x.edges(p.x(),p.y(),1);
    auto top=y.edges(p.y(),p.x(),-1),bottom=y.edges(p.y(),p.x(),1);
    // A grid has dividers crossing its full width and height. Keep its outer
    // border, rather than constructing arbitrary rectangles from adjacent cells.
    auto divider=[](const Axis &axis,const QList<int> &a,const QList<int> &b,int l,int r,int t,int bottom){
        for(auto edges:{&a,&b})for(int i:*edges)
            if(i>l+8 && i<r-8 && axis.line(i,t,bottom-1))return true;
        return false;
    };
    QList<QRect> found;
    QRect grid;
    for(int l:left)for(int r:right)for(int t:top)for(int b:bottom){
        if(r-l<30 || b-t<24)continue;
        if(!x.line(l,t,b-1)||!x.line(r,t,b-1)||!y.line(t,l,r-1)||!y.line(b,l,r-1))continue;
        QRect box(l,t,r-l,b-t);
        if(l>w.left() && t>w.top() && r<=w.right() && b<=w.bottom() &&
           divider(x,left,right,l,r,t,b) && divider(y,top,bottom,t,b,l,r) &&
           (grid.isEmpty() || box.contains(grid)))grid=box;
        found<<box;
    }
    std::sort(found.begin(),found.end(),[](QRect a,QRect b){return a.width()*a.height()<b.width()*b.height();});
    QList<QRect> levels;
    if(!grid.isEmpty())levels<<grid;
    for(auto box:found)if(box!=grid && box!=w && (levels.isEmpty() || box.contains(levels.last())))levels<<box;
    levels<<w;
    return levels;
}
}
