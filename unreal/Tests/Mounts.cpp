// c++ -std=c++20 -O2 -Wall -Wextra -Werror -pedantic unreal/Tests/Mounts.cpp -o Mounts
// ./Mounts unreal/Content/PosadkaData
#include "../Source/PosadkaBake/Private/P35Mounts.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <string>

namespace
{
using namespace PosadkaBake;
using Mesh=std::vector<FSection>;
using Counts=std::map<std::string,int>;

struct Source
{
    std::vector<uint8_t> Bytes;
    Mesh Sections;
    explicit Source(const std::filesystem::path& Path)
    {
        std::ifstream File(Path,std::ios::binary);
        assert(File);
        Bytes.assign(std::istreambuf_iterator<char>(File),{});
        assert(!Parse(Bytes,Sections));
    }
};

void Tally(Counts& All,const Mesh& Parts,int Weight)
{
    for(const auto& S:Parts) for(uint32_t J=0;J<S.NumIndices;J+=3)
    {
        std::string Key(reinterpret_cast<const char*>(&S.Material),sizeof(S.Material));
        for(uint32_t I=J;I<J+3;++I)
        {
            const auto V=S.Vertex(S.IndexAt(I));
            Key.append(reinterpret_cast<const char*>(&V),sizeof(V));
        }
        auto& N=All[Key];
        N+=Weight;
        assert(N>=0);
        if(!N) All.erase(Key);
    }
}

// Обе стороны ограничены габаритами реальных проёмов «Сарая» (см UE).
// Направление оси Y сверяем с левым и правым ракурсами, включая «Одноглаз».
int Light(const Mesh& Parts,int Side)
{
    assert(!Parts.empty());
    if(Side==2) assert(Parts.size()==1 && Parts[0].Material==1);
    int Glow=0;
    float Min=100,Max=-100;
    for(const auto& S:Parts)
    {
        if(S.Material==3) Glow+=int(S.NumIndices/3);
        for(uint32_t I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            const float X=V.Position[0],Y=V.Position[1],Z=V.Position[2];
            assert(X>194 && X<212 && Z>57 && Z<78);
            if(Side!=2) assert((Side==1 ? Y : -Y)>34.6f);
            Min=std::min(Min,Y);
            Max=std::max(Max,Y);
        }
    }
    if(Side==2) assert(!Glow && Min< -35 && Max>35 && Max<36 && Min> -36);
    else assert(Glow>0 && Max-Min>43);
    return Glow;
}

void Optics(const std::filesystem::path& Data,int J)
{
    const auto Name="mod_headlight_"+std::to_string(J);
    const Source Model(Data/"meshes"/(Name+".p35"));
    Counts All;
    Tally(All,Model.Sections,1);
    int Found=0,Emit[3]{};
    const auto Write=[&](int Side,const Mesh& P)
    {
        assert(Side>=0 && Side<3 && !(Found&(1<<Side)));
        Found|=1<<Side;
        Emit[Side]=Light(P,Side);
        Tally(All,P,-1);
        return true;
    };
    assert(BakeHeadlights(Name,Model.Sections,Write));
    if(!J)
    {
        assert(!Found);
        const char* Names[]={"lampL","lampR","grille"};
        for(int I=0;I<3;++I)
        {
            const Source Fixed(Data/"panels"/(std::string("saray_")+Names[I]+".p35"));
            Write(I,Fixed.Sections);
        }
    }
    assert(Found==7 && All.empty());
    assert(Emit[0]*(J==4 ? 2:1)==Emit[1]);
    std::cout<<Name<<" left="<<Emit[0]<<" right="<<Emit[1]<<'\n';
}

void Pair(const std::filesystem::path& File)
{
    const auto Name=File.stem().string();
    const Source Model(File);
    const bool Mirror=Name.starts_with("mod_mirror_");
    Counts All;
    Tally(All,Model.Sections,1);
    int Mask=0;
    const auto Save=[&](bool Second,const Mesh& Pieces)
    {
        Mask|=1<<int(Second);
        Tally(All,Pieces,-1);
        for(const auto& S:Pieces) for(uint32_t I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            if(Mirror)
            {
                assert((Second?1:-1)*V.Position[1]>(Name=="mod_mirror_5"?57.f:69.f));
                assert((V.Position[0]>120.f)==(Name=="mod_mirror_3"));
            }
            else assert((Second?-1:1)*V.Position[0]>190.f);
        }
        return true;
    };
    assert(BakeMounts(Name,Model.Sections,Save));
    assert(Mask==3 && All.empty());
}
}

int main(int Argc,char** Argv)
{
    if(Argc!=2) return 2;
    const std::filesystem::path Data(Argv[1]);
    for(int J=0;J<7;++J) Optics(Data,J);
    int Pairs=0,Mirrors=0,Bumpers=0,Hoods=0,Aux=0;
    for(const auto& Entry:std::filesystem::directory_iterator(Data/"meshes"))
    {
        const auto Name=Entry.path().stem().string();
        if(Name.starts_with("mod_mirror_")||Name.starts_with("mod_plateframe_")||Name.starts_with("mod_platebg_"))
        {
            Pair(Entry.path());
            Mirrors+=int(Name.starts_with("mod_mirror_"));
            ++Pairs;
        }
        const bool Front=Name.starts_with("mod_fbumper_"),Rear=Name.starts_with("mod_rbumper_");
        const bool Hood=Name.starts_with("mod_hood_");
        if(!Front && !Rear && !Hood) continue;
        if(Hood) ++Hoods; else ++Bumpers;
        const Source Model(Entry.path());
        for(const auto& S:Model.Sections)
        {
            if(S.Material==3)
            {
                assert(Front);
                Aux|=1<<(Name.back()-'0');
            }
            for(uint32_t J=0;J<S.NumVertices;++J)
            {
                const auto V=S.Vertex(J);
                const float X=V.Position[0],Z=V.Position[2];
                if(Front) assert(X>150.f && Z<70.f);
                if(Rear) assert(X< -143.f && Z<60.f);
                if(Hood && Name!="mod_hood_6") assert(X>80.f && Z>77.f);
            }
        }
    }
    assert(Hoods==7 && Mirrors==6 && Bumpers==15 && Aux==((1<<1)|(1<<2)|(1<<6)));
    std::cout<<Pairs<<" accessory pairs, "<<Hoods<<" bonnet options, "<<Bumpers<<" bumpers\n";
}
