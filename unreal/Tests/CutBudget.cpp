// Из unreal/ — c++ -std=c++20 -O3 Tests/CutBudget.cpp -o Saved/CutBudget
// Saved/CutBudget <путь к 16 штатным P35M> [samara] [число циклов по 48 случаев] [--heel]
// Измеряем четыре последовательных вызова Cut::Open на одном потоке.
// Чтение, копирование, экспорт, очередь рендера и компоненты UE вне замера.
#include "CutStock.h"
#include <chrono>
#include <ctime>
#include <iostream>
#include <string_view>

using namespace CutTest;

int main(int Argc,char** Argv)
try
{
    // Measure the supported casing variant used by the torn-wheel component.
    // The subsequent SupportHeel, rendering and uploading stay outside the timer.
    const bool Heel=Argc>2 && std::string_view(Argv[Argc-1])=="--heel";
    if (Heel) --Argc;
    if (Argc<2 || Argc>4) return 2;
    const fs::path Root=Argv[1];
    const std::string Name=Argc>2 ? Argv[2] : "samara";
    const bool Trail=Name=="niva_trail";
    const int Cycles=Argc>3 ? std::stoi(Argv[3]) : 1;
    if (Cycles<1 || Cycles>100) return 2;
    const Tyre Left(Root/("stock_"+Name+"_tyre_l.p35")),Right(Root/("stock_"+Name+"_tyre_r.p35"));
    std::cout<<"profile,repeat,phase,pattern,clock_us,elapsed_us,vertices,faces,max_retained_bytes\n";
    for (int R=-2;R<Cycles*48;++R)
    {
        const int Phase=(R+48)%24;
        const bool Together=(R+48)%48>=24;
        std::size_t Nodes=0,Faces=0,MaxBytes=0;
        double CPU=0.,Elapsed=0.;
        for (int I=0;I<4;++I)
        {
            const auto& T=I%2 ? Right : Left;
            Cut::Mesh M;
            M.Nodes.reserve(T.Data.Nodes.size()+Cut::ExtraNodes);
            M.Nodes.assign(T.Data.Nodes.begin(),T.Data.Nodes.end());
            M.Indices=T.Data.Indices;
            const int Step=Together ? Phase : (Phase+6*I)%24;
            const double Angle=(Step-12)*std::numbers::pi/12.;
            const auto C=std::clock();
            const auto Start=std::chrono::steady_clock::now();
            const bool Changed=Cut::Open(M,I%2 ? 1. : -1.,T.Flange,Angle,1.,true,false,Trail,Heel);
            Elapsed+=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-Start).count();
            CPU+=1.e6*double(std::clock()-C)/CLOCKS_PER_SEC;
            if (!Changed) throw std::runtime_error("inactive stock tyre cut");
            Nodes+=M.Nodes.size();
            Faces+=M.Indices.size()/3;
            MaxBytes=std::max(MaxBytes,M.Nodes.capacity()*sizeof(Cut::Vertex)+
                             M.Indices.capacity()*sizeof(std::uint32_t));
        }
        if (R>=0) std::cout<<Name<<','<<R/48<<','<<Phase<<','<<(Together ? "same" : "quarter")
                           <<','<<CPU<<','<<Elapsed<<','<<Nodes<<','<<Faces<<','<<MaxBytes<<'\n';
    }
    return std::cout ? 0 : 1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 1;
}
