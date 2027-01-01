// FingerContact DATA UTUG WARD. Реальные P35H, P35G и P35W. Отсчёты 30 и
// 60 Гц входят в сетку 120 Гц. Позиции в компоненте даны в см, CSV в мм.
#include "PosadkaEncorePose.h"
#include "PosadkaWardrobe.h"
#ifndef P35_BEFORE_FINGERS
#include "PosadkaFingers.h"
#endif
#include <cassert>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>


namespace
{
using namespace PosadkaRig;
using PosadkaReunion::Gesture::Cross;
namespace fs=std::filesystem;
using Triple=std::array<int,3>;

std::vector<uint8_t> Bytes(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    assert(In);
    return {std::istreambuf_iterator<char>(In),{}};
}

struct Triangle
{
    Triple Id;
    int Zone;
    bool Moving;
    Vec V[3],Lo,Hi;
    void Move(const std::vector<Vec>& P)
    {
        for(int I=0;I<3;++I) V[I]=P[Id[I]];
        const auto& [A,B,C]=V;
        Lo={std::min({A.X,B.X,C.X}),std::min({A.Y,B.Y,C.Y}),std::min({A.Z,B.Z,C.Z})};
        Hi={std::max({A.X,B.X,C.X}),std::max({A.Y,B.Y,C.Y}),std::max({A.Z,B.Z,C.Z})};
    }
};

// Обход полной кисти включает перепонки и основание большого пальца.
// Для просветов берём только свободные части. При Y<71 см на обеих сетках
// четыре компоненты. Швы UV соединяем по координатам в исходной позе.
std::vector<Triangle> Build(const Section& S,[[maybe_unused]] bool Utug)
{
    std::map<std::array<float,3>,int> Seam;
    std::vector<int> Link(S.Rest.size(),-1),Zone(S.Rest.size(),-1);
    const auto Root=[&](int I){while(Link[I]!=I) I=Link[I]; return I;};
    for(int I=0;I<int(S.Rest.size());++I)
    {
        const auto& V=S.Rest[I];
        const int K=V.Joint[0];
        if(K!=7 && K!=8 && K!=21 && K!=23) continue;
        const auto& [X,Y,Z]=V.P;
        if (Y<.710f)
            Link[I]=Seam.emplace(std::array{X,Y,Z},I).first->second;
        else if(K==23 && Y<.76f) Zone[I]=4;
        else if(Y>.73f && Z<.048f) Zone[I]=5;
    }
    for(size_t I=0;I<S.Index.size();I+=3)
    {
        int Previous=-1;
        for(int J=0;J<3;++J)
        {
            const int K=S.Index[I+J];
            if(Link[K]<0) continue;
            if(Previous>=0) Link[Root(K)]=Root(Previous);
            Previous=K;
        }
    }
    std::map<int,int> Groups;
    for(int I=0;I<int(Link.size());++I) if(Link[I]>=0)
        Zone[I]=Groups.emplace(Root(I),int(Groups.size())).first->second;
    assert(Groups.size()==4);
    std::vector<Triangle> Result;
    int Count[6]{};
    for(size_t I=0;I<S.Index.size();I+=3)
    {
        Triple Id{};
        bool Hand=false;
        for(int J=0;J<3;++J)
        {
            Id[J]=S.Index[I+J];
            const int K=S.Rest[Id[J]].Joint[0];
            Hand|=K==7 || K==8 || K==21 || K==23 || (Utug && K==6 && S.Rest[Id[J]].P.Y<.89f);
        }
        if (!Hand) continue;
        int Group=Zone[Id[0]];
        for(int K:Id) if(Zone[K]!=Group) Group=-1;
        if(Group>=0) ++Count[Group];
        // Не путать врезку манжеты в запястье с пересечением пальцев.
        bool Moving=false;
        for(int K:Id) Moving|=S.Rest[K].P.Y<=.786f;
        // У футболки открытое предплечье. Проверяем также стык с кистью.
        if (Utug) Moving=true;
        Result.push_back({Id,Group,Moving,{},{},{}});
    }
    for(int N:Count) assert(N>10);
    return Result;
}

// Строгое пересечение ребра и внутренности треугольника. Общая кромка,
// касание вершиной и копланарные грани в этот счётчик не входят.
bool Cuts(const Triangle& A,const Triangle& B)
{
    const auto& [P,Q,R]=B.V;
    const Vec U=Q+P*(-1),V=R+P*(-1),N=Cross(U,V);
    for(int I=0;I<3;++I)
    {
        const Vec X=A.V[I]+P*(-1),Y=A.V[(I+1)%3]+P*(-1);
        const float S=X.Dot(N),T=Y.Dot(N);
        if(S*T>=0) continue;
        const Vec Hit=X+(Y+X*(-1))*(S/(S-T));
        const float L=Cross(Hit,V).Dot(N),M=Cross(U,Hit).Dot(N);
        if (L>0 && M>0 && L+M<N.Size2()) return true;
    }
    return false;
}

// Консервативная нижняя оценка по разделяющим осям, до 10 мм.
float Bound(const Triangle& A,const Triangle& B,float Gap)
{
    const auto Axis=[&](Vec N)
    {
        N=N.Unit();
        const auto Range=[&](const Triangle& F)
        {
            const float X=N.Dot(F.V[0]),Y=N.Dot(F.V[1]),Z=N.Dot(F.V[2]);
            return std::pair{std::min({X,Y,Z}),std::max({X,Y,Z})};
        };
        const auto [X0,X1]=Range(A);
        const auto [Y0,Y1]=Range(B);
        Gap=std::max({Gap,X0-Y1,Y0-X1});
    };
    const auto Edge=[](const Triangle& F,int I){return F.V[I]+F.V[(I+1)%3]*(-1);};
    for(const auto* F:{&A,&B})
    {
        const Vec N=Cross(Edge(*F,0),Edge(*F,1));
        Axis(N);
        for(int I=0;I<3;++I) Axis(Cross(N,Edge(*F,I)));
    }
    for(int I=0;I<3;++I) for(int J=0;J<3;++J) Axis(Cross(Edge(A,I),Edge(B,J)));
    return Gap;
}

struct Stats
{
    int Frames=0,Hits=0,PeakCuts=0,At=0;
    float Tips=1.f,Palm=1.f,Thumb=1.f;
};
void Check(std::vector<Triangle>& Faces,const std::vector<Vec>& Positions,int Tick,Stats (&Rows)[3])
{
    for(auto& F:Faces) F.Move(Positions);
    std::sort(Faces.begin(),Faces.end(),[](const auto& A,const auto& B){return A.Lo.Z<B.Lo.Z;});
    int CutsNow=0;
    float Tips=0.f,Palm=0.f,Thumb=0.f;
    for(int H=0;H<3;++H) if(Tick%(4>>H)==0)
    {
        Tips=std::max(Tips,Rows[H].Tips);
        Palm=std::max(Palm,Rows[H].Palm);
        Thumb=std::max(Thumb,Rows[H].Thumb);
    }
    for(size_t I=0;I<Faces.size();++I)
    {
        const auto& A=Faces[I];
        for(size_t J=I+1;J<Faces.size();++J)
        {
            const auto& B=Faces[J];
            const float DZ=B.Lo.Z-A.Hi.Z;
            if(DZ>=std::max({.0001f,Tips,Palm,Thumb})) break;
            if(!A.Moving && !B.Moving) continue;
            const bool Free=A.Zone>=0 && B.Zone>=0 && A.Zone!=B.Zone;
            if(DZ>0.f && !Free) continue;
            const auto X=A.Lo+B.Hi*(-1),Y=B.Lo+A.Hi*(-1);
            const float Gap=std::max({0.f,X.X,X.Y,Y.X,Y.Y,Y.Z});
            if (!Gap)
            {
                bool Adjacent=false;
                for(auto V:A.V) for(auto W:B.V) Adjacent|=(V+W*(-1)).Size2()<1e-10f;
                if(!Adjacent && (Cuts(A,B) || Cuts(B,A))) ++CutsNow;
            }
            if(!Free) continue;
            auto& Best=(A.Zone==5 || B.Zone==5) ? Palm:(A.Zone==4 || B.Zone==4) ? Thumb:Tips;
            if(Gap<Best) Best=std::min(Best,Bound(A,B,Gap));
        }
    }
    for(int H=0;H<3;++H) if(Tick%(4>>H)==0)
    {
        auto& S=Rows[H];
        ++S.Frames;
        S.Hits+=CutsNow>0;
        if(CutsNow>S.PeakCuts) {S.PeakCuts=CutsNow;S.At=Tick;}
        S.Tips=std::min(S.Tips,Tips);
        S.Palm=std::min(S.Palm,Palm);
        S.Thumb=std::min(S.Thumb,Thumb);
    }
}
}

