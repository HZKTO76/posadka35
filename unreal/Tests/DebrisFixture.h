// Та же стена и те же 15 панелей для проверки и экспорта P35M.
#pragma once
#include "../Source/Posadka35/PosadkaBench.h"
#include "../Source/Posadka35/PosadkaBodies.h"
#include "../Source/PosadkaBake/Private/P35Mesh.h"
#ifndef PREVIOUS
#include "../Source/Posadka35/PosadkaPanelSamples.h"
#endif
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace DebrisFixture
{
using namespace PosadkaPanels;
namespace fs=std::filesystem;
using PosadkaDamage::Bodies;
using PosadkaDamage::Field;
using Cloud=std::vector<Vec>;
constexpr int Parts[]={0,1,3,4,5}; // капот, бампер, две фары, решётка
constexpr int Steps=1440; // 12 с до перехода всех деталей в покой
constexpr double Wall=2.50,Back=2.55;
constexpr double Grades[]={0.,0.,.08,-.08}; // стена, горизонталь, подъём, спуск
constexpr auto Trial=PosadkaDamage::Bench[3];

inline std::vector<std::uint8_t> Read(const fs::path& File)
{
    std::ifstream In(File,std::ios::binary);
    if (!In) throw std::runtime_error(File.string());
    return {std::istreambuf_iterator<char>(In),{}};
}

inline Cloud Mesh(const fs::path& File)
{
    const auto Data=Read(File);
    std::vector<PosadkaBake::FSection> Sections;
    if (const auto* Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
    Cloud Out;
    for (const auto& S:Sections)
        for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            Out.push_back(Vec{-V.Position[1],V.Position[2],V.Position[0]}*.01);
        }
    if (Out.empty()) throw std::runtime_error("empty panel");
    return Out;
}

#ifndef PREVIOUS
struct Map final : Scene
{
    int Test=0;
    Cloud Source[Rack::Count];
    Cloud Skin(int I) const override { return SampleSkin(Source[I]); }

    bool Trace(Vec From,Vec To,Plane& Hit) const override
    {
        const Vec D=To-From;
        double Best=2.;
        const auto Try=[&](Vec A,Vec N,bool Fence)
        {
            const double Den=D.Dot(N);
            if (std::abs(Den)<1.e-12) return;
            const double T=(A-From).Dot(N)/Den;
            if (T<0. || T>1. || T>=Best) return;
            const auto P=From+D*T;
            if (Fence && (P.Y<0. || P.Y>2.5 || std::abs(P.X)>4.)) return;
            Best=T;
            Hit={P,N*((Den>0. ? -1.:1.)/Norm(N))};
        };
        Try({},{0,1,-Grades[Test]},false);
        if (!Test) for (double X:{Wall,Back}) Try({0,0,X},{0,0,-1},true);
        return Best<=1.;
    }
};
#else
struct Map { Cloud Source[Rack::Count]; };
#endif

inline Map FromPanels(const fs::path& Root,const std::string& Name)
{
    Map World;
    for (int I:Parts)
        World.Source[I]=Mesh(Root/(Name+"_"+std::to_string(I<3 ? I+1:I+2)+".p35"));
    return World;
}
}
