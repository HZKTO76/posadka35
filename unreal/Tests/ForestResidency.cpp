// Поток данных для этой автономной проверки собирает ForestResidency.py.
// Метры из входного файла переводятся в сантиметры UE до проверки границ.
#include "PosadkaForestRange.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <iostream>
#include <vector>

struct Root { double X,Y,R; };
struct Group { int Kind; bool Live=false; std::vector<Root> Trees; };
struct Tile
{
    double X,Y;
    int Shrubs,Components,Models,Decor,Triangles;
    bool Detail=false;
    std::vector<Group> Groups;
};

int main()
{
    using namespace PosadkaForestRange;
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    int N;
    if(!(std::cin>>N) || N!=268) return 1;
    std::vector<Tile> Tiles(N);
    int Total=0;
    for(auto& T:Tiles)
    {
        int Groups,Seen=0;
        std::cin>>T.X>>T.Y>>T.Shrubs>>T.Components>>T.Models>>T.Decor>>T.Triangles>>Groups;
        T.Groups.resize(Groups);
        for(auto& G:T.Groups)
        {
            int Size;
            std::cin>>G.Kind>>Size;
            if(G.Kind<First || G.Kind>=First+Count || (Seen&(1<<G.Kind)) || Size<1) return 2;
            Seen|=1<<G.Kind;
            G.Trees.resize(Size);
            Total+=Size;
            for(auto& R:G.Trees)
            {
                std::cin>>R.X>>R.Y>>R.R;
                const double DX=std::max(0.,std::abs(R.X-T.X)-130.);
                const double DY=std::max(0.,std::abs(R.Y-T.Y)-130.);
                if(std::hypot(DX,DY)+R.R>10.60 || R.R>6.56) return 3;
            }
        }
    }
    if(Total!=50878 && Total!=50901) return 4;
    double X,Y,U,V,Arm,Fov,A=0.,B=0.;
    int Begin,Force;
    while(std::cin>>Begin>>Force>>X>>Y>>U>>V>>Arm>>Fov)
    {
        const bool Tick=Begin || Force || (X-A)*(X-A)+(Y-B)*(Y-B)>=144.;
        if(Tick) { A=X; B=Y; }
        const double EX=X-Arm*U,EY=Y-Arm*V,Cos=std::cos(Fov*3.141592653589793/360.);
        int Before=0,After=0,OldGroups=0,NewGroups=0,OldModels=0,NewModels=0;
        int MissNow=0,Crowns=0,Probes=0,New=0,Old=0,Disk=0,Miss=0,Front=0,FovMiss=0,Shrubs=0,Decor=0,Triangles=0;
        for(auto& T:Tiles)
        {
            const double DX=(A-T.X)*100.,DY=(B-T.Y)*100.;
            const double Gap=std::max(std::abs(DX),std::abs(DY))-13000.;
            const bool Previous=!Begin && T.Detail;
            if(Tick) T.Detail=Previous ? Gap<=39000. : Gap<33000.;
            if(T.Detail)
            {
                Shrubs+=T.Shrubs;
                OldGroups+=T.Components;
                NewGroups+=T.Components;
                OldModels|=T.Models;
                NewModels|=T.Models;
                Decor+=T.Decor;
                Triangles+=T.Triangles;
            }
            // Except for the outer ring, a squared test skips all per-root work.
            const bool Nearby=Wanted(DX,DY,true);
            for(auto& G:T.Groups)
            {
                const bool Had=!Begin && G.Live;
                if(Tick)
                {
                    G.Live=InDetail(Gap,Had);
                    if(!G.Live && Nearby && Wanted(DX,DY,Had))
                        for(const auto& R:G.Trees)
                        {
                            ++Probes;
                            if(RootWanted((A-R.X)*100.,(B-R.Y)*100.,Had))
                            {
                                G.Live=true;
                                break;
                            }
                        }
                }
                const int Size=int(G.Trees.size());
                if(!Begin && !Had && G.Live) New+=Size;
                if(!Begin && !Previous && T.Detail) Old+=Size;
                if(T.Detail) { Before+=Size; ++OldGroups; OldModels|=1<<G.Kind; }
                if(G.Live) { After+=Size; ++NewGroups; NewModels|=1<<G.Kind; }
                if(T.Detail && !G.Live) return 5;
                // Independent loose bound, safe for the longest arm and crown.
                if(std::abs(T.X-EX)>540. || std::abs(T.Y-EY)>540.) continue;
                for(const auto& R:G.Trees)
                {
                    const double RX=R.X-EX,RY=R.Y-EY,D2=RX*RX+RY*RY;
                    if(!G.Live && D2<=(390.+R.R)*(390.+R.R)) ++Crowns;
                    if(D2>390.*390.) continue;
                    ++Disk;
                    Miss+=!T.Detail;
                    MissNow+=!G.Live;
                    if(RX*U+RY*V>=Cos*std::sqrt(D2))
                    {
                        ++Front;
                        FovMiss+=!T.Detail;
                    }
                }
            }
        }
        std::cout<<Tick<<' '<<Before<<' '<<After<<' '<<Shrubs<<' '<<OldGroups<<' '<<NewGroups<<' '
                 <<std::popcount(unsigned(OldModels))<<' '<<std::popcount(unsigned(NewModels))<<' '
                 <<Old<<' '<<New<<' '<<Probes<<' '<<Decor<<' '<<Triangles<<' '
                 <<Disk<<' '<<Miss<<' '<<Front<<' '<<FovMiss<<' '<<MissNow<<' '<<Crowns<<'\n';
    }
    return std::cin.eof() && std::cout ? 0 : 7;
}
