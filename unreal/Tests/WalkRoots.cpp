// Input: world.json order, one tile / species / instance / X / Y / Z row.
// Replays the runtime path on all plants. World centimetres.
#include "PosadkaForest.h"
#include <array>
#include <iomanip>
#include <iostream>
#include <limits>

namespace
{
bool Unchanged(int Kind,double X,double Y,double Z)
{
    const auto A=X,B=Y,C=Z;
    return !PosadkaTreeWalk::Place(Kind,X,Y,Z) && A==X && B==Y && C==Z;
}
}

int main()
{
    static_assert(std::size(PosadkaTreeWalk::Changes)==6);
    for(const auto& M:PosadkaTreeWalk::Changes)
    {
        if(!Unchanged(M.Kind+1,M.X,M.Y,M.Z) ||
           !Unchanged(M.Kind,M.ToX,M.ToY,M.ToZ)) return 1;
        for(double D:{-1.,1.})
            if(!Unchanged(M.Kind,M.X+D,M.Y,M.Z) || !Unchanged(M.Kind,M.X,M.Y+D,M.Z) ||
               !Unchanged(M.Kind,M.X,M.Y,M.Z+D)) return 2;
        double X=std::numeric_limits<double>::quiet_NaN(),Y=M.Y,Z=M.Z;
        if(PosadkaTreeWalk::Place(M.Kind,X,Y,Z) || !std::isnan(X) || Y!=M.Y || Z!=M.Z) return 3;
    }
    int Tile,Kind,Instance,Total=0,Changes=0,Kept=0,Prior=0;
    double X,Y,Z;
    std::cout<<std::setprecision(17);
    while(std::cin>>Tile>>Kind>>Instance>>X>>Y>>Z)
    {
        double A=X,B=Y,C=Z;
        const bool Old=PosadkaForest::Align(Tile==96,Kind,A,B,C) && !PosadkaPitch::Inside(.01*A,.01*B);
        Prior+=Old && (X!=A || Y!=B || Z!=C);
        const bool Live=PosadkaForest::ClearWalk(Tile==96,Kind,X,Y,Z);
        ++Total;
        if(Old!=Live) return 4;
        if(!Live) continue;
        ++Kept;
        const bool Target=Tile==4 && ((Kind==10 && (Instance==0 || Instance==54)) ||
                                      (Kind==9 && Instance==50) || (Kind==8 && Instance==54) ||
                                      (Kind==6 && (Instance==2 || Instance==14)));
        if(Target!=(X!=A || Y!=B || Z!=C)) return 5;
        Changes+=Target;
        const auto Dx=X,Dy=Y,Dz=Z;
        if(!PosadkaForest::ClearWalk(Tile==96,Kind,X,Y,Z) || X!=Dx || Y!=Dy || Z!=Dz) return 6;
        std::cout<<Total-1<<' '<<X<<' '<<Y<<' '<<Z<<'\n';
    }
    if(!std::cin.eof() || !std::cout || Total!=84922 || Kept!=84883 || Prior!=48 || Changes!=6) return 7;
    return 0;
}
