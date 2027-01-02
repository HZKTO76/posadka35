// №37. Сравнение осей глаз в двух планах. Матрицы P35H и данные кассового чека.
#include "PosadkaWarmStage.h"
#include "PosadkaWarmKasper.h"
#include "WarmReview.h"
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <numbers>

namespace
{
namespace W=PosadkaWarm;
namespace fs=std::filesystem;
using PosadkaRig::Vec;
using PosadkaReunion::Gesture::Get;
using PosadkaRig::Model;
using Bones=std::array<float,27*12>;
constexpr float Degrees=180.f/std::numbers::pi_v<float>;

template<class T> void Load(T& M,const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    const std::vector<uint8_t> Data{std::istreambuf_iterator<char>(In),{}};
    assert(In && M.Load(Data.data(),Data.size()));
}

Vec Rotate(PosadkaFirst::Mark Mark,Vec P)
{
    const float R=Mark.Yaw/Degrees,C=std::cos(R),S=std::sin(R);
    const auto Q=P.UE();
    return {C*Q.X-S*Q.Y,S*Q.X+C*Q.Y,Q.Z};
}

Vec World(PosadkaFirst::Mark Mark,Vec P)
{
    return Vec{Mark.X,Mark.Y,Mark.Z}*.01f+Rotate(Mark,P);
}

struct Sight
{
    Vec At,Aim{};
    // У друзей зрачки в системе головы. У Каспера модель уже перенесла глаза вместе с головой.
    Sight(PosadkaFirst::Mark M,const Model& Rig,const Bones& B,bool Guest=false)
    {
        const auto Head=Get(B.data(),4);
        At=World(M,Head.Point((Rig.Centers[0]+Rig.Centers[1])*.5f));
        for (int I=0;I<2;++I)
        {
            const auto Eye=Get(B.data(),25+I);
            const auto& Both=Rig.Parts[PosadkaRig::Eyes].Rest;
            const auto Pole=Both[I*Both.size()/2].P+Rig.Centers[I]*(-1.f);
            const auto Ray=Guest ? Eye.Rotate(Pole.Unit()):Head.Rotate(Eye.Rotate({0,0,1}));
            Aim=Aim+Rotate(M,Ray);
        }
        Aim=Aim.Unit();
    }
    float Error(Vec Point) const
    {
        const auto To=(Point+At*(-1)).Unit();
        return Degrees*std::atan2(std::sqrt(PosadkaReunion::Gesture::Cross(Aim,To).Size2()),Aim.Dot(To));
    }
};
struct Actors
{
    Model Writer,Friend,Guest;
    PosadkaGait::Library Gait;
    std::vector<PosadkaRig::Vertex> Hand;
    Actors(const fs::path& Rig,const fs::path& U,const fs::path& K)
    {
        Load(Writer,Rig/"runtime/hero.rig");
        Load(Friend,U/"runtime/utug.rig");
        Load(Guest,K/"runtime/kasper_melange.rig");
        Load(Gait,Rig/"runtime/hero.gait");
        assert(PosadkaKasper::FitTongue(Guest));
        for (const auto& Vertex:Writer.Parts[PosadkaRig::Body].Rest)
        {
            const int I=Vertex.Joint[0];
            if (I==11 || I==12 || I==22 || I==24) Hand.push_back(Vertex);
        }
        assert(!Hand.empty());
    }
};

// Задний ряд шеи, пересекающий отметку 159 см. Сравниваем нормаль
// каждого треугольника с его исходной ориентацией в осях грудной клетки.
struct Nape
{
    std::vector<std::array<int,3>> Row;
    float Stretch=0.f;
    int Flipped=0;
    explicit Nape(const Model& Rig)
    {
        const auto& S=Rig.Parts[PosadkaRig::Face];
        for (size_t I=0;I<S.Index.size();I+=3)
        {
            const int A=S.Index[I],B=S.Index[I+1],C=S.Index[I+2];
            const Vec X=S.Rest[A].P,Y=S.Rest[B].P,Z=S.Rest[C].P;
            if (std::min({X.Y,Y.Y,Z.Y})<1.59f && std::max({X.Y,Y.Y,Z.Y})>=1.59f &&
                std::max({X.Z,Y.Z,Z.Z})<.045f) Row.push_back({A,B,C});
        }
        assert(!Row.empty());
    }
    void Check(const Model& Rig,const Bones& Z,const W::Acting::Performance& P)
    {
        int Count=0;
        for (const auto& Triangle:Row)
        {
            Vec Rest[3],Live[3];
            for (int I=0;I<3;++I)
            {
                const auto& V=Rig.Parts[PosadkaRig::Face].Rest[Triangle[I]];
                Rest[I]=P.Chest.Point(V.P).UE(100);
                Live[I]=PosadkaRig::Bone(Z.data(),V).Point(V.P).UE(100);
                P.Shape(PosadkaRig::Face,V,Live[I]);
            }
            const auto Edge=[](const Vec* Points,int I){return Points[(I+1)%3]+Points[I]*(-1);};
            const auto Normal=[&](const Vec* Points){return PosadkaReunion::Gesture::Cross(Edge(Points,0),Edge(Points,1));};
            Count+=Normal(Rest).Dot(Normal(Live))<=0.f;
            for (int I=0;I<3;++I)
                Stretch=std::max(Stretch,std::sqrt(Edge(Live,I).Size2()/Edge(Rest,I).Size2()));
        }
        Flipped=std::max(Flipped,Count);
    }
};

// 113. Взгляд на сумму в чеке и возврат к Царёву.
// 114. Ответ друзей, остановка открытой ладони и спад жеста.
// Для обоих планов используется полный ход времени репетиции с 0,00 с.
void Measure(const Actors& A,int Hz,int Plan,bool Before)
{
    auto N=WarmReview::Start(Plan);
    auto& V=N.Warm;
    Nape Neck(A.Guest);
    int Seen=0,Heard=0,Voice=0;
    float Paper=0,AtW=0,AtU=0,AtK=0,Flex=0,Speed=0,Hold=0,Rest=0,Clearance=10;
    Vec Last{};
    for (int Tick=0;Tick<=10*Hz;++Tick)
    {
        if (V.Now==W::Phase::Debt || V.Now==W::Phase::Choose)
        {
            const bool Bill=V.Now==W::Phase::Debt;
            assert(W::Camera(V).Cut==(Bill ? 113:114));
            Bones X{},Y{},Z{};
            const float First=W::Pose(V,false,A.Gait,A.Writer,X.data());
            const float Second=W::Pose(V,true,A.Gait,A.Friend,Y.data());
            const auto P=W::Kasper(A.Guest,V,Z.data());
            Neck.Check(A.Guest,Z,P);
            assert(P.Focused && P.Closed>=0.f && P.Closed<=1.f);
            for (float Blink:{First,Second}) assert(Blink>=0.f && Blink<=1.f);
            for (const auto* B:{&X,&Y,&Z}) for (float F:*B) assert(std::isfinite(F));
            const auto F=W::Face(V,false);
            assert(!P.Face.Smile && !F.Smile && !W::Face(V,true).Jaw);
            if (Bill) { assert(!F.Jaw);Heard+=P.Face.Jaw>.1f; }
            else { assert(!P.Face.Jaw);Voice+=F.Jaw>.1f; }
            const Sight Main(W::Where(false),A.Writer,X),Side(W::Where(true),A.Friend,Y),K(W::Guest,A.Guest,Z,true);
            if (Bill && V.T>=1.1-1.e-6 && V.T<=1.7+1.e-6)
            {
                // Центр термоленты из PosadkaStarlet::Position. Проекция обеих зрительных
                // осей по отдельности должна находиться внутри ширины бумаги (80 мм).
                const Vec Slip{-.05f,.21f,1.0302f};
                Paper=std::max(Paper,K.Error(Slip));
                if (!Before)
                {
                    for (int Eye=0;Eye<2;++Eye)
                    {
                        const auto& Both=A.Guest.Parts[PosadkaRig::Eyes].Rest;
                        const auto& Pole=Both[Eye*Both.size()/2];
                        const auto M=PosadkaRig::Bone(Z.data(),Pole);
                        const auto Centre=A.Guest.Centers[Eye];
                        const auto Ray=Rotate(W::Guest,M.Rotate(Pole.P+Centre*(-1.f)).Unit());
                        const auto Start=World(W::Guest,M.Point(Centre));
                        assert(Ray.Z<-.3f);
                        const auto OnPaper=Start+Ray*((Slip.Z-Start.Z)/Ray.Z);
                        assert((OnPaper+Slip*(-1.f)).Size2()<.04f*.04f);
                    }
                }
            }
            if (!Bill && V.T>=.8-1.e-6 && V.T<=1.8+1.e-6)
            {
                AtW=std::max(AtW,Main.Error(K.At));
                AtU=std::max(AtU,Side.Error(K.At));
                AtK=std::max(AtK,K.Error(Main.At));
            }
            const auto Joint=[&](int I,Vec Bind){return World(W::Where(false),Get(X.data(),I).Point(Bind));};
            const Vec Elbow=Joint(10,{-.1803f,1.093f,-.005f});
            const Vec Wrist=Joint(11,{-.1803f,.838f,-.005f});
            const Vec Palm=Joint(12,{-.1783f,.723f,-.0027f});
            const Vec Fore=Wrist+Elbow*(-1),Hand=Palm+Wrist*(-1);
            Flex=std::max(Flex,Degrees*std::acos(std::clamp(Fore.Unit().Dot(Hand.Unit()),-1.f,1.f)));
            assert(std::abs(std::sqrt(Fore.Size2())-.255f)<.0001f);
            // В пробном варианте кончики пальцев задевали торец столешницы
            // на подъёме и перед опусканием руки. Проверяем каждый кадр.
            if (!Bill)
                for (const auto& Skin:A.Hand)
                {
                    const auto Q=World(W::Where(false),PosadkaRig::Bone(X.data(),Skin).Point(Skin.P));
                    Clearance=std::min(Clearance,std::max({std::abs(Q.X)-.23f,std::abs(Q.Y)-.78f,Q.Z-1.03f,.94f-Q.Z}));
                }
            if (Seen++) Speed=std::max(Speed,Hz*std::sqrt((Wrist+Last*(-1)).Size2()));
            Last=Wrist;
            if (!Bill && std::abs(V.T-1.4)<.00001) Hold=Wrist.Z;
            if (!Bill && std::abs(V.T-3.)<.00001) Rest=Wrist.Z;
        }
        V.Advance(1./Hz,0,false);
    }
    std::printf("%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%zu,%d,%.4f\n",
        Hz,Plan,Seen,Paper,AtW,AtU,AtK,Hold,Rest,Speed,Flex,100*Clearance,Neck.Row.size(),Neck.Flipped,Neck.Stretch);
    std::fflush(stdout);
    assert(Seen==Hz*68/10+1 && Heard>Hz/2 && Voice>Hz/2);
    if (!Before)
    {
        assert(!Neck.Flipped && Neck.Stretch<1.35f);
        assert(Paper<.1f && AtW<1.f && AtU<1.f && AtK<2.f);
        assert(Hold>1.28f && Rest<.90f && Speed<2.f && Flex<27.f && Clearance>.015f);
    }
}
}

int main(int argc,char** argv)
{
    if (argc!=4 && !(argc==5 && std::string_view(argv[4])=="--measure")) return 2;
    Actors A(argv[1],argv[2],argv[3]);
    std::puts("hz,plan,frames,bill_deg,tsarev_deg,utug_deg,kasper_deg,hold_m,rest_m,speed_m_s,wrist_deg,gap_cm,nape_triangles,nape_reversed,nape_ratio");
    for (int Hz:{30,60,120}) for (int Plan:{1,2,3}) Measure(A,Hz,Plan,argc==5);
}
