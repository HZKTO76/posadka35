// №49. Экспорт игровых сеток, поз, движения бумаги, камер и звука без озвучки.
#include "StarletCast.h"
#include "ContractReview.h"
#include "PosadkaContractSet.h"
#include "PosadkaContractSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaContract;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("contract"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        Add(C::Room());Add(C::Table());Add(C::Contract());Add(C::Rider());Add(C::Pen());
        Add(C::Stamp());Add(C::Case());Add(C::Phone());Add(C::Seal());Add(C::Sign(true));Add(C::Sign(false));
        assert(Part==X::Total);
        auto N=ContractReview::Start(Plan);
        const int Frames=41*120;
        std::ofstream Sound(Out/"contract.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,window,pick,pair,stamp,paper_x,press_z,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        int16_t Silence[800]{};
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Contract;
            if (Previous!=V.Now)
            {
                Cue=X::Foley::Sound(V);
                assert(Cue.size()%800==0);
                Offset=0;Previous=V.Now;
            }
            Sound.write(reinterpret_cast<const char*>(Offset<Cue.size() ? Cue.data()+Offset:Silence),1600);
            Offset+=800;
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%.4f,%.4f,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                int(V.Window()),V.Pick,int(V.Pair()),int(X::Show(V,X::Ink)),X::Place(V,X::Slip).X,X::Place(V,X::Press).Z,V.Who(),V.Line());
            ContractReview::Next(N,Plan,I,120);
        }
        assert(N.Contract.Ready() && N.Contract.Pick==Plan && N.Contract.Stamped==(Plan!=2));
        return Sound ? 0:1;
    }
    const auto N=ContractReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
