// №54. Экспорт игровых сеток, поз, автобуса, камер и звука без озвучки.
#include "StarletCast.h"
#include "BusStopReview.h"
#include "PosadkaBusStopSet.h"
#include "PosadkaBusStopSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaBusStop;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>5) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("busstop"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        auto N=BusStopReview::Start(Plan);
        for (int I=0;I<C::Count;++I) Add(C::Piece(I));
        for (int I=0;I<X::Desk::Count;++I) Add(X::Desk::Piece(I));
        assert(Part==S::PartCount(N));
        std::ofstream(Out/"parts54.txt")<<Part;
        const int Frames=BusStopReview::Length*120;
        std::ofstream Sound(Out/"busstop.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,distance_cm,focus,misses,paid,pick,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        int16_t Silence[800]{};
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.BusStop;
            if (Previous!=V.Now)
            {
                Cue=V.Audible() ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;
            }
            std::fill_n(Silence,800,0);
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),Silence);
            Sound.write(reinterpret_cast<const char*>(Silence),1600);
            Offset+=800;
            std::printf("%d,%d,%.5f,%d,%.3f,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                X::Travel(V.Departure()),V.Focus(),V.Misses,V.Paid(),V.Pick,V.Who(),V.Line());
            BusStopReview::Next(N,Plan,I,120);
        }
        assert(N.BusStop.Ready() && N.BusStop.Pick==BusStopReview::Choice(Plan));
        return Sound ? 0:1;
    }
    const auto N=BusStopReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
