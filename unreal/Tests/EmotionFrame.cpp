// c++ -std=c++20 -O2 -UNDEBUG Tests/EmotionFrame.cpp -o EmotionFrame
// EmotionFrame utug.rig utug neutral face.bin
#include "../Source/Posadka35/PosadkaDelivery.h"
#include "../Source/Posadka35/PosadkaFingers.h"
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
#include "AttachedEyes.h"
#include "../Source/Posadka35/PosadkaEscapeFace.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <iostream>

int main(int argc,char** argv)
{
    using namespace PosadkaRig;
    if (argc!=5 && argc!=6) return 2;
    const std::string_view Who=argv[2],Name=argv[3];
    const bool Utug=Who=="utug",Before=Name=="before";
    if (!Utug && Who!="hero") return 2;
    PosadkaFace::Cue Cue;
    float Time=0,BlinkWeight=0;
    const bool Take=Name=="take";
    if (Take!=(argc==6)) return 2;
    if (Take)
    {
        int Frame=0;
        if (!(std::cin>>Frame) || Frame<0 || Frame>=100) return 2;
        Time=2.f+Frame/20.f;
        Cue=PosadkaFace::Recording(Utug,true,Time);
    }
    else if (Name=="bridge-catch")
    {
        using namespace PosadkaReunion;
        Situation S{true,false,false,false,false,false,false,true,232.,Place::Bridge,true};
        Life L;
        for (int I=0;I<90*60;++I) L.Tick(1./60.,S,0);
        const Activity Sleeve{S,3,.5};
        S.Clear=S.Switched=true;
        L.Tick(0.,S,0,&Sleeve);
        auto Shot=L.Now();
        if (!Shot.Pair || Shot.Utug || Shot.Detail!=Aside::BridgeCatch || Shot.Beat!=3 || Shot.Entry!=.5) return 2;
        if (!(std::cin>>Shot.Seconds) || !(Shot.Seconds>=0. && Shot.Seconds<Shot.Duration())) return 2;
        Cue=PosadkaFace::Exchange(Shot,!Utug,Utug);
    }
    else if (Name=="station-clock" || Name=="wet-shoes" || Name=="shop-treat" || Name=="garage-jack" || Name=="station-ticket")
    {
        using namespace PosadkaReunion;
        const bool Rain=Name=="wet-shoes",Shop=Name=="shop-treat",Jack=Name=="garage-jack",Ticket=Name=="station-ticket";
        Situation S{true,false,false,false,Jack || Ticket,Rain,false,true,232.,Shop ? Place::Shop:(Rain || Jack) ? Place::Garage:Place::Station};
        S.FreeCity=Shop || Jack || Ticket;
        Life L;
        for (int I=0;I<90*60;++I) L.Tick(1./60.,S,0);
        S.Clear=S.Switched=true;
        const Activity Watch{S,0,.5};
        L.Tick(0.,S,Jack ? 2:Shop ? 1:Rain ? 7:0,Ticket ? &Watch:nullptr);
        auto Shot=L.Now();
        if (Shot.Detail!=(Ticket ? Aside::StationTicket:Jack ? Aside::GarageJack:Shop ? Aside::ShopTreat:Rain ? Aside::WetShoes:Aside::StationClock)) return 2;
        if (!(std::cin>>Shot.Seconds) || !(Shot.Seconds>=0. && Shot.Seconds<6.)) return 2;
        Cue=PosadkaFace::Exchange(Shot,Shot.Utug==Utug,Utug);
    }
    else if (Name=="escape")
    {
        int Id=0;
        PosadkaEscape::Run V;
        if (!(std::cin>>Id>>V.Time) || Id<0 || Id>int(PosadkaEscape::Event::Arrive) ||
            !(V.Time>=0. && V.Time<PosadkaEscape::DurationMs*.001)) return 2;
        V.Playing=static_cast<PosadkaEscape::Event>(Id);
        Cue=PosadkaEscape::Expression(V,Utug);
    }
    else if (Name=="garage")
    {
        PosadkaReunion::Situation S;
        S.Clear=S.Utug=S.Night=S.ByCar=true;
        S.Near=PosadkaReunion::Place::Garage;
        S.Gap=232.;
        auto Shot=PosadkaReunion::Choose(S,2);
        if (!(std::cin>>Shot.Seconds) || Shot.Seconds<0 || Shot.Seconds>=6) return 2;
        Cue=PosadkaFace::Exchange(Shot,Utug,Utug);
    }
    else if (Name=="smile") Cue={.7f,0,.24f,.1f};
    else if (Name=="concern") Cue={0,.92f,-.68f,.15f};
    else if (Name=="line") Cue={.03f,.08f,.22f,.03f,.6f,.36f};
    else if (Name=="impact")
    {
        if (!(std::cin>>Cue.Tension>>Cue.Brow>>Cue.Squint) ||
            !(Cue.Tension>=0 && Cue.Tension<=1 && std::abs(Cue.Brow)<=1 && Cue.Squint>=0 && Cue.Squint<=1)) return 2;
    }
    else if (Name!="neutral" && !Before) return 2;

    std::ifstream File(argv[1],std::ios::binary);
    std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(File),{}};
    Model Rig;
    if (!Rig.Load(Bytes.data(),Bytes.size()) || PosadkaUtug::IsWitness(Rig)!=Utug) return 3;
    if (!Utug && (!PosadkaPortrait::Fit(Rig) || !PosadkaScalp::Fit(Rig))) return 4;
    if (!Before && !PosadkaOral::Fit(Rig,Utug)) return 7;
    const auto& Bind=Rig.Parts[Face];
    Section Local=Bind;
    if (!Before)
    {
        PosadkaFace::Patch Patch;
        Patch.Prepare(Bind,Utug);
        if (!Patch.Apply(Local,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round)) return 5;
        assert(!Patch.Apply(Local,Cue.Smile,Cue.Tension,Cue.Jaw,Cue.Round) && Bind.Index==Local.Index);
    }
    float Bones[27*12];
    for (int I=0;I<27;++I) std::memcpy(Bones+I*12,Identity.M,sizeof(Identity.M));
    if (Name=="escape")
    {
        PosadkaDuoPose::Layer Layer;
        PosadkaFace::SeatEyes(Layer,Cue,Utug,0);
        Layer.Gaze(Rig,Bones,0);
        AttachEyes(Bones,Rig);
    }
    if (Take)
    {
        std::ifstream GaitFile(argv[5],std::ios::binary);
        const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(GaitFile),{}};
        PosadkaGait::Library Gait;
        if (!Gait.Load(Data.data(),Data.size())) return 8;
        BlinkWeight=PosadkaEncore::Pose(Utug,Time,Gait,Rig,Bones);
        AttachEyes(Bones,Rig);
    }
    const PosadkaEncore::Fingers Digits(Utug,Time,Take ? Bones:nullptr);
    std::ofstream Out(argv[4],std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    Out.write("WALK",4);
    float Max=0;
    for (int I=0;I<LayerCount;++I)
    {
        const auto& Part=I==Face ? Local:Rig.Parts[I];
        Skin(Part,Bones,Cue.Lids(BlinkWeight),[&](size_t K,Vec P,Vec N,Vec T)
        {
            const auto& V=Rig.Parts[I].Rest[K];
            if (Take && I==Body) Digits.Apply(V,P,&N,&T);
            if (I==Face || I==Hair)
            {
                Vec Shift{};
                PosadkaFace::Brow(V,Shift,Cue.Brow,Utug);
                P=P+PosadkaFirst::Get(Bones,4).Rotate({-Shift.Y,Shift.Z,Shift.X}).UE();
            }
            if (I==Teeth) PosadkaFirst::Mouth(Utug,{Cue.Jaw,Cue.Round},Bones,V,P,K,true);
            assert(P.Valid(270) && std::abs(N.Size2()-1)<.001f && std::abs(N.Dot(T))<.001f);
            const float Delta=std::sqrt((P+V.P.UE(-100)).Size2())*10;
            if (I==Face) Max=std::max(Max,Delta);
            if (!Take && (Before || I==Body || (I==Eyes && Name!="escape") || I==Glasses)) assert(Delta<.001f);
            Out.write(reinterpret_cast<const char*>(&P),sizeof(P));
            Out.write(reinterpret_cast<const char*>(&N),sizeof(N));
        });
    }
    if (Take) assert(Max<260.f);
    // На границе паузы Царёв плавно возвращает бровь и губы в покой.
    // Для почти нулевой команды проверяем уменьшение смещения вместе с ней.
    else if (Name=="shop-treat" && !Utug && Cue!=PosadkaFace::Cue{})
    {
        const float Strength=std::max({std::abs(Cue.Brow),Cue.Smile,Cue.Jaw,Cue.Round,Cue.Squint,Cue.Tension});
        assert(Max<20.f && Max>.1f*std::min(1.f,Strength/.08f));
        if (Strength<.02f) assert(Max<.5f);
    }
    else assert(Max<20.f && ((Max>.1f)==(!Before && (Utug || Cue!=PosadkaFace::Cue{}))));
    std::printf("%s,%s,%.4f\n",argv[2],argv[3],Max);
}
