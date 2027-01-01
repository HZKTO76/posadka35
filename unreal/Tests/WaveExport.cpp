// №93. Четыре игровых профиля, выбор и по желанию ответ Утюга в такт.
// WaveExport PosadkaData UtugData scene <4..7> <0..1440 или -1> <0|1>
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"

int main(int argc,char** argv)
{
    if (argc!=7) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    using P=X::Phase;
    const fs::path Out=argv[3];
    const int End=std::atoi(argv[4]),Tick=std::atoi(argv[5]);
    const bool Beat=std::atoi(argv[6])==1;
    if (End<4 || End>7 || Tick>1440) return 2;
    std::vector<int> Parts{X::Outside,X::Outside+1,X::Outside+2,X::HardDisk};
    for (int I=X::Splash;I<X::Total;++I) Parts.push_back(I);
    if (Tick<0)
    {
        int J=0;
        for (int I:Parts) Prop(X::Part(I,false),Out/("part"+std::to_string(J++)+".p35"));
        return 0;
    }
    S::Night N;N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    auto Book=DeskReview::Book(1);
    Book.Choice[26]=End==5 ? 2:1;
    Book.Choice[59]=End==7 ? 1:2;
    assert(Book.Record(DeskReview::Choice(1),true));
    Book.Answered=DeskReview::Path(1).Matched;
    assert(Book.Record(2,false));
    V.Begin(Book);
    assert(V.AtBridge() && V.Arrive());
    const auto Wait=[&](int Count)
    {
        for (int I=0;I<Count;++I)
            V.Advance(1./120.,0,Beat && V.AtWave() && I==198,false);
    };
    Wait(12*120);
    assert(V.Now==P::Select && V.Decide(End==4 ? 1:2,false,false));
    Wait(180);
    assert(V.Decide(0,true,false));Wait(720);
    assert(V.Now==P::Wave && V.WaveEnding==End && V.Cue()==23+End);
    Wait(Tick);
    assert(V.AtWave() && V.Rhythm==(Beat && Tick>198));
    N.Clock=V.Clock;N.T=V.T;
    const auto Lens=S::Camera(N);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I:Parts)
    {
        const auto M=S::Position(N,I);
        const auto Scale=I<X::Splash ? PosadkaFirst::Point{1.,1.,1.}:PosadkaWave::Surface(V,I-X::Splash).Size;
        std::printf("%f %f %f %f %f %f %d %f %f %f\n",M.P.X,M.P.Y,M.P.Z,M.Yaw,M.Pitch,M.Roll,
            int(S::Visible(N,I)),Scale.X,Scale.Y,Scale.Z);
    }
    Cast Actors(argv[1],argv[2]);
    Actors.Place(N,false,Out);Actors.Place(N,true,Out);
    for (auto M:{S::Writer(N),S::Partner(N)})
        std::printf("%f %f %f %f\n",M.X,M.Y,M.Z,M.Yaw);
    for (int I=X::FinalLight;I<int(S::Lights(N).size());++I)
    {
        const auto L=S::Lights(N)[I];
        const auto M=S::LightPosition(N,I);
        std::printf("%f %f %f %f %f %f %f\n",M.X,M.Y,M.Z,L.R,L.G,L.B,S::Output(N,I));
    }
}
