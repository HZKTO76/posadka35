// №73. Сходимость глаз, стыки фаз и расстояние до уха в системе головы P35H.
// Флаг --measure позволяет снять те же метрики до изменения постановки.
#include "StarletCast.h"
#include "ApronReview.h"

namespace
{
using namespace PosadkaApron;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
float Degrees(Vec U,Vec V)
{
    return std::atan2(std::sqrt(PosadkaReunion::Gesture::Cross(U,V).Size2()),U.Dot(V))*57.29578f;
}
struct Sample
{
    Vec Head,Chest,Eye[2],Wrist[2];
};

void Visit(const StarletReview::Cast& Actors,int Hz,int Plan,bool Measure)
{
    auto N=ApronReview::Start(Plan);
    const auto& Rig=Actors.Writer;
    const auto& V=N.Apron;
    auto Hand=Rig.Parts[PosadkaRig::Body].Rest;
    std::erase_if(Hand,[](const auto& U){return U.P.Y>.87f || U.P.X<.09f;});
    assert(!Hand.empty());
    Sample Last{};
    int Count=0,Signal=0,Gate=0,Listening=0,Wind=0,Loss=0;
    float HeadRate=0,EyeRate=0,ChestRate=0,WristRate=0,LampError=0,SignError=0;
    float Gap=0,Clear=1,Grief=0,Shut=0,Voice=0;
    for (int I=0;I<ApronReview::Length*Hz;++I)
    {
        StarletReview::Bones B{};
        const auto Cue=Face(V,false);
        const float Lids=Cue.Lids(Pose(V,false,Actors.Gait,Rig,B.data()));
        assert(Lids>=0 && Lids<=1 && Cue.Smile==0 && (!Cue.Jaw || Speaking(V)));
        for (float F:B) assert(std::isfinite(F));
        Sample Now{};
        const auto H=Get(B.data(),4);
        Now.Head=H.Rotate({0,0,1});
        Now.Chest=Get(B.data(),2).Rotate({0,0,1});
        if (Count)
        {
            HeadRate=std::max(HeadRate,Hz*Degrees(Now.Head,Last.Head));
            ChestRate=std::max(ChestRate,Hz*Degrees(Now.Chest,Last.Chest));
        }
        for (int J=0;J<2;++J)
        {
            const auto E=Get(B.data(),25+J);
            const auto C=Rig.Centers[J];
            assert((E.Point(C)+C*(-1)).Size2()<1.e-10f);
            Now.Eye[J]=H.Rotate(E.Rotate({0,0,1})).UE();
            const auto Error=[&](Site Point)
            {
                const Vec Target{float(Point.X),float(Point.Y),float(Point.Z)};
                return Degrees(Now.Eye[J],Target+H.Point(C).UE(-100));
            };
            if (V.Window())
            {
                LampError=std::max(LampError,Error(Place(V,Lamp)));
                ++Signal;
            }
            if (V.Now==Phase::Guide || (V.Now==Phase::Turn && Visible(V,GuideLamp)))
            {
                SignError=std::max(SignError,Error(Place(V,V.Now==Phase::Guide ? Pointer:GuideLamp)));
                ++Gate;
            }
            Now.Wrist[J]=Get(B.data(),7+4*J).Point({J ? -.1803f:.1803f,.838f,-.005f});
            if (Count)
            {
                EyeRate=std::max(EyeRate,Hz*Degrees(Now.Eye[J],Last.Eye[J]));
                WristRate=std::max(WristRate,Hz*std::sqrt((Now.Wrist[J]+Last.Wrist[J]*(-1)).Size2()));
            }
        }
        // Край левого уха на подогнанной модели. Считаем по коже ладони,
        // а не по центру запястья, который остаётся ниже чашки наушников.
        const bool Resting=(V.Now==Phase::Cut && V.T>2.3 && V.T<4.2) ||
                           (V.Now==Phase::Call && V.T>5.8 && V.T<7.3);
        if ((V.Now==Phase::Cut && V.T>1.21 && V.T<5.42) ||
            (V.Now==Phase::Call && V.T>4.87 && V.T<9.42))
        {
            const Vec Ear=H.Point({.096f,1.653f,.039f});
            float Nearest=1;
            for (const auto& U:Hand)
            {
                const Vec D=PosadkaRig::Bone(B.data(),U).Point(U.P)+Ear*(-1);
                Nearest=std::min(Nearest,D.Size2());
                const auto Y=D.Dot(H.Rotate({0,1,0})),Z=D.Dot(H.Rotate({0,0,1}));
                if (std::abs(Y)<.036f && std::abs(Z)<.042f)
                    Clear=std::min(Clear,D.Dot(H.Rotate({1,0,0})));
            }
            if (Resting)
            {
                Gap=std::max(Gap,std::sqrt(Nearest));
                ++Listening;
            }
        }
        if (V.Now==Phase::Call && V.T>7.55)
        {
            ++Loss;Grief=std::max(Grief,Cue.Downturn);
        }
        if (V.Now==Phase::After && V.Part()==3)
        {
            ++Wind;Shut=std::max(Shut,Lids);
            assert(!V.Audible() && !Cue.Jaw);
        }
        if (V.Now==Phase::After && V.Part()==4) Voice=std::max(Voice,Cue.Jaw);
        ++Count;
        Last=Now;
        ApronReview::Next(N,Plan,I*(120/Hz),Hz);
    }
    assert(V.Ready() && Signal && Gate && Listening && Loss && Wind && Shut>.95f && Voice>.2f);
    std::printf("%d,%d,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n",
        Hz,Plan,Count,HeadRate,EyeRate,ChestRate,WristRate,LampError,SignError,100*Gap,100*Clear,Grief,Shut,Voice);
    std::fflush(stdout);
    if (!Measure)
    {
        assert(HeadRate<220 && EyeRate<300 && ChestRate<120 && WristRate<4.);
        assert(LampError<4.f && SignError<1.f && Grief>.35f);
        assert(Gap<.037f && Clear>.003f && Clear<.035f);
    }
}
}
int main(int argc,char** argv)
{
    if (argc!=3 && !(argc==4 && std::string_view(argv[3])=="--measure")) return 2;
    const StarletReview::Cast R(argv[1],argv[2]);
    std::puts("hz,plan,poses,head_deg_s,eye_deg_s,chest_deg_s,wrist_m_s,lamp_deg,sign_deg,ear_cm,ear_plane_cm,downturn,closed,final_jaw");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3,4}) Visit(R,Hz,Plan,argc==4);
}
