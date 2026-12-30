#include "StarletCast.h"
using namespace StarletReview;
namespace
{
struct Take
{
    PosadkaChapters::Reading Book{};
    S::Night N;
    Take()
    {
        Book.Page=23;
        Book.WestPass=15;
        Book.Choice[18]=2;Book.Choice[21]=1;Book.Choice[22]=3;
        N.Begin(Book);
    }
    void Next(int I,int Hz)
    {
        // Общая сетка ввода на 30, 60 и 120 Гц.
        const int F=I*(120/Hz);
        if (F==1020)
        {
            assert(N.Ready() && N.Choice==2 && Book.Record(N.Choice,true));
            N.Begin(Book);
            assert(N.Voice && N.Carry);
        }
        const int Pick=(F==100 || F==1500) ? 2:(F==1280 || F==1740) ? 1:0;
        const bool Press=F==180 || F==400 || F==1100 || F==1460 || F==1680;
        N.Advance(1./Hz,{Pick,Press,F>=180 && F<=264});
    }
};
}
int main(int argc,char** argv)
{
    if (argc!=3 && argc!=5) return 2;
    Cast Actors(argv[1],argv[2]);
    if (argc==5)
    {
        const fs::path Out=argv[3];
        const double T=std::atof(argv[4]);
        if (T<0.)
        {
            Prop(PosadkaRiver::Props::Satchel(false),Out/"satchel.p35");
            Prop(S::Find::Slider(),Out/"slider.p35");
            return 0;
        }
        Take V;
        for (int I=0;I<std::lround(T*120);++I) V.Next(I,120);
        if (!V.N.Lobby()) Actors.Place(V.N,false,Out);
        Actors.Place(V.N,true,Out);
        Frame(V.N);
        return 0;
    }
    std::puts("hz,time,page,step,cut,choice,seen,power,tsarev_jaw,utug_jaw,pad_gap_mm");
    Actors.CounterClearance();
    S::Night Check[30*19];
    int Frames=0,Touches=0;
    float MaxGap=0.f;
    for (int Hz:{30,60,120})
    {
        Take V;
        const auto& N=V.N;
        for (int I=0;I<19*Hz;++I)
        {
            Actors.Place(N,true,{});
            if (!N.Lobby()) Actors.Place(N,false,{});
            const auto A=S::Face(N,true),B=S::Face(N,false);
            assert(!A.Jaw || !B.Jaw);
            ++Frames;
            if (I%(Hz/30)==0)
            {
                auto& C=Check[I/(Hz/30)];
                if (Hz==30) C=N;
                assert(C.Now==N.Now && C.Seen==N.Seen && C.Choice==N.Choice && C.T==N.T &&
                    S::Power(C)==S::Power(N) && S::Camera(C).Cut==S::Camera(N).Cut);
            }
            const float Distance=Actors.Gap(N);
            if (Distance>=0.f)
            {
                assert(Distance<2.f);
                MaxGap=std::max(MaxGap,Distance);
                ++Touches;
            }
            if (I%(Hz/10)==0)
                std::printf("%d,%.2f,%d,%d,%d,%d,%d,%.4f,%.5f,%.5f,%.3f\n",Hz,double(I)/Hz,N.Number,int(N.Now),
                    int(S::Camera(N).Cut),N.Choice,N.Seen,S::Power(N),B.Jaw,A.Jaw,Distance);
            V.Next(I,Hz);
        }
        assert(N.Ready() && N.First==1 && N.Seen==3 && N.Choice==1 && N.Number==24);
    }
    assert(Touches>360);
    std::fprintf(stderr,"StarletCast: %d contacts within %.3f mm of props\n",Touches,MaxGap);
    std::fprintf(stderr,"StarletCast: %d frames on P35H, 19 s at 30/60/120 Hz\n",Frames);
}
