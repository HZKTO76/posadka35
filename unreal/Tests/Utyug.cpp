// Из unreal/ — c++ -std=c++20 -O2 -Wall -Wextra -Werror -Wshadow Tests/Utyug.cpp -o Saved/Utyug
// Saved/Utyug Content/PosadkaData/runtime [--utug путь_к_rig] [--export новый_файл.rig] [файл_для_сверки]
#include "../Source/Posadka35/PosadkaPortrait.h"
#include "../Source/Posadka35/PosadkaScalp.h"
#include "../Source/Posadka35/PosadkaUtug.h"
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
    const auto Distance=[](Vec A,Vec B){return std::sqrt((A+B*(-1.f)).Size2());};
    const float Spacing=Distance(Partner.Centers[0],Partner.Centers[1]);
    size_t Counts[2]{};
    for (int I=0;I<2;++I)
        Check(Distance(Base.Centers[I],Partner.Centers[I])>.0001f,"copied eye centre");
    for (const auto& V:Partner.Parts[Eyes].Rest)
    {
        const int I=V.P.X>0 ? 0 : 1;
        for (int K=0;K<4;++K)
            Check(!V.Weight[K] || V.Joint[K]==25+I,"wrong eye binding");
        const auto Radius=Distance(Partner.Centers[I],V.P);
        Check(Radius>0.f && Radius<Spacing*.5f,"misplaced eye surface");
        ++Counts[I];
    }
    Check(Counts[0] && Counts[1],"missing eye");
    std::cout<<"eye_spacing_mm="<<Spacing*1000.f;
    for (auto L:{Body,Face,Hair})
    {
        const auto& A=Base.Parts[L];
        const auto& B=Partner.Parts[L];
        const bool NewTopology=A.Rest.size()!=B.Rest.size() || A.Index!=B.Index;
        if (L!=Face) Check(NewTopology,"reused body or hair topology");
        // Общая развёртка лица допустима. Простого смещения головы
        // недостаточно: сравниваем позиции относительно центров глаз.
        if (!NewTopology)
        {
            const auto Mid=[](const Model& M){return (M.Centers[0]+M.Centers[1])*.5f;};
            const auto Shift=Mid(Base)+Mid(Partner)*(-1.f);
            size_t Moved=0;
            for (size_t J=0;J<B.Rest.size();++J)
                Moved+=Distance(A.Rest[J].P,B.Rest[J].P+Shift)>.001f;
            Check(Moved>B.Rest.size()/100,"reused facial geometry");
            std::cout<<" face_changed="<<Moved;
        }
        std::cout<<" layer_"<<L<<"_vertices="<<B.Rest.size();
    }
    std::cout<<'\n';
    for (auto& S:Partner.Parts)
        for (size_t I=0;I<S.Index.size();I+=3)
        {
            const auto Minus=S.Rest[S.Index[I]].P*(-1.f);
            const auto N=PosadkaPortrait::Cross(S.Rest[S.Index[I+1]].P+Minus,S.Rest[S.Index[I+2]].P+Minus);
            Check(N.Size2()>0.f,"collapsed bind triangle");
        }
}

void CheckVertex(Vec P,Vec N,Vec T)
{
    Check(P.Valid(300.f) && std::abs(N.Size2()-1.f)<.001f && std::abs(T.Size2()-1.f)<.001f &&
          std::abs(N.Dot(T))<.001f,"invalid skinning");
}

