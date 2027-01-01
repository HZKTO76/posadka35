// №93. SoleBinding PosadkaData UtugData [файлы .wear] > soles.csv
// Сравниваем результат привязки с исходными байтами P35H/P35W.
#include "PosadkaWardrobe.h"
#include "BridgeRig.h"
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace
{
using namespace PosadkaRig;
using Bytes=std::vector<uint8_t>;
namespace fs=std::filesystem;

Bytes File(const fs::path& Path)
{
    std::ifstream In(Path,std::ios::binary);
    assert(In);
    return {std::istreambuf_iterator<char>(In),{}};
}

struct Totals
{
    int Sole=0,Blend=0,Shin14=0,Shin18=0;
};

std::array<int,25> Weights(const Vertex& V)
{
    std::array<int,25> W{};
    int Sum=0;
    for (int I=0;I<4;++I)
    {
        W.at(V.Joint[I])+=V.Weight[I];
        Sum+=V.Weight[I];
    }
    assert(Sum==255);
    return W;
}

void Compare(const Vertex& Raw,const Vertex& V,Totals& Stats)
{
    assert(!std::memcmp(&Raw,&V,offsetof(Vertex,Joint)));
    const auto Source=Weights(Raw),Bound=Weights(V);
    for (int J=0;J<25;++J)
        if (J!=14 && J!=15 && J!=18 && J!=19) assert(Source[J]==Bound[J]);
    bool Changed=false;
    for (int J:{14,18})
    {
        const int Delta=Source[J]-Bound[J];
        for (int I=0;I<4;++I)
            if (Raw.Joint[I]==J+1 && Raw.Weight[I])
                assert(V.Joint[I]==J+1 && V.Weight[I]==Raw.Weight[I]+Delta);
        assert(Delta>=0 && Delta==Bound[J+1]-Source[J+1]);
        if (Raw.P.Y<=.03f) assert(!Bound[J]);
        else if (Raw.P.Y>=.08f) assert(!Delta);
        else
        {
            // Независимый расчёт остатка на голени в двойной точности.
            // При четырёх занятых местах без стопы дробить вес некуда.
            const double X=(double(Raw.P.Y)-.03)/.05;
            const double Keep=Source[J]*X*X*(3.-2.*X);
            const bool Full=std::all_of(Raw.Weight,Raw.Weight+4,[](int W){return W!=0;});
            if (Full && !Source[J+1] && Keep>.5001) assert(!Delta);
            else assert(std::abs(Bound[J]-Keep)<=.5001);
        }
        (J==14 ? Stats.Shin14:Stats.Shin18)+=Delta;
        Changed|=Delta>0;
    }
    if (!Changed) assert(!std::memcmp(&Raw,&V,sizeof(V)));
    else if (Raw.P.Y<=.03f) ++Stats.Sole;
    else ++Stats.Blend;
}

void Synthetic()
{
    // Полный перенос при четырёх влияниях, частичный со свободным местом,
    // свободное место раньше уже назначенной стопы, обе ноги, сохранение пальцев.
    Section S;
    for (float Y:{-.01f,0.f,.03f,.0425f,.055f,.0675f,.07999f,.08f,.12f})
        for (uint8_t J:{14,18})
        {
            const uint8_t Foot=J+1,Toe=J+2;
            Vertex V{{.1f,Y,.2f},{0,1,0},{1,0,0},1,.3f,.7f,{31,45,17,255},{J,Foot,Toe,4},{100,65,60,30}};
            S.Rest.push_back(V);
            V.Joint[1]=2;
            S.Rest.push_back(V);
            V.Weight[1]=0;V.Weight[0]=165;
            S.Rest.push_back(V);
            V.Joint[3]=Foot;
            S.Rest.push_back(V);
            V.Joint[0]=Toe;V.Joint[2]=J;V.Weight[2]=1;V.Weight[0]=224;
            S.Rest.push_back(V);
        }
    S.Rest.push_back({{0,.02f,0},{0,1,0},{1,0,0},1,0,0,{}, {14,18,16,20},{120,120,10,5}});
    S.Rest.push_back({{0,.02f,0},{0,1,0},{1,0,0},1,0,0,{}, {15,14,0,0},{254,1,0,0}});
    S.Rest.push_back({{0,.02f,0},{0,1,0},{1,0,0},1,0,0,{}, {0,0,0,18},{0,0,0,255}});
    const auto Raw=S.Rest;
    PosadkaBridgeSoles::BindSoles(S,S,1.f);
    Totals Stats;
    for (size_t I=0;I<Raw.size();++I) Compare(Raw[I],S.Rest.at(I),Stats);
    assert(Stats.Sole && Stats.Blend && Stats.Shin14 && Stats.Shin18);
    // Пропускаем те же вершины через загрузчик P35W даже без готовых нарядов.
    const uint32_t Header[]={1,0,1,uint32_t(Raw.size()),3,0};
    const int32_t Triangle[]={0,1,2};
    const size_t Size=sizeof(Vertex)*Raw.size();
    Bytes Packet(28+Size+sizeof(Triangle));
    std::memcpy(Packet.data(),"P35W",4);
    std::memcpy(Packet.data()+4,Header,sizeof(Header));
    std::memcpy(Packet.data()+28,Raw.data(),Size);
    std::memcpy(Packet.data()+28+Size,Triangle,sizeof(Triangle));
    Section Cloth;
    assert(PosadkaWardrobe::Read(Cloth,false,1,Packet.data(),Packet.size()));
    PosadkaBridgeSoles::BindSoles(Cloth,Cloth,1.f);
    assert(Cloth.Rest.size()==Raw.size() && !std::memcmp(Cloth.Rest.data(),S.Rest.data(),Size));

    // Голень сдвигаем на единицу по X, пальцы по Y.
    // Ниже 3 см первый сдвиг исчезает, второй сохраняется.
    float Bones[25*12]{};
    for (int J=0;J<25;++J) std::copy_n(Identity.M,12,Bones+12*J);
    for (int J:{14,18}) {Bones[12*J+3]=1;Bones[12*(J+2)+7]=1;}
    for (const auto& V:S.Rest) if (V.P.Y<=.03f)
    {
        const auto P=Bone(Bones,V).Point(V.P);
        const auto W=Weights(V);
        assert(std::abs(P.X-V.P.X)<1.e-6 && std::abs(P.Y-V.P.Y-(W[16]+W[20])/255.)<1.e-6);
    }
}

// Исходные вершины не приводим к Vertex* из-за возможного выравнивания.
void BodyBytes(const Section& S,const uint8_t* P,const char* Name,int Slot)
{
    Totals Stats;
    for (const auto& V:S.Rest)
    {
        Vertex Raw;
        std::memcpy(&Raw,P,sizeof(Raw));
        Compare(Raw,V,Stats);
        P+=sizeof(Raw);
    }
    assert(Stats.Sole && Stats.Blend && Stats.Shin14 && Stats.Shin18);
    std::printf("%s,%d,%zu,%d,%d,%d,%d\n",Name,Slot,S.Rest.size(),Stats.Sole,Stats.Blend,Stats.Shin14,Stats.Shin18);
}

void Actor(const fs::path& Path,const char* Name)
{
    auto Data=File(Path/"runtime"/(std::string(Name)+".rig"));
    const auto Copy=Data;
    Model Rig;
    assert(Rig.Load(Data.data(),Data.size()) && Data==Copy);
    BridgeRig(Rig);
    assert(!std::memcmp(Rig.Centers,Data.data()+12,sizeof(Rig.Centers)));
    const uint8_t* P=Data.data()+36;
    size_t FaceAt=0;
    for (int L=0;L<LayerCount;++L)
    {
        const auto& Part=Rig.Parts[L];
        uint32_t N[3];
        std::memcpy(N,P,sizeof(N));P+=sizeof(N);
        assert(N[0]==Part.Rest.size() && N[1]==Part.Index.size() && N[2]==Part.Blink.size());
        if (L==Face) FaceAt=P-Data.data();
        if (L!=Body) assert(!std::memcmp(P,Part.Rest.data(),sizeof(Vertex)*N[0]));
        else BodyBytes(Part,P,Name,0);
        P+=sizeof(Vertex)*N[0];
        assert(!std::memcmp(P,Part.Index.data(),sizeof(int32_t)*N[1]));
        P+=sizeof(int32_t)*N[1];
        if (N[2]) assert(!std::memcmp(P,Part.Blink.data(),sizeof(BlinkKey)*N[2]));
        P+=sizeof(BlinkKey)*N[2];
    }
    assert(P==Data.data()+Data.size());

    // При повторной загрузке веса пересчитываются от исходной модели.
    // Синтетическая вершина лица не должна получить привязку к стопе.
    const auto Saved=Rig.Parts[Body].Rest;
    const Vertex Probe{{0,.01f,0},{0,1,0},{1,0,0},1,0,0,{}, {14,0,0,0},{255,0,0,0}};
    std::memcpy(Data.data()+FaceAt,&Probe,sizeof(Probe));
    assert(Rig.Load(Data.data(),Data.size()));
    BridgeRig(Rig);
    assert(!std::memcmp(&Probe,Rig.Parts[Face].Rest.data(),sizeof(Probe)));
    assert(Rig.Parts[Body].Rest.size()==Saved.size());
    assert(!std::memcmp(Saved.data(),Rig.Parts[Body].Rest.data(),sizeof(Vertex)*Saved.size()));
}

void Garment(const fs::path& Path)
{
    auto Data=File(Path);
    const auto Copy=Data;
    assert(Data.size()>=28);
    const bool Utug=Data[8]!=0;
    const int Slot=Data[12];
    Section S;
    assert(PosadkaWardrobe::Read(S,Utug,Slot,Data.data(),Data.size()) && Data==Copy);
    PosadkaBridgeSoles::BindSoles(S,S,1.f);
    assert(S.Blink.empty() && 28+sizeof(Vertex)*S.Rest.size()+4*S.Index.size()==Data.size());
    assert(!std::memcmp(Data.data()+28+sizeof(Vertex)*S.Rest.size(),S.Index.data(),4*S.Index.size()));
    BodyBytes(S,Data.data()+28,Utug ? "utug":"hero",Slot);
    const auto Loaded=S.Rest;
    assert(PosadkaWardrobe::Read(S,Utug,Slot,Data.data(),Data.size()) && Data==Copy);
    PosadkaBridgeSoles::BindSoles(S,S,1.f);
    assert(Loaded.size()==S.Rest.size() && !std::memcmp(Loaded.data(),S.Rest.data(),sizeof(Vertex)*Loaded.size()));
    Data[28+offsetof(Vertex,Weight)]^=1;
    assert(!PosadkaWardrobe::Read(S,Utug,Slot,Data.data(),Data.size()));
    assert(Loaded.size()==S.Rest.size() && !std::memcmp(Loaded.data(),S.Rest.data(),sizeof(Vertex)*Loaded.size()));
}
}

int main(int Argc,char** Argv)
{
    if (Argc<3) return 2;
    Synthetic();
    std::puts("role,slot,vertices,sole_changed,blend_changed,weight_14_to_15,weight_18_to_19");
    Actor(Argv[1],"hero");
    Actor(Argv[2],"utug");
    const auto Folder=fs::path(Argv[1])/"runtime/wardrobe";
    if (Argc>3) for (int I=3;I<Argc;++I) Garment(Argv[I]);
    else if (fs::is_directory(Folder))
        for (const std::string Name:{"hero","utug"}) for (int J=1;J<PosadkaWardrobe::Count;++J)
            Garment(Folder/(Name+"_"+std::to_string(J)+".wear"));
}
