// Первый E на каждом возможном кадре живой сцены и читки. Отдельно считаем
// смешанный ввод, чтобы цифрой с E нельзя было заменить реакцию игрока.
#include "PosadkaCargoRun.h"
#include "PosadkaApronRun.h"
#include "PosadkaBackwaterRun.h"
#include <cassert>
#include <cstdio>

namespace
{
struct Scan
{
    int Frames=0,Shown=0,Early=0,Late=0,Mixed=0,Accepted=0;

    void Check(bool Lit,bool Hit)
    {
        ++Frames;
        Shown+=Lit;
        Early+=!Lit && Hit;
        Late+=Lit && !Hit;
    }
    template<class Take,class Outcome>
    void Play(Take V,int Hz,Outcome Hit)
    {
        const auto Phase=V.Now;
        for (int I=0;V.Now==Phase;++I)
        {
            assert(I<3*Hz);
            auto Press=V;
            Press.Advance(1.f/Hz,0,true);
            Check(V.Window(),Hit(Press));
            for (int Key:{-1,0,1,2,3})
            {
                auto Chord=V;
                Chord.Advance(1.f/Hz,Key,true,Key==0);
                ++Mixed;Accepted+=Hit(Chord);
            }
            V.Advance(1.f/Hz,0,false);
        }
    }
    void Read(int Page,int Hz,int StartMs)
    {
        PosadkaChapters::Rehearsal R;
        auto& B=R.Book;
        while (B.Page<Page)
        {
            const int N=B.Page;
            const bool Evacuated=Page==74 && StartMs==450;
            assert(B.Record(Evacuated && (N==70 || N==73) ? 2:1,true));
            if (N==70) B.ShowNotice=1;
        }
        B.FlightStub=Page==72 && StartMs==350;
        B.RadioMark=Page==72 && StartMs==500;
        assert(B.BeatTest() && std::abs(1000.*R.CueStart()-StartMs)<1.e-6);
        R.Open=true;
        R.Step(1.f/Hz,true,false,false,true,false,0,true,true);
        while (R.Running())
        {
            auto E=R;
            E.Step(1.f/Hz,true,false,false,false,true,0,true,true);
            Check(R.Window(),E.Book.First(Page));
            for (int Key:{-1,0,1,2,3})
            {
                auto Chord=R;
                Chord.Step(1.f/Hz,true,false,false,Key==0,true,Key,true,true);
                ++Mixed;Accepted+=Chord.Book.First(Page);
            }
            R.Step(1.f/Hz,true,false,false,false,false,0,true,true);
        }
        assert(B.Page==Page+1 && B.Choice[Page]==2);
    }
    bool Report(int Page,int Hz,const char* Kind) const
    {
        std::printf("%d,%d,%s,%d,%d,%d,%d,%d,%d\n",Page,Hz,Kind,Frames,Shown,Early,Late,Mixed,Accepted);
        return Frames>Shown && Shown && !Early && !Late && !Accepted;
    }
};
}

int main()
{
    std::puts("chapter,hz,mode,frames,shown,early,late,mixed,mixed_hits");
    bool Good=true;
    for (int Hz:{30,60,120})
    {
        Scan Cargo,Apron,Backwater;
        for (int Code:{350,500,650})
        {
            PosadkaCargo::Take C;
            C.Stub=Code==350;C.Tuned=Code==500;
            C.Cut(PosadkaCargo::Phase::Call);
            Cargo.Play(C,Hz,[](const auto& V){return V.Pick==1;});
        }
        PosadkaApron::Take A;
        A.Cut(PosadkaApron::Phase::Signal);
        Apron.Play(A,Hz,[](const auto& V){return V.Mute==1;});
        for (bool Help:{false,true})
        {
            PosadkaBackwater::Take B;
            B.Convoy=Help;
            B.Cut(PosadkaBackwater::Phase::Brace);
            Backwater.Play(B,Hz,[](const auto& V){return V.Braced;});
        }
        Good&=Cargo.Report(72,Hz,"live");
        Good&=Apron.Report(73,Hz,"live");
        Good&=Backwater.Report(74,Hz,"live");
        for (int Page:{17,21,56,72,74})
        {
            Scan Book;
            Book.Read(Page,Hz,650);
            if (Page==72) {Book.Read(Page,Hz,350);Book.Read(Page,Hz,500);}
            if (Page==74) Book.Read(Page,Hz,450);
            Good&=Book.Report(Page,Hz,"journal");
        }
    }
    return Good ? 0:1;
}
