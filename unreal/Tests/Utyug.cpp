// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow Tests/Utyug.cpp -o Saved/Utyug
// Saved/Utyug Content/PosadkaData/runtime [файл для сверки | --export новый_файл.rig]
#include "../Source/Posadka35/PosadkaUtyug.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaGait.h"
#include "ReleaseMesh.h"

namespace
{
using namespace PosadkaRig;
using Bytes=std::vector<uint8_t>;
using DebrisFixture::Read;

void Check(bool OK,const char* Why)
{
    if (!OK) throw std::runtime_error(Why);
}

// Сравниваем весь пакет, включая направление касательных и закрытые веки.
Bytes Pack(const Model& M)
{
    Bytes Data;
    const auto Append=[&](const auto* Ptr,size_t N)
    {
        if (!N) return;
        const auto* First=reinterpret_cast<const uint8_t*>(Ptr);
        Data.insert(Data.end(),First,First+N*sizeof(*Ptr));
    };
    const uint32_t Header[]={2,LayerCount};
    Append("P35H",4);
    Append(Header,2);
    Append(M.Centers,2);
    for (auto& Part:M.Parts)
    {
        const uint32_t Counts[]={uint32_t(Part.Rest.size()),uint32_t(Part.Index.size()),uint32_t(Part.Blink.size())};
        Append(Counts,3);
        Append(Part.Rest.data(),Part.Rest.size());
        Append(Part.Index.data(),Part.Index.size());
        Append(Part.Blink.data(),Part.Blink.size());
    }
    return Data;
}

void CheckRig(const Model& Base,const Model& Partner)
{
    Check(!std::memcmp(Base.Centers,Partner.Centers,sizeof(Base.Centers)),"eye centres");
    size_t Changed=0,Dyed=0;
    size_t Iris[2]{};
    double Peak=0.;
    for (int L=0;L<LayerCount;++L)
    {
        const auto& A=Base.Parts[L];
        const auto& B=Partner.Parts[L];
        Check(A.Index==B.Index && A.Rest.size()==B.Rest.size() && A.Blink.size()==B.Blink.size(),"topology");
        for (size_t J=0;J<A.Blink.size();++J) Check(A.Blink[J].Id==B.Blink[J].Id,"blink binding");
        for (size_t J=0;J<A.Rest.size();++J)
        {
            const auto& P=A.Rest[J];
            const auto& Q=B.Rest[J];
            Check(P.U==Q.U && P.V==Q.V && P.Sign==Q.Sign &&
                  !std::memcmp(P.Joint,Q.Joint,sizeof(P.Joint)) &&
                  !std::memcmp(P.Weight,Q.Weight,sizeof(P.Weight)),"binding or UV");
            const double D=(Q.P+P.P*(-1.f)).Size2();
            if (L==Face && D>0.) { ++Changed; Peak=std::max(Peak,D); }
            if (L==Eyes || L==Lashes || L==Glasses) Check(D==0.,"eye area");
            if (L==Eyes)
            {
                Check(P.Color[3]==Q.Color[3] && !std::memcmp(&P,&Q,offsetof(Vertex,Color)),
                      "eye shape, normals or roughness");
                if (std::memcmp(P.Color,Q.Color,3))
                {
                    // В исходном наборе склера имеет R/G ниже 1,4, а зрачок чёрный.
                    Check(P.Color[0]>1.4*P.Color[1] && P.Color[0]>1,"pupil or sclera tinted");
                    ++Iris[P.P.X>0.f];
                }
            }
            if (L!=Body) continue;
            Check(D==0. && P.Color[1]==0,"body pose or mask");
            if (Q.Color[1]) ++Dyed;
            else Check(!std::memcmp(P.Color,Q.Color,sizeof(P.Color)),"tint outside jacket");
        }
    }
    const auto& Clothing=Partner.Parts[Body];
    Check(Iris[0] && Iris[1],"missing iris colour");
    Check(Changed && Dyed && Dyed<Clothing.Rest.size(),"missing portrait or jacket");
    for (size_t I=0;I<Clothing.Index.size();I+=3)
    {
        const auto Mask=[&](size_t J){return Clothing.Rest[Clothing.Index[I+J]].Color[1];};
        Check(Mask(0)==Mask(1) && Mask(1)==Mask(2),"jacket mask crosses a triangle");
    }
    std::cout<<"face_moved="<<Changed<<" max_mm="<<std::sqrt(Peak)*1000.<<" jacket="<<Dyed
             <<" iris="<<Iris[0]+Iris[1]<<'\n';
}

// Делаем замеры в одной системе координат. Площадь сравниваем через
// нормаль каждой грани с той же гранью Царёва при той же фазе моргания.
void CheckSurface(const Section& A,const Section& B,float Closed)
{
    const auto Points=[Closed](const Section& S)
    {
        std::vector<Vec> Cloud(S.Rest.size());
        Skin(S,nullptr,Closed,[&](size_t I,Vec P,Vec,Vec){Cloud[I]=P;});
        return Cloud;
    };
    const auto Before=Points(A),After=Points(B);
    for (size_t I=0;I<B.Index.size();I+=3)
    {
        const auto Normal=[&](const auto& Cloud)
        {
            const auto Minus=Cloud[B.Index[I]]*(-1.f);
            return PosadkaPortrait::Cross(Cloud[B.Index[I+1]]+Minus,Cloud[B.Index[I+2]]+Minus);
        };
        Check(Normal(Before).Dot(Normal(After))>0.f,"collapsed or reversed triangle");
    }
}

// Та же граница проверки, что в Tests/Scalp.py. Первые две грани каждой
// пряди закреплены в коже. Остальные должны быть снаружи.
ReleaseMesh::PanelMesh Surface(const Section& S,bool Scalp)
{
    ReleaseMesh::PanelMesh Mesh;
    for (const auto& V:S.Rest) Mesh.Rest.push_back({V.P.X*1000.,V.P.Y*1000.,V.P.Z*1000.});
    constexpr size_t Strands=8121,PerStrand=18;
    const size_t Count=Scalp ? Strands*PerStrand : S.Index.size();
    Check(Count<=S.Index.size(),"incomplete scalp");
    for (size_t I=0;I<Count;I+=3)
    {
        const unsigned A=S.Index[I],B=S.Index[I+1],C=S.Index[I+2];
        if (Scalp)
        {
            const Vec P=S.Rest[A].P*(-1.f);
            const auto N=PosadkaPortrait::Cross(S.Rest[B].P+P,S.Rest[C].P+P);
            for (unsigned J:{A,B,C}) Check(N.Dot(S.Rest[J].N)>0.f,"reversed strand normal");
            if (I%PerStrand<6) continue;
        }
        Mesh.Faces.push_back({A,B,C});
    }
    Mesh.Split(0,unsigned(Mesh.Faces.size()));
    Mesh.Bounds.resize(Mesh.Faces.size());
    Mesh.Now.resize(Mesh.Rest.size());
    Mesh.Update(nullptr,{});
    return Mesh;
}

void CheckMotion(const Model& Partner,const PosadkaGait::Library& Gait)
{
    // Покой, шаг, бег, прыжок и три положения руля.
    for (int I=0;I<7;++I)
    {
        float Bones[27*12]{};
        const float Steer=I<4 ? 2.f : float(I-5);
        Gait.Sample(1.2f,.37f,I>0,I==2,I==3,0,Steer,Bones);
        Partner.Gaze(Bones,1.2f,Steer);
        for (auto& S:Partner.Parts)
            Skin(S,Bones,I%2 ? 1.f : 0.f,[](size_t,Vec P,Vec N,Vec T)
            {
                Check(P.Valid(300.f) && std::abs(N.Size2()-1.f)<.001f &&
                      std::abs(T.Size2()-1.f)<.001f && std::abs(N.Dot(T))<.001f,"invalid skinning");
            });
    }
}
}

