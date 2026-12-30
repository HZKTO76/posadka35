// c++ -std=c++20 -O2 -UNDEBUG Tests/RescueSignal.cpp -o RescueSignal
// ./RescueSignal [Content/PosadkaData/runtime/kasper_melange.rig]
// Проекция в активную область 2,39:1, без проверки перекрытий.
#include "../Source/Posadka35/PosadkaRescuePose.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string_view>

namespace
{
using namespace PosadkaStory;
using namespace PosadkaStory::Rescue;

void Choices()
{
    Signal S;
    int Paths=0,Rescues=0;
    for (int Path:{0,1,2,3}) // заказ, копия, ДК, ДК со сверкой
    for (auto Driver:{Hero::Tsarev,Hero::Utyug}) for (auto H:{Hero::Tsarev,Hero::Utyug})
    for (auto Mix:{Job::Missed,Job::Kept,Job::Broken})
    for (auto Keys:{Job::Missed,Job::Kept,Job::Broken})
    for (bool Negative:{false,true}) for (bool Together:{false,true})
    for (bool Caught:{false,true}) for (int Pick:{1,2})
    {
        const bool Receipt=Path==1;
        if (Negative && !(Path>=2 && Together && Caught)) continue;
        Campaign C;
        C.Film=Path>=2; C.Compared=Path==3; C.StationDriver=Driver; C.Negative=Negative;
        C.Place=Stop::Square; C.Mode=Phase::Choice; C.Lead=H;
        C.Mix=Mix; C.Keys=Keys; C.Receipt=Receipt; C.Together=Together; C.Caught=Caught;
        assert(C.Advance(.01,{.Pick=Pick}));
        const bool Allowed=Receipt && Together && !Caught && Pick==2 && Mix==Job::Broken && Keys==Job::Missed;
        const auto Saved=C.Encode();
        const auto End=C.Final;
        ++Paths;
        Rescues+=Allowed;
        if (Allowed) assert(End==Ending::Premiere);
        Campaign Copy;
        assert(Copy.Decode(Saved.data(),Saved.size()) && Copy.Mode==Phase::Finished);
        assert(!Copy.Advance(.01,{.Press=true}));
        for (auto* Route:{&C,&Copy})
        {
            auto& R=*Route;
            R.Time=8.5;
            S.Tick(R,true);
            assert(S.Called==Allowed && bool(S.Prompt(R))==Allowed);
            R.Time=12.;
            S.Tick(R,false);
            assert(Insert(R)==Allowed);
            const auto* Original=CurrentLine(R).Words;
            assert((std::string_view(S.Reply(R,Original))!=Original)==Allowed);
            assert(!R.Advance(.01,{.Skip=true}) && R.Mode==Phase::Finished);
            S.Tick(R,true);
            assert(!S.Called && !Insert(R) && !S.Prompt(R));
            assert(!R.Advance(.01,{.Press=true}));
            S.Tick(R,false);
            assert(!S.Called && R.Encode()==Saved && R.Final==End);
        }
    }
    assert(Paths==1296 && Rescues==4);
}

float Margin(const Lens& L,Vec P)
{
    const auto F=(L.Aim+L.Eye*(-1)).Unit(),D=P+L.Eye*(-1);
    const auto X=Cross({0,0,1},F).Unit(),Y=Cross(F,X);
    assert(D.Dot(F)>0.f);
    const float Scale=960.f/(std::tan(L.Fov*std::numbers::pi_v<float>/360)*D.Dot(F));
    return std::min(960.f-Scale*std::abs(D.Dot(X)),960.f/2.39f-Scale*std::abs(D.Dot(Y)));
}

void Sweep(int Hz,bool Called,const PosadkaRig::Model& Rig)
{
    Campaign C;
    C.Place=Stop::End; C.Mode=Phase::Scene; C.Final=Ending::Premiere;
    C.Together=C.Receipt=C.Live=true; C.Mix=Job::Broken;
    const auto Saved=C.Encode();
    Signal S;
    int Count[3]{},Prompts=0;
    float Safe[3]={960,960,960};
    for (int I=8*Hz;I<=16*Hz;++I)
    {
        const double T=C.Time=double(I)/Hz;
        const bool Last=I==23*Hz/2-1;
        S.Tick(C,(Called && Last) || I==17*Hz/2-1 || T==11.5);
        Prompts+=S.Prompt(C)!=nullptr;
        assert(S.Called==(Called && I>=23*Hz/2-1));
        assert(Insert(C)==(T>=12. && T<16.));
        const char* Text=CurrentLine(C).Words;
        const std::string_view Reply=S.Reply(C,Text);
        if (Called && Insert(C)) assert(Reply==(T<13.66 ? "Вижу, Царёв. Красный!" : "Грома снял. Допевай!"));
        else assert(Reply==Text);
        if (!Insert(C)) continue;
        const auto L=Camera(T,S.Called);
        const int K=L.Cut;
        assert(K==(T<(Called ? 12.82:12.64) ? 0:T<14.05 ? 1:2));
        ++Count[K];
        const auto Check=[&](Vec P){ Safe[K]=std::min(Safe[K],Margin(L,P)); };
        if (K==1) { Check(Knob(T)); continue; }
        float Bones[27*12];
        const auto Blink=Pose(Rig,Bones,T,Called);
        PosadkaRig::Transform Head;
        std::memcpy(Head.M,Bones+4*12,sizeof(Head.M));
        for (const auto& Eye:Rig.Centers) Check(Head.Point(Eye).UE(100));
        Check(Head.Point({0,1.58f,.159f}).UE(100));
        const auto& Face=Rig.Parts[PosadkaRig::Face];
        const auto Reaction=Expression::At(T,Called);
        PosadkaRig::Skin(Face,Bones,Blink,[&](size_t J,Vec P,Vec,Vec)
        {
            const auto& V=Face.Rest[J];
            if (V.P.Y<1.55f || V.P.Y>1.68f || V.P.Z<.13f || std::abs(V.P.X)>.052f) return;
            Reaction.Apply(V,P,true,Head);
            Check(P);
        });
    }
    assert(Prompts==3*Hz && C.Encode()==Saved);
    C.Time=8.5;
    S.Tick(C,false);
    assert(!S.Called && S.Prompt(C));
    for (int K=0;K<3;++K)
    {
        std::printf("%d,%d,%d,%d,%.2f\n",Hz,int(Called),K,Count[K],Safe[K]);
        assert(Count[K]>0 && Safe[K]>8.f);
    }
}
}

int main(int argc,char** argv)
{
    assert(argc<=2);
    Choices();
    PosadkaRig::Model Rig;
    if (argc==2)
    {
        std::ifstream F(argv[1],std::ios::binary);
        const std::vector<uint8_t> Bytes{std::istreambuf_iterator<char>(F),{}};
        assert(F && Rig.Load(Bytes.data(),Bytes.size()));
    }
    else
    {
        Rig.Centers[0]={.026212f,1.66009f,.13448f};
        Rig.Centers[1]={-.027009f,1.660527f,.133776f};
    }
    std::puts("hz,called,cut,frames,margin_px");
    for (int Hz:{30,60,120}) for (bool Called:{false,true}) Sweep(Hz,Called,Rig);
}