int main(int argc,char** argv)
{
    assert(argc==4);
    PosadkaGait::Library Gait;
    auto G=Bytes(fs::path(argv[1])/"runtime/hero.gait");
    assert(Gait.Load(G.data(),G.size()));
    std::puts("utug,hz,frames,triangles,crossing_frames,peak_pairs,at_s,tips_mm,palm_mm,thumb_mm");
    for(bool Utug:{true,false})
    {
        Model Rig;
        auto D=Bytes(fs::path(argv[1+Utug])/"runtime"/(Utug ? "utug.rig":"hero.rig"));
        assert(Rig.Load(D.data(),D.size()));
        const auto W=Bytes(fs::path(argv[3])/"runtime/wardrobe"/(Utug ? "utug_1.wear":"hero_2.wear"));
        auto& Layer=Rig.Parts[Body];
        assert(PosadkaWardrobe::Read(Layer,Utug,PosadkaFirst::Costume(Utug),W.data(),W.size()));
        auto Faces=Build(Layer,Utug);
        std::vector<Vec> P(Layer.Rest.size());
        Stats Rows[3];
        for(int Tick=Utug ? 372:732;Tick<=(Utug ? 864:1392);++Tick)
        {
            float Bones[324]{};
            const float T=Tick/120.f;
            PosadkaEncore::Pose(Utug,T,Gait,Rig,Bones);
#ifndef P35_BEFORE_FINGERS
            PosadkaEncore::Fingers Grip(Utug,T,Bones);
#endif
            Skin(Layer,Bones,0,[&](size_t K,Vec Pos,Vec,Vec)
            {
#ifndef P35_BEFORE_FINGERS
                Grip.Apply(Layer.Rest[K],Pos);
#endif
                P[K]=Pos;
            });
            Check(Faces,P,Tick,Rows);
        }
        for(int H=0;H<3;++H)
        {
            const auto& S=Rows[H];
            std::printf("%d,%d,%d,%zu,%d,%d,%.4f,%.4f,%.4f,%.4f\n",
                Utug,30<<H,S.Frames,Faces.size(),S.Hits,S.PeakCuts,S.At/120.,S.Tips*10,S.Palm*10,S.Thumb*10);
            std::fflush(stdout);
            assert(S.Frames==(Utug ? 123:165)*(1<<H)+1);
#ifdef P35_BEFORE_FINGERS
            assert(Utug ? S.Hits>0:S.Hits==0);
#else
            assert(S.Hits==0);
#endif
            assert(S.Tips>.1f && S.Palm>.1f && S.Thumb>.1f);
        }
    }
}
