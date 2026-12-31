// №50. Экспорт игровых сеток, поз, движения рамки, камер и звука без озвучки.
#include "StarletCast.h"
#include "WindowReview.h"
#include "PosadkaWindowSet.h"
#include "PosadkaWindowSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaWindow;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3) return 2;
    if (T<0.)
    {
        int Part=0;
        const auto Add=[&](const PosadkaStory::Handset::Mesh& M)
        {
            Prop(M,Out/("window"+std::to_string(Part++)+".p35"));
        };
        namespace C=X::Set;
        auto N=WindowReview::Start(Plan);
        Add(C::Room());Add(C::Table());Add(C::Ledger());Add(C::Slider());
        Add(C::Ticket(N.Window.TicketNo()));Add(C::Phone());Add(C::Cup());
        assert(Part==X::Total);
        const int Frames=40*120;
        std::ofstream Sound(Out/"window.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,number,row,ruler,pick,speaker,line");
        auto Previous=X::Phase::Idle;
        int LastRow=-1;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        int16_t Silence[800]{};
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Window;
            if (Previous!=V.Now || LastRow!=V.Row)
            {
                const bool Slide=V.Now==X::Phase::Scan && Previous==V.Now && V.Row!=LastRow;
                Cue=V.Audible() || Slide ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;LastRow=V.Row;
            }
            std::fill_n(Silence,800,0);
            if (Offset<Cue.size()) std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),Silence);
            Sound.write(reinterpret_cast<const char*>(Silence),1600);
            Offset+=800;
            std::printf("%d,%d,%.5f,%d,%d,%d,%.4f,%d,%s,\"%s\"\n",I,int(V.Now),V.T,S::Camera(N).Cut,
                V.TicketNo(),V.Row,V.Ruler(),V.Pick,V.Who(),V.Line());
            WindowReview::Next(N,Plan,I,120);
        }
        assert(N.Window.Ready() && N.Window.Pick==Plan && N.Window.Row==N.Window.Target());
        return Sound ? 0:1;
    }
    const auto N=WindowReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    if (S::ShowWriter(N)) Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