// Сопоставляем только соседние фазы собственной сетки: у двух героев
// могут отличаться и порядок треугольников, и привязка век.
size_t CheckBlink(const Section& S,const char* Name)
{
    std::vector<Vec> Cloud(S.Rest.size()),Previous(S.Index.size()/3);
    bool Moves[2]{};
    size_t Turns=0;
    float Peak=0.f;
    for (int Step=0;Step<=32;++Step)
    {
        Skin(S,nullptr,float(Step)/32.f,[&](size_t I,Vec P,Vec N,Vec T)
        {
            CheckVertex(P,N,T);
            Cloud[I]=P;
            if (Step==32 && (P+S.Rest[I].P.UE(-100)).Size2()>.01f) Moves[S.Rest[I].P.X>0]=true;
        });
        for (size_t J=0;J<S.Index.size();J+=3)
        {
            const Vec Minus=Cloud[S.Index[J]]*(-1.f);
            const auto N=PosadkaPortrait::Cross(Cloud[S.Index[J+1]]+Minus,Cloud[S.Index[J+2]]+Minus);
            Check(N.Size2()>0.f,"collapsed blink triangle");
            if (Step && N.Dot(Previous[J/3])<=0.f)
            {
                ++Turns;
                Peak=std::max(Peak,50.f*std::sqrt(N.Size2()));
            }
            Previous[J/3]=N;
        }
    }
    Check(Moves[0] && Moves[1],"missing blink motion");
    std::cout<<Name<<" blink_turns="<<Turns<<" max_mm2="<<Peak<<'\n';
    return Turns;
}

// У направляющих по три четырёхугольника, у бровей и щетины другая
// длина. Определяем границу по индексам, без количества прядей Царёва.
size_t ScalpIndices(const Section& S)
{
    constexpr int32_t Quad[]={0,1,2,1,3,2};
    size_t Counts[4]{},V=0,I=0;
    size_t Last=3;
    while (I<S.Index.size())
    {
        size_t Segments=0;
        do
        {
            Check(I+6<=S.Index.size(),"incomplete hair ribbon");
            for (int J:Quad) Check(S.Index[I++]==int32_t(V)+J,"hair ribbon topology");
            ++Segments;
            V+=2;
        }
        while (I<S.Index.size() && S.Index[I]==int32_t(V));
        Check(Segments<=Last,"unexpected hair groups");
        Last=Segments;
        ++Counts[Segments];
        V+=2;
    }
    Check(V==S.Rest.size() && Counts[3] && Counts[2] && Counts[1],"missing hair group");
    std::cout<<"scalp_ribbons="<<Counts[3]<<" brow="<<Counts[2]<<" beard="<<Counts[1]<<'\n';
    return Counts[3]*18;
}

