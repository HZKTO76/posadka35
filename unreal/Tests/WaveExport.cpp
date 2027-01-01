// №93. На мосту 4–7 и при распаде 8–10. Время в отсчётах 120 Гц.
// WaveExport PosadkaData UtugData scene <4..10> <tick или -1> <ритм 0|1> [башня 0|1 или years для эпилога 7, shore/quiet/echo для исхода 6]
#include "StarletCast.h"
#include "PosadkaSummitScene.h"
#include "DeskReview.h"
#include "PosadkaBridgeSoles.h"

int main(int argc,char** argv)
{
    if (argc!=7 && argc!=8) return 2;
    using namespace StarletReview;
    namespace X=PosadkaSummit;
    using P=X::Phase;
    const fs::path Out=argv[3];
    const int End=std::atoi(argv[4]),Tick=std::atoi(argv[5]);
    const bool Beat=std::atoi(argv[6])==1;
    const bool Split=End>=8,Tower=argc==8 && std::atoi(argv[7])==1;
    const bool Years=argc==8 && std::string_view(argv[7])=="years";
    const bool Echo=argc==8 && std::string_view(argv[7])=="echo";
    const bool Signal=Echo || (argc==8 && std::string_view(argv[7])=="shore");
    const bool Shore=Signal || (argc==8 && std::string_view(argv[7])=="quiet");
    if ((Years && End!=7) || (Shore && (End!=6 || Tick>720))) return 2;
    if (End<4 || End>10 || Tick>(Split ? 1080:1440) || (Tower && !Split)) return 2;
    std::vector<int> Parts{X::Outside,X::Outside+1,X::Outside+2,X::HardDisk};
    if (!Split) for (int I=X::Splash;I<X::Yard;++I) Parts.push_back(I);
    if (Shore) Parts.push_back(X::Yard);
    if (Years) Parts={X::Yard,X::Shutter};
    if (Tick<0)
    {
        if (Years)
        {
            std::ofstream Car(Out/"marks.txt");
            for (int I=0;I<PosadkaSpare::CarParts;++I)
            {
                const auto M=PosadkaTwoYears::Car(I);
                Car<<M.X<<' '<<M.Y<<' '<<M.Z<<' '<<M.Yaw<<'\n';
            }
            assert(Car.good());
        }
        int J=0;
        for (int I:Parts) Prop(X::Part(I,Tower,Shore),Out/("part"+std::to_string(J++)+".p35"));
        return 0;
    }
    S::Night N;N.Number=93;N.Now=S::Step::Bed;
    auto& V=N.Summit;
    const int Route=Echo ? 5:1;
    auto Book=DeskReview::Book(Route);
    Book.Choice[26]=End==5 ? 2:1;
    Book.Choice[59]=End==7 ? 1:2;
    if (Split) for (int I:{4,12,22,24,45,49,66,76}) Book.Choice[I]=2;
    assert(Book.Record(DeskReview::Choice(Route),true));
    Book.Answered=DeskReview::Path(Route).Matched;
    assert(Book.Record(Tower ? 1:2,false));
    V.Begin(Book);
    assert(V.Split==Split && V.DealMade==Tower && V.Arrive());
    const auto Wait=[&](int Count)
    {
        for (int I=0;I<Count;++I)
            V.Advance(1./120.,0,(Beat && V.AtWave() && I==198) || (Signal && V.Now==P::Shore && I==156),false);
    };
    Wait(12*120);
    if (Split) {assert(V.SwitchBack());V.Pass=false;V.Cut(P::Select);}
    const int Pick=Split ? End-7:End==4 ? 1:2;
    assert(V.Now==P::Select && V.Decide(Pick,false,false));
    assert(Book.Record(Pick,false) && int(Book.Result()->Id)==End);
    Wait(180);
    assert(V.Decide(0,true,false));Wait(720);
    assert(V.Now==(Split ? P::Apart:P::Wave));
    assert(V.Cue()==(Split && !Tower ? 26:23)+End);
    // При запросе правой границы реки отдаём её последний реальный тик до склейки.
    if (Years) {Wait(1440);assert(V.Now==P::Years && V.CanMeet());Wait(Tick);}
    else if (Shore) {Wait(1440);assert(V.Now==P::Shore && V.CanReach());Wait(Tick);}
    else if ((End==6 || End==7) && Tick==1440) Wait(Tick-1);
    else Wait(Tick);
    if (Years) assert(V.AtYears());
    else if (Shore) assert(V.AtShore() && V.Answered==Echo && V.Knocked==(Signal && Tick>156));
    else assert(Split ? V.AtApart() && !V.WantsFriend():V.AtWave() && V.Rhythm==(Beat && Tick>198));
    N.Clock=V.Clock;N.T=V.T;
    const auto Lens=S::Camera(N);
    std::printf("%f %f %f %f %f %f %f %d\n",Lens.Eye.X,Lens.Eye.Y,Lens.Eye.Z,
        Lens.Target.X,Lens.Target.Y,Lens.Target.Z,Lens.Fov,Lens.Cut);
    for (int I:Parts)
    {
        const auto M=S::Position(N,I);
        const auto Scale=I<X::Splash || I>=X::Yard ? PosadkaFirst::Point{1.,1.,1.}:PosadkaWave::Surface(V,I-X::Splash).Size;
        std::printf("%f %f %f %f %f %f %d %f %f %f\n",M.P.X,M.P.Y,M.P.Z,M.Yaw,M.Pitch,M.Roll,
            int(S::Visible(N,I)),Scale.X,Scale.Y,Scale.Z);
    }
    Cast Actors(argv[1],argv[2]);
    for (auto* Actor:{&Actors.Writer,&Actors.Pilot})
    {
        auto& Body=Actor->Parts[PosadkaRig::Body];
        PosadkaBridgeSoles::BindSoles(Body,Body,PosadkaBridgeSoles::Amount(V));
    }
    Actors.Place(N,false,Out);Actors.Place(N,true,Out);
    for (auto M:{S::Writer(N),S::Partner(N)})
        std::printf("%f %f %f %f\n",M.X,M.Y,M.Z,M.Yaw);
    for (int I=Years ? X::DawnLight:X::FinalLight;I<int(S::Lights(N).size());++I)
    {
        const auto L=S::Lights(N)[I];
        const auto M=S::LightPosition(N,I);
        std::printf("%f %f %f %f %f %f %f\n",M.X,M.Y,M.Z,L.R,L.G,L.B,S::Output(N,I));
    }
}
