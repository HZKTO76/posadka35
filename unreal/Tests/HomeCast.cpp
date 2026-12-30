// №34. Положение актёров, опора и видимость на сетках P35H.
// Из unreal/: HomeCast Content/PosadkaData путь_к_данным_Утюга
#include "StarletCast.h"
#include "PosadkaHomeStage.h"

namespace
{
using namespace PosadkaHome;
using StarletReview::Cast;
using StarletReview::Bones;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;

Vec World(PosadkaFirst::Mark M,Vec P)
{
    const float A=M.Yaw*.01745329252f,C=std::cos(A),S=std::sin(A);
    return {M.X+100*(S*P.X+C*P.Z),M.Y+100*(S*P.Z-C*P.X),M.Z+100*P.Y};
}

struct Bounds
{
    float Bottom=1000.f,Inner=1000.f,Eye=1.e8f;
    float Head=1000.f,Sill=1000.f;
    Vec Nose{};
    Bones Matrices{};
};

Bounds Measure(const Scene& V,bool Friend,const Cast& Actors,bool Skin)
{
    const auto M=Where(Friend);
    const auto& Model=Friend ? Actors.Pilot:Actors.Writer;
    const auto F=Face(V,Friend);
    Bounds Box;
    auto& B=Box.Matrices;
    const float Blink=Pose(V,Friend,Actors.Gait,Model,B.data());
    assert(Blink>=0 && F.Lids(Blink)<=1.f && F.Smile>=0.f && F.Smile<=1.f && F.Jaw>=0 && F.Jaw<=1.);
    for (const auto K:B) assert(std::isfinite(K));
    const auto Head=Get(B.data(),4);
    Box.Nose=World(M,Head.Point({0,1.64f,.12f}));
    if (!Skin) return Box;
    const auto C=Camera(V);
    const Vec At{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Centre=Head.Point({0,1.65f,.024f});
    for (const auto& Vertex:Model.Parts[PosadkaRig::Body].Rest)
    {
        const auto P=PosadkaRig::Bone(B.data(),Vertex).Point(Vertex.P);
        const auto W=World(M,P);
        // Расстояние до закрытого параллелепипеда доски с запасом на скругление.
        const float DX=std::max(0.f,std::abs(W.X)-25.f);
        const float DY=std::max(0.f,std::abs(W.Y)-80.f);
        const float DZ=std::max({0.f,W.Z-105.f,100.8f-W.Z});
        Box.Sill=std::min(Box.Sill,DX*DX+DY*DY+DZ*DZ);
        Box.Bottom=std::min(Box.Bottom,W.Z);
        Box.Inner=std::min(Box.Inner,Friend ? W.Y:-W.Y);
        Box.Eye=std::min(Box.Eye,(W+At*(-1)).Size2());
        if (Vertex.P.Y<.83f && Vertex.P.Y>.57f && std::abs(Vertex.P.X)>.08f)
            Box.Head=std::min(Box.Head,(P+Centre*(-1)).Size2());
    }
    Box.Eye=std::sqrt(Box.Eye);
    Box.Sill=std::sqrt(Box.Sill);
    Box.Head=std::sqrt(Box.Head)*100;
    return Box;
}

float Framing(const Scene& V,Vec P)
{
    const auto C=Camera(V);
    const Vec Eye{float(C.Eye.X),float(C.Eye.Y),float(C.Eye.Z)};
    const Vec Aim{float(C.Target.X),float(C.Target.Y),float(C.Target.Z)};
    const Vec F=(Aim+Eye*(-1)).Unit(),Right=Vec{-F.Y,F.X,0}.Unit();
    const auto Up=PosadkaReunion::Gesture::Cross(F,Right);
    const auto R=P+Eye*(-1);
    const float D=R.Dot(F)*std::tan(float(C.Fov)*.00872664626f);
    if (D<=0) return 100.f;
    return std::max(std::abs(R.Dot(Right)),std::abs(R.Dot(Up))*2.39f)/D;
}
}

namespace
{
struct Sample
{
    Bones Writer,Partner;
    PosadkaFace::Cue F,U;
    PosadkaFirst::Shot C;
    Phase Part;
    double T;
};
struct Counts
{
    int Poses=0,Skins=0,Writer=0,Mate=0;
    unsigned Shots=0;
    float Gap=1000,Lens=1000,Sill=1000,Floor=1000,Frame=0;
};

void Rehearse(int Plan,bool Rescue,const Cast& Actors,Counts& Totals)
{
    Reading Book;
    while (Book.Page<34)
    {
        const int N=Book.Page;
        int Pick=1;
        if (Rescue)
        {
            if (N==7 || N==8 || N==11 || N==19 || N==20) Pick=3;
            if (N==12 || N==18) Pick=2;
        }
        assert(Book.Record(Pick,true));
    }
    assert(Book.FireLead()==Rescue && Plan<=Book.OptionsNow().Count());
    std::vector<Sample> Ref;
    for (int Hz:{30,60,120})
    {
        Scene V;
        V.Begin(Book,Rescue ? 2:1);
        int Attempt=0,Mistakes=0,Frame=0,SampleNo=0;
        for (int I=0;;++I)
        {
            assert(I<Hz*56);
            const auto Part=V.Now;
            assert(V.Active() && std::abs(V.T-Frame/double(Hz))<1.e-6);
            // Положение костей и мимика совпадают на общих отсчётах.
            // Поверхность проверяем при 120 Гц, чтобы не пропустить кисть
            // на середине движения, в том числе между кадрами CSV.
            const bool Skin=Hz==120;
            const auto A=Measure(V,false,Actors,Skin),B=Measure(V,true,Actors,Skin);
            const auto F=Face(V,false),U=Face(V,true);
            const auto C=Camera(V);
            assert(!F.Jaw || V.Speaker()==Role::Tsarev);
            assert(!U.Jaw || V.Speaker()==Role::Utug);
            Totals.Poses+=2;
            if (Frame%(Hz/30)==0)
            {
                if (Hz==30) Ref.push_back({A.Matrices,B.Matrices,F,U,C,Part,V.T});
                const auto& P=Ref.at(SampleNo++);
                assert(P.Part==Part && P.T==V.T);
                assert(P.Writer==A.Matrices && P.Partner==B.Matrices && P.F==F && P.U==U);
                assert(C.Cut==P.C.Cut && C.Fov==P.C.Fov && C.Eye.X==P.C.Eye.X && C.Eye.Y==P.C.Eye.Y &&
                       C.Eye.Z==P.C.Eye.Z && C.Target.X==P.C.Target.X && C.Target.Y==P.C.Target.Y && C.Target.Z==P.C.Target.Z);
            }
            if (Skin)
            {
                Totals.Skins+=2;
                assert(A.Bottom<3.f && B.Bottom<3.f && A.Head>14.f && B.Head>14.f);
                Totals.Writer+=F.Jaw>.1f;
                Totals.Mate+=U.Jaw>.1f;
                const float Front=Framing(V,A.Nose),Mate=Framing(V,B.Nose);
                float Focus=0.f;
                switch (C.Cut)
                {
                case 80:case 84:case 92:Focus=std::max(Front,Mate);break;
                case 81:case 90:Focus=Front;break;
                case 82:case 88:case 89:Focus=Mate;break;
                case 83:Focus=std::max(Framing(V,{-15,-15,105}),Framing(V,{-15,15,105}));break;
                case 85:Focus=std::max(Framing(V,{4,-17,114}),Framing(V,{4,17,114}));break;
                case 86:Focus=Framing(V,{19,94,135});break;
                case 87:Focus=std::max(Framing(V,{-11,38.7f,105}),Framing(V,{-10,22,106}));break;
                case 91:Focus=Framing(V,{8,119,143});break;
                default:assert(false);
                }
                Totals.Shots|=1u<<(C.Cut-80);
                Totals.Frame=std::max(Focus,Totals.Frame);
                Totals.Gap=std::min(Totals.Gap,A.Inner+B.Inner);
                Totals.Lens=std::min({A.Eye,B.Eye,Totals.Lens});
                Totals.Sill=std::min({A.Sill,B.Sill,Totals.Sill});
                Totals.Floor=std::min({A.Bottom,B.Bottom,Totals.Floor});
                if (Frame%12==0)
                    std::printf("%d,%d,%d,%.4f,%d,%.3f,%.3f,%.4f,%.4f,%.4f,%.4f,%.2f,%.2f,%.2f,%.2f\n",
                        Plan,Rescue,int(Part),V.T,C.Cut,F.Jaw,U.Jaw,Front,Mate,Focus,std::min(A.Bottom,B.Bottom),
                        A.Inner+B.Inner,std::min(A.Eye,B.Eye),std::min(A.Head,B.Head),std::min(A.Sill,B.Sill));
            }
            // Каждый дубль содержит ранний ввод и успешный повтор. Вариант
            // с записью дополнительно проигрывает ошибку сверки номера.
            int Pick=0;
            bool Act=false;
            if (Part==Phase::Plan && Frame==3*Hz) Pick=Plan;
            if (Part==Phase::Listen)
            {
                const int Target=Attempt ? (Foley::CueMs(V.Cue())*30+500)/1000:15;
                Act=Frame==Target*(Hz/30);
                if (Act) ++Attempt;
            }
            if (Part==Phase::Match && Frame==2*Hz) Pick=Mistakes++ ? 2:1;
            if (Part==Phase::Miss && Frame==2*Hz) Act=true;
            if (Part==Phase::Review && Frame==2*Hz) break;
            V.Step(1./Hz,Pick,Act);
            Frame=Part==V.Now ? Frame+1:0;
        }
        assert(V.Confirm() && Attempt==(Plan==3 ? 3:2) && V.Choice==Plan);
        assert(std::size_t(SampleNo)==Ref.size());
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Cast Actors(argv[1],argv[2]);
    Counts Totals;
    std::puts("plan,rescue,phase,sec,cut,tsarev_jaw,utug_jaw,tsarev_frame,utug_frame,focus,floor_cm,gap_cm,lens_cm,palm_cm,sill_cm");
    for (bool Rescue:{false,true})
        for (int Pick=1;Pick<=(Rescue ? 3:2);++Pick) Rehearse(Pick,Rescue,Actors,Totals);
    std::fprintf(stderr,"HomeCast: %d poses, %d body skins, shots %x, gap %.2f cm, lens %.2f cm, "
        "sill %.2f cm, floor %.4f cm, max frame %.4f\n",
        Totals.Poses,Totals.Skins,Totals.Shots,Totals.Gap,Totals.Lens,Totals.Sill,Totals.Floor,Totals.Frame);
    assert(Totals.Shots==0x1fff && Totals.Writer>30 && Totals.Mate>30);
    assert(Totals.Gap>7.f && Totals.Lens>12.f && Totals.Sill>.1f && Totals.Floor>-.001f);
    assert(Totals.Frame<.98f);
}
