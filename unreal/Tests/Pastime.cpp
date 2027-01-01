// Feed poi id, x, y (cm) from runtime/world.json via Tests/Pastime.sh.
#include "../Source/Posadka35/PosadkaPastime.h"
#include <cassert>
#include <iomanip>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <vector>

using namespace PosadkaReunion;

Places ReadTown()
{
    Places Town;
    assert(Town.At(0,0)==Place::Street);
    std::string Id;
    double X,Y;
    while (std::cin>>Id>>X>>Y)
        for (auto& P:Town.Points) if (P.Name()==Id) {P.Valid=true;P.X=X;P.Y=Y;}
    for (const auto& P:Town.Points)
    {
        assert(P.Valid && Town.At(P.X,P.Y)==P.Label);
        if (P.Label==Place::Bridge)
        {
            assert(Town.At(P.X,P.Y,false)==Place::Street);
            assert(Town.At(-104560.,-39030.)==Place::Bridge); // съезд у настила
            assert(Town.At(-106400.,-39900.)==Place::Street); // Рома
        }
        if (P.Label==Place::Square)
        {
            assert(Town.At(P.X,P.Y,false)==Place::Street);
            assert(Town.At(-23364.9958,-3644.0749)==Place::Square);
            assert(Town.At(-23364.9958,-3644.0749,false)==Place::Street);
        }
        const double R=100.*PosadkaStory::Campaign::Radius(P.Id);
        assert(Town.At(P.X+R-1.,P.Y)==P.Label);
        assert(Town.At(P.X+R,P.Y)==P.Label);
        assert(Town.At(P.X+R+1.,P.Y)==Place::Street);
    }
    assert(Town.At(0,0)==Place::Street);
    return Town;
}

int main()
{
    const auto Town=ReadTown();
    int Runs=0;
    std::set<std::string> Lines;
    std::cout<<"hero,poi,rain,night,hz,beats,first_s,last_s,clock_on_tab,word,answer\n";
    for (bool U:{false,true}) for (const auto& Point:Town.Points)
    for (bool Wet:{false,true}) for (bool Night:{false,true})
    {
        std::vector<int> Reference;
        double Clock=0.;
        for (int Hz:{30,60,120})
        {
            Pastime P;
            P.Seed(874+unsigned(Point.Label)+unsigned(U));
            Life L;
            Situation S{true,false,false,false,U,Wet,Night,false,1800.,Town.At(Point.X,Point.Y)};
            int Calls=0,First=-1,Latest=0;
            std::vector<int> Sequence;
            const auto Read=[&](){++Calls;return S;};
            for (double Bad:{std::numeric_limits<double>::infinity(),-1.,0.}) P.Wait(Bad,true,true,U,-1,Read);
            assert(Calls==0);
            for (int I=1;I<=180*Hz;++I)
            {
                L.Tick(1./Hz,S,0);
                P.Wait(1./Hz,true,true,U,L.Last(),Read);
                if (Calls==int(Sequence.size())) continue;
                assert(Calls==int(Sequence.size())+1 && I%Hz==0);
                const auto& B=P.LastAction();
                assert(B.Playing() && B.Elapsed<1.e-5 && B.Beat>=0 && B.Beat<(Wet ? 6:5));
                if (First<0) {First=I/Hz;assert(First>=15 && First<=31);}
                else assert(I/Hz-Latest>=18 && I/Hz-Latest<=34 && B.Beat!=Sequence.back());
                Latest=I/Hz;
                Sequence.push_back(B.Beat);
                assert(!L.Now().Active());
            }
            assert(Sequence.size()>=5);
            if (Hz==30) Reference=Sequence;
            else assert(Reference==Sequence);
            auto Near=S;
            Near.Switched=Near.Clear=true;
            Near.Gap=225.;
            Near.Near=Place::Street;
            Near.Rain=!Wet;
            Near.Night=!Night;
            L.Tick(0.,Near,0,&P.LastAction());
            const auto& Shot=L.Now();
            assert(Shot.Active() && Shot.Pair);
            const auto& Last=P.LastAction();
            assert((Shot.Beat==Sequence.back())==Last.Playing());
            assert(Shot.Entry==(Last.Playing() ? Last.Elapsed:0.));
            auto ContextNow=Near;
            ContextNow.Near=S.Near;
            assert(Shot.Beat!=5 || (Last.Playing() ? S.Rain:Near.Rain));
            if (Hz==30) Clock=Shot.Entry;
            assert(std::abs(Shot.Entry-Clock)<1.e-5);
            // Weather changed between waiting and the new shot.
            assert(std::string(Shot.Opening)==Choose(Last.Playing() ? S:ContextNow,Shot.Beat).Opening);
            for (int B=0;B<6;++B)
            {
                auto Context=S;
                Context.Clear=true; Context.Gap=200.;
                Context.ByCar=Night;
                const auto M=Choose(Context,B);
                Lines.insert(M.Opening);Lines.insert(M.Answer);
            }
            std::cout<<(U ? "utug":"tsarev")<<','<<Point.Name()<<','<<Wet<<','<<Night<<','<<Hz<<',';
            for (int B:Sequence) std::cout<<B;
            std::cout<<','<<First<<','<<Latest<<','<<Shot.Entry<<','<<std::quoted(Shot.Opening)<<','<<std::quoted(Shot.Answer)<<'\n';
            P.Wait(1.,false,true,U,-1,Read);
            assert(!P.LastAction().Playing() && P.LastAction().Beat<0);
            ++Runs;
        }
    }
    // Long run with changing leaders. Exclude both the previous scene and the actor's own last gesture.
    for (bool Wet:{false,true}) for (int PlaceId=0;PlaceId<=int(Place::Square);++PlaceId)
    {
        int Counts[6]={};
        Pastime P;
        P.Seed(261);
        int Last=-1,Prior[2]={-1,-1};
        for (int J=0;J<2000;++J)
        {
            const bool U=J%2;
            Situation S{true,false,false,false,U,Wet,false,Place(PlaceId)==Place::Bridge,700.,Place(PlaceId)};
            P.Clear();
            for (int I=0;I<250 && !P.LastAction().Playing();++I) P.Wait(.125,true,true,U,Last,[&](){return S;});
            const int B=P.LastAction().Beat;
            assert(B>=0 && B!=Last && B!=Prior[U]);
            ++Counts[B];
            Prior[U]=Last=B;
        }
        for (int I=0;I<5;++I) assert(Counts[I]>0);
        assert((Counts[5]>0)==Wet);
        if (!Wet && Place(PlaceId)==Place::Bridge) assert(Counts[3]>Counts[0]);
        else if (!Wet && PlaceId>0 && Place(PlaceId)!=Place::Square) assert(Counts[PlaceId==1 ? 4:PlaceId==2 ? 1:PlaceId==3 ? 0:2]>Counts[3]);
    }
    assert(Lines.count("Царёв, ты спишь? Мы тут всё уронили."));
    assert(Lines.count("Читырку тоже? Ниже уже некуда."));
    assert(Lines.size()==58);
    std::cerr<<Runs<<" timelines, 28 POI checks, 28000 selections, "<<Lines.size()<<" lines at landmarks OK\n";
}
