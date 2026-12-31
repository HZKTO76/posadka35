// №59. Экспорт кадров общей сцены и дорожки её шумов из PosadkaFund.
#include "StarletCast.h"
#include "FundReview.h"
#include "PosadkaFundSet.h"
#include "PosadkaFundSound.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaFund;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>3 || !std::isfinite(T) || T>FundReview::Length) return 2;
    if (T<0.)
    {
        auto N=FundReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Pool,I),Out/("fund"+std::to_string(I)+".p35"));
        constexpr int Frames=FundReview::Length*120;
        std::ofstream Sound(Out/"fund.s16",std::ios::binary);
        std::puts("tick,phase,elapsed,cut,item,seen,pick,rally,amount,speaker,line");
        auto Previous=X::Phase::Idle;
        std::vector<int16_t> Cue;
        size_t Offset=0;
        for (int I=0;I<Frames;++I)
        {
            const auto& V=N.Pool;
            if (Previous!=V.Now)
            {
                Cue=V.Audible() ? X::Foley::Sound(V):std::vector<int16_t>{};
                Offset=0;Previous=V.Now;
            }
            int16_t FrameSound[800]{};
            if (Offset<Cue.size())
                std::copy_n(Cue.data()+Offset,std::min<size_t>(800,Cue.size()-Offset),FrameSound);
            Sound.write(reinterpret_cast<const char*>(FrameSound),sizeof(FrameSound));
            Offset+=800;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":Line.Actor==X::Voice::Utug ?
                "УТЮГ":Line.Actor==X::Voice::Roma ? "РОМА":"";
            const auto Camera=S::Camera(N);
            assert(Camera.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Camera.Cut,
                V.Item,V.Seen,V.Pick,int(V.Rally),V.Amount(),Actor,Line.Text);
            FundReview::Next(N,Plan,I,120);
        }
        assert(N.Pool.Ready() && N.Pool.Pick==Plan && N.Pool.Seen==3);
        Sound.close();
        return Sound ? 0:1;
    }
    const auto N=FundReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N));
    Actors.Place(N,false,Out);
    Actors.Place(N,true,Out);
    Frame(N);
}