int main(int Argc,char** Argv)
try
{
    const bool Export=Argc==4 && std::string(Argv[2])=="--export";
    if (Argc!=2 && Argc!=3 && !Export) return 2;
    const std::filesystem::path Root=Argv[1];
    const auto Rig=Read(Root/"hero.rig"),Clips=Read(Root/"hero.gait");
    PosadkaGait::Library Gait;
    Model Base;
    Check(Base.Load(Rig.data(),Rig.size()) && Gait.Load(Clips.data(),Clips.size()),"hero data");
    Check(PosadkaPortrait::Fit(Base) && PosadkaScalp::Fit(Base),"base portrait");
    const auto Original=Pack(Base);
    auto Partner=Base;
    Check(PosadkaUtyug::Fit(Partner) && Pack(Base)==Original,"shared model modified");
    const auto Result=Pack(Partner);
    Check(!PosadkaUtyug::Fit(Partner) && Pack(Partner)==Result,"repeated fit");
    Check(Partner.Load(Result.data(),Result.size()) && Pack(Partner)==Result,"invalid P35H round-trip");
    if (Argc==3) Check(Read(Argv[2])==Result,"mismatch with external export");
    CheckRig(Base,Partner);
    for (int I=0;I<=32;++I)
        for (auto L:{Face,Lashes}) CheckSurface(Base.Parts[L],Partner.Parts[L],float(I)/32.f);
    for (auto L:{Hair,Teeth}) CheckSurface(Base.Parts[L],Partner.Parts[L],0.f);
    const auto Strands=Surface(Partner.Parts[Hair],true);
    Check(!Strands.Count(Surface(Partner.Parts[Face],false)),"hair crosses skin");
    CheckMotion(Partner,Gait);
    for (auto L:{Body,Face,Hair})
    {
        auto Bad=Base;
        Bad.Parts[L].Rest.pop_back();
        const auto Before=Pack(Bad);
        Check(!PosadkaUtyug::Fit(Bad) && Pack(Bad)==Before,"partial fit on incompatible topology");
    }
    if (Export)
    {
        const std::filesystem::path Path=Argv[3];
        Check(!std::filesystem::exists(Path),"refusing to overwrite an existing rig");
        std::ofstream Output(Path,std::ios::binary);
        Output.write(reinterpret_cast<const char*>(Result.data()),std::streamsize(Result.size()));
        Output.close();
        Check(Output.good() && Read(Path)==Result,"failed to export rig");
    }
    std::cout<<"OK blink=33 poses=7 scalp_crossings=0\n";
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
