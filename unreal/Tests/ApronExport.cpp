// №73 «Музыку выключи». Сетки, позы и свет из C++, без файлов голосов.
#include "StarletCast.h"
#include "ApronReview.h"
#include "PosadkaApronSet.h"

int main(int argc,char** argv)
{
    if (argc!=6) return 2;
    using namespace StarletReview;
    namespace X=PosadkaApron;
    const fs::path Out=argv[3];
    const int Plan=std::atoi(argv[4]);
    const double T=std::atof(argv[5]);
    if (Plan<1 || Plan>4 || !std::isfinite(T) || T>ApronReview::Length) return 2;
    if (T<0.)
    {
        auto N=ApronReview::Start(Plan);
        assert(S::PartCount(N)==X::Total);
        for (int I=0;I<X::Total;++I)
            Prop(X::Set::Piece(N.Apron,I),Out/("apron"+std::to_string(Plan)+"_"+std::to_string(I)+".p35"));
        Prop(X::Earpiece(),Out/("apron"+std::to_string(Plan)+"_monitor.p35"));
        std::ofstream(Out/"parts73.txt")<<X::Total<<'\n';
        std::puts("tick,phase,elapsed,cut,mute,side,exit,pick,speaker,line");
        for (int I=0;I<ApronReview::Length*120;++I)
        {
            const auto& V=N.Apron;
            const auto Line=V.Say();
            const auto Actor=Line.Actor==X::Voice::Utug ? "УТЮГ":Line.Actor==X::Voice::Tsarev ? "ЦАРЁВ":
                Line.Actor==X::Voice::Bpanchik ? "БПАНЧИК":"";
            const auto Lens=S::Camera(N);
            assert(Lens.Cut==X::Camera(V).Cut);
            std::printf("%d,%d,%.5f,%d,%d,%d,%d,%d,%s,\"%s\"\n",I,int(V.Now),V.T,Lens.Cut,
                V.Mute,V.Side,V.Exit(),V.Pick,Actor,Line.Text);
            ApronReview::Next(N,Plan,I,120);
        }
        assert(N.Apron.Ready() && N.Apron.Pick==ApronReview::Pick(Plan) && N.Apron.Right());
        return 0;
    }
    const auto N=ApronReview::At(Plan,T);
    Cast Actors(argv[1],argv[2]);
    assert(S::ShowWriter(N) && !S::ShowPartner(N));
    Actors.Place(N,false,Out);
    // Сохраняем формат кадра и число предметов для прежних просмотрщиков.
    Bones B{};
    S::Pose(N,false,Actors.Gait,Actors.Writer,B.data());
    std::ofstream Head(Out/"apron-head.bin",std::ios::binary);
    Head.exceptions(std::ios::badbit | std::ios::failbit);
    Head.write(reinterpret_cast<const char*>(B.data()+4*12),12*sizeof(float));
    Frame(N);
}
