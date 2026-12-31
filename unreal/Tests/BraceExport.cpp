// №56. Экспорт игровых сеток, поз, створки, камер и звука без озвучки.
#include "StarletCast.h"
#include "BraceReview.h"
#include "PosadkaBraceSet.h"
#include "PosadkaBraceSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaBrace;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("brace"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        auto N=BraceReview::Start(Plan);
        for (int I=0;I<C::Count;++I) Add(C::Piece(I));
        assert(Part==S::PartCount(N));
        std::ofstream(Out/"parts56.txt")<<Part;
        const int Frames=BraceReview::Length*120;
        std::ofstream Sound(Out/"brace.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,height_cm,focus,priority,buddy,pick,speaker,line");
        int Pick=0,Last=0;
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        int16_t Silence[800]{};
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Brace;
            if (V.Detent()>Last)
            {
                Last=V.Detent();Cue=X::Foley::Ratchet(Last);Offset=0;Previous=V.Now;
            }
            else if (Previous!=V.Now || Pick!=V.Pick)
            {
                Cue=V.Audible() ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=Previous==V.Now ? Offset:0;Previous=V.Now;Pick=V.Pick;
            }
            std::fill_n(Silence,800,0);
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),Silence);
            Sound.write(reinterpret_cast<const char*>(Silence),1600);
            Offset+=800;
            std::printf("%d,%d,%.5f,%d,%.3f,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                V.Height(),V.Focus(),V.Priority,V.Buddy,V.Pick,V.Who(),V.Line());
            BraceReview::Next(N,Plan,I,120);
        }
        assert(N.Brace.Ready() && N.Brace.Pick==BraceReview::Choice(Plan));
        return Sound ? 0:1;
    }
    const auto N=BraceReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