ReleaseMesh::PanelMesh Surface(const Section& S,bool Scalp,size_t& Reversed)
{
    ReleaseMesh::PanelMesh Mesh;
    for (const auto& V:S.Rest) Mesh.Rest.push_back({V.P.X*1000.,V.P.Y*1000.,V.P.Z*1000.});
    const size_t Count=Scalp ? ScalpIndices(S) : S.Index.size();
    for (size_t I=0;I<S.Index.size();I+=3)
    {
        const unsigned A=S.Index[I],B=S.Index[I+1],C=S.Index[I+2];
        if (Scalp)
        {
            const Vec P=S.Rest[A].P*(-1.f);
            const auto N=PosadkaPortrait::Cross(S.Rest[B].P+P,S.Rest[C].P+P);
            for (unsigned J:{A,B,C}) Reversed+=N.Dot(S.Rest[J].N)<=0.f;
            if (I>=Count || I%18<6) continue; // Корень входит в кожу.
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
    // Покой, шаг, бег, прыжок и три положения руля на общих ключах.
    std::vector<Vec> Previous;
    for (int I=0;I<7;++I)
    {
        float Bones[27*12]{};
        const float Steer=I<4 ? 2.f : float(I-5);
        Gait.Sample(1.2f,.37f,I>0,I==2,I==3,0,Steer,Bones);
        Partner.Gaze(Bones,1.2f,Steer);
        for (const auto X:Bones) Check(std::isfinite(X),"invalid clip");
        Transform Head;
        std::memcpy(Head.M,Bones+4*12,sizeof(Head.M));
        for (int Eye=0;Eye<2;++Eye)
        {
            Transform Focus;
            std::memcpy(Focus.M,Bones+(25+Eye)*12,sizeof(Focus.M));
            const auto C=Partner.Centers[Eye];
            Check((Focus.Point(C)+Head.Point(C)*(-1.f)).Size2()<1.e-12f,"eye centre drift");
        }
        bool Moved=false;
        const float Closed=Blink(I%2 ? 2.89f : 1.2f);
        for (int L=0;L<LayerCount;++L)
            Skin(Partner.Parts[L],Bones,Closed,[&](size_t J,Vec P,Vec N,Vec T)
            {
                CheckVertex(P,N,T);
                if (L!=Body) return;
                if (!I) Previous.push_back(P);
                else
                {
                    Moved|=(P+Previous[J]*(-1.f)).Size2()>.01f;
                    Previous[J]=P;
                }
            });
        Check(!I || Moved,"body does not follow gait or steering");
    }
}
}

int main(int Argc,char** Argv)
try
{
    if (Argc<2) return 2;
    const std::filesystem::path Root=Argv[1];
    std::filesystem::path Source,Export,Compare;
    for (int I=2;I<Argc;++I)
    {
        const std::string Key=Argv[I];
        if (Key=="--export" || Key=="--utug")
        {
            auto& File=Key=="--export" ? Export : Source;
            if (!File.empty() || ++I==Argc || !*Argv[I]) return 2;
            File=Argv[I];
        }
        else if (!Key.starts_with("--") && Compare.empty()) Compare=Key;
        else return 2;
    }
    if (Source.empty()) Source=Root/"utug.rig";
    const auto Rig=Read(Root/"hero.rig"),Clips=Read(Root/"hero.gait"),Data=Read(Source);
    PosadkaGait::Library Gait;
    Model Base,Partner;
    Check(Base.Load(Rig.data(),Rig.size()) && Gait.Load(Clips.data(),Clips.size()),"hero data");
    Check(Pack(Base)==Rig && PosadkaPortrait::Fit(Base) && PosadkaScalp::Fit(Base),"base portrait");
    const auto Original=Pack(Base);
    Check(Partner.Load(Data.data(),Data.size()) && Pack(Partner)==Data,"utug.rig P35H round-trip");
    if (!Compare.empty()) Check(Read(Compare)==Data,"mismatch with external export");
    Check(!PosadkaUtug::IsWitness(Base),"Tsarev accepted as Utug");
    Check(PosadkaUtug::IsWitness(Partner),"wrong wedding witness");
    // Обе головы имеют 18 322 вершины. Проверяем и смешанную модель.
    std::swap(Base.Parts[Face],Partner.Parts[Face]);
    Check(!PosadkaUtug::IsWitness(Partner),"borrowed face");
    std::swap(Base.Parts[Face],Partner.Parts[Face]);
    std::swap(Base.Parts[Body],Partner.Parts[Body]);
    Check(!PosadkaUtug::IsWitness(Partner),"borrowed body");
    std::swap(Base.Parts[Body],Partner.Parts[Body]);
    std::swap(Base.Centers[0],Partner.Centers[0]);
    Check(!PosadkaUtug::IsWitness(Partner),"borrowed eye");
    std::swap(Base.Centers[0],Partner.Centers[0]);
    CheckRig(Base,Partner);
    CheckMotion(Partner,Gait);
    size_t Reversed=0;
    const auto LidTurns=CheckBlink(Partner.Parts[Face],"Face");
    const auto LashTurns=CheckBlink(Partner.Parts[Lashes],"Lashes");
    const auto Strands=Surface(Partner.Parts[Hair],true,Reversed);
    const auto Crossings=Strands.Count(Surface(Partner.Parts[Face],false,Reversed));
    std::cout<<"scalp_crossings="<<Crossings<<" reversed="<<Reversed<<'\n';
    Check(!Crossings,"hair crosses skin");
    Check(!Reversed,"reversed strand normal");
    Check(!LidTurns && !LashTurns,"reversed blink triangle");
    Model Invalid;
    Check(!Invalid.Load(Data.data(),Data.size()-1),"accepted incomplete P35H");
    Check(Pack(Partner)==Data && Pack(Base)==Original && Read(Root/"hero.rig")==Rig,"shared model modified");
    if (!Export.empty())
    {
        Check(!std::filesystem::exists(Export),"refusing to overwrite an existing rig");
        std::ofstream Output(Export,std::ios::binary);
        Output.write(reinterpret_cast<const char*>(Data.data()),std::streamsize(Data.size()));
        Output.close();
        Check(Output.good() && Read(Export)==Data,"failed to export rig");
    }
    std::cout<<"OK blink=33 poses=7\n";
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 1;
}
