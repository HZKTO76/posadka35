// Общая с игрой раскладка. Аргумент --frames выгружает команды для 25 с при 8 кадр/с.
#include "../Source/Posadka35/PosadkaBulletinDisplay.h"
#include "BulletinReview.h"
#include <cassert>
#include <cstdio>
#include <string_view>
namespace
{
using namespace PosadkaBulletin;
// Для обеих крупных вставок проектируем центр кнопки на экран UE.
// Нижняя граница видимой области определяется настоящей плашкой HUD.
float ButtonY(const Take& N,float W,float H)
{
    const auto View=Camera(N);
    const auto Delta=[&](Point A){return Point{A.X-View.Eye.X,A.Y-View.Eye.Y,A.Z-View.Eye.Z};};
    const auto T=Delta(View.Target),P=Delta({Pad.X-5.8,Pad.Y,Pad.Z+2.22});
    const double D=std::hypot(T.X,T.Y);
    const double Along=(T.X*P.X+T.Y*P.Y)/D;
    const double Up=D*P.Z-T.Z*Along,Depth=D*Along+T.Z*P.Z;
    const double Focal=std::min(W,H*2.39f)*.5/std::tan(View.Fov*.008726646259972);
    assert(Depth>0.);
    return float(H*.5-Up*Focal/Depth);
}
void Inspect(const Take& N,float W,float H,int Frame=-1)
{
    int Pics=0,Rects=0,Rows=0;
    bool Driver=false,Partner=false,Confirm=false,Mix=false;
    auto Emit=[&](char Code,float X,float Y,float Width,float High,unsigned Color,const char* S)
    {
        assert(Width>0 && High>0 && X>=0 && Y>=0 && X+Width<=W+.01f && Y+High<=H+.01f);
        if (Frame>=0)
            std::printf("%d\t%c\t%.3f\t%.3f\t%.3f\t%.3f\t%06x\t%s\n",Frame,Code,X,Y,Width,High,Color,S);
    };
    auto Box=[&](float X,float Y,float B,float D,unsigned C)
    {
        if (!Rects && (N.Now==Phase::Replay || N.Now==Phase::Align))
        {
            const float Button=ButtonY(N,W,H);
            assert(Button+18.f<Y && Button-18.f>(H-std::min(H,W/2.39f))*.5f);
        }
        ++Rects;
        Emit('B',X,Y,B,D,C,"");
    };
    auto Image=[&](int I,float X,float Y,float D)
    {
        assert(I==Pics);
        ++Pics;
        Emit('P',X,Y,D,D,I,"");
    };
    auto Label=[&](const char* S,float X,float Y,float D,float B,unsigned C)
    {
        std::string_view V(S);
        assert(!V.empty() && D>=19);
        Driver|=V=="ЦАРЁВ";Partner|=V=="УТЮГ";Confirm|=V.find("Подтвердить")!=V.npos;
        Mix|=V.starts_with("3   ");
        ++Rows;
        Emit('T',X-B*.5f,Y-D*.5f,B,D,C,S);
    };
    Display(N,W,H,Box,Label,Image);
    assert(Rects && Rows && Pics==2*(N.Now==Phase::Faces));
    assert(Driver==bool(Pics) && Partner==Driver && Confirm==N.Ready());
    assert(Mix==(N.Now==Phase::Desk && N.CanMix()));
}
}
int main(int argc,char** argv)
{
    using namespace BulletinReview;
    if (argc==2 && std::string_view(argv[1])=="--frames")
    {
        for (int F=0;F<200;++F) Inspect(AtTick(F*15),1280,720,F);
        return std::fflush(stdout)==0 ? 0:1;
    }
    if (argc!=1) return 2;
    int Runs=0;
    for (const auto& [W,H]:{std::pair{1280.f,960.f},{1280.f,720.f},{1720.f,720.f},{2560.f,720.f}})
    {
        for (int Hz:{30,60,120})
        {
            auto N=Start();
            for (int I=0;I<25*Hz;++I)
            {
                Inspect(N,W,H);
                N.Advance(1./Hz,Keys(I*(120/Hz)));
                ++Runs;
            }
            assert(N.Ready());
            for (auto P:{Phase::Desk,Phase::Reject,Phase::Align,Phase::Answer,Phase::Review})
            for (int I=-6;I<=6;++I)
            for (int J=1;J<=2;++J)
            {
                N.Cut(P);N.Choice=J;N.Offset=I;N.Matched=false;N.Bus=J==1;N.Witness=J==2;
                Inspect(N,W,H);++Runs;
            }
        }
    }
    std::printf("BulletinHud: %d layouts including 4:3, 16:9, 43:18, 32:9\n",Runs);
}
