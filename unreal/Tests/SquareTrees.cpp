// Replay 84,922 inputs through the live forest entry point. UE world centimetres.
#include "PosadkaForest.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <limits>

namespace
{
bool Unchanged(int Kind,double X,double Y,double Z)
{
    const double A=X,B=Y,C=Z;
    return !PosadkaTreeSquare::Place(Kind,X,Y,Z) && X==A && Y==B && Z==C;
}
}

int main()
{
    static_assert(std::size(PosadkaTreeSquare::Changes)==10);
    for(const auto& M:PosadkaTreeSquare::Changes)
    {
        if(!Unchanged(M.Kind+1,M.X,M.Y,M.Z) || !Unchanged(M.Kind,M.ToX,M.ToY,M.ToZ)) return 1;
        for(double D:{-.01,.01})
            if(!Unchanged(M.Kind,M.X+D,M.Y,M.Z) || !Unchanged(M.Kind,M.X,M.Y+D,M.Z) ||
               !Unchanged(M.Kind,M.X,M.Y,M.Z+D)) return 2;
        double X=M.X,Y=std::numeric_limits<double>::quiet_NaN(),Z=M.Z;
        if(PosadkaTreeSquare::Place(M.Kind,X,Y,Z) || X!=M.X || !std::isnan(Y) || Z!=M.Z) return 3;
    }

    int Tile,Kind,Instance,Total=0,Kept=0,Changes=0,Prior=0;
    double X,Y,Z;
    std::cout<<std::setprecision(17);
    while(std::cin>>Tile>>Kind>>Instance>>X>>Y>>Z)
    {
        double A=X,B=Y,C=Z;
        const bool Old=PosadkaForest::ClearWalk(Tile==96,Kind,A,B,C);
        Prior+=Old && (X!=A || Y!=B || Z!=C);
        const bool Live=PosadkaForest::ClearSquare(Tile==96,Kind,X,Y,Z);
        ++Total;
        if(Old!=Live) return 4;
        if(!Live) continue;
        ++Kept;
        const bool Target=Tile==15 && ((Kind==5 && (Instance==6 || Instance==10 || Instance==12 ||
                                         Instance==43 || Instance==44)) ||
                                       (Kind==6 && (Instance==15 || Instance==34)) ||
                                       ((Kind==8 || Kind==10) && Instance==4) ||
                                       (Kind==9 && Instance==3));
        if(Target!=(X!=A || Y!=B || Z!=C)) return 5;
        Changes+=Target;
        const double U=X,V=Y,W=Z;
        if(!PosadkaForest::ClearSquare(Tile==96,Kind,X,Y,Z) || X!=U || Y!=V || Z!=W) return 6;
        std::cout<<Total-1<<' '<<A<<' '<<B<<' '<<C<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
    }
    if(!std::cin.eof() || !std::cout || Total!=84922 || Kept!=84883 || Prior!=54 || Changes!=10) return 7;
    return 0;
}
