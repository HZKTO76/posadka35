// №57. Экспорт игровых сеток, поз, двух телефонов, камер и звука без озвучки.
#include "StarletCast.h"
#include "EightReview.h"
#include "PosadkaEightSet.h"
#include "PosadkaEightSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaEight;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("eight"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        auto N=EightReview::Start(Plan);
        for (int I=0;I<C::Count;++I) Add(C::Piece(I));
        assert(Part==S::PartCount(N));
        std::ofstream(Out/"parts57.txt")<<Part;
        const int Frames=EightReview::Length*120;
        std::ofstream Sound(Out/"eight.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,bar,hits,focus,misses,last,serial,good,pick,speaker,line");
        int Bar=-1,Serial=0;
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue,Tap;
        size_t Offset=0,Note=0;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Eight;
            if (Previous!=V.Now || Bar!=V.Bar)
            {
                Cue=V.Audible() ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;Bar=V.Bar;
            }
            if (Serial!=V.Serial)
            {
                Tap=X::Foley::Tap(V.Last,V.Good);
                Note=0;Serial=V.Serial;
            }
            int16_t Samples[800];
            for (auto& Value:Samples)
            {
                const int Mix=(Offset<Cue.size() ? Cue[Offset++]:0)+(Note<Tap.size() ? Tap[Note++]:0);
                assert(std::abs(Mix)<32767);
                Value=int16_t(Mix);
            }
            Sound.write(reinterpret_cast<const char*>(Samples),sizeof(Samples));
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                V.Bar,V.Hits,V.Focus(),V.Misses,V.Last,V.Serial,V.Good,V.Pick,V.Who(),V.Line());
            EightReview::Next(N,Plan,I,120);
        }
        assert(N.Eight.Ready() && N.Eight.Pick==EightReview::Choice(Plan));
        return Sound ? 0:1;
    }
    const auto N=EightReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
