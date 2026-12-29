// Снимок P35M со смещениями поля UE до процедурных эффектов материала.
// C++20. Аргументы: runtime каталог_панелей выход шаги_120Гц скорость_м/с
// Вход — 15 панелей 2114 из Coachwork. Для 2104 вместо скорости укажите
// saray72 (16 м/с по нормали и -12 м/с вдоль кузова из Docs/Handoff).
// Для углового удара из CrashFields дописать --corner и номер варианта
// 0..23. В этом случае скорость в м/с обязательна. К примеру, 24 --corner 20.
// Для одинакового удара о стену на любой машине — wall70 --variant 7.
// Для воспроизведения BumperLoads после скорости указать --load, номер
// варианта и сторону (-1, 0, 1). Пример: 25 --load 14 -1.
// Для удара в столб как в BumperStrain указать, например, 19.4 --post 0 -1.
// Для повторного удара ВАЗ-2114 вместо скорости — doorway (проём)
// или doorpost (выступающая кромка), например «72 doorpost».
// hubs.csv содержит позы центров штатных колёс на ровной опоре.
// Сами шины, вращение от пробега и эффекты материала не экспортируются.
// wall70 — стенд «Стена», оптическая граница препятствия UE X=250 см.
// Для экспорта с b113131 используйте -DPREVIOUS.
#include "DebrisFixture.h"
#ifndef PREVIOUS
#include "BumperTrials.h"
#include "ClipTrack.h"
#include "DoorTrial.h"
#endif
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace
{
namespace fs=std::filesystem;
using PosadkaDamage::Field;
using PosadkaDamage::Point;
using PosadkaPanels::Pose;
using PosadkaSoft::Vec;
using U32=std::uint32_t;
struct Vertex { float P[3],N[3],UV[2]; unsigned char Color[4]; };
static_assert(sizeof(Vertex)==36);

Point Turn(const Pose& T,Point A)
{
    const Vec Q=T.Apply({-A.Y,A.Z,A.X});
    return {Q.Z,-Q.X,Q.Y};
}
void Store(float* Dest,Point P)
{
    if (!std::isfinite(P.Dot(P))) throw std::runtime_error("non-finite vertex");
    Dest[0]=float(P.X);
    Dest[1]=float(P.Y);
    Dest[2]=float(P.Z);
}
void Mesh(const fs::path& Src,const fs::path& Dest,const Field* Grid,const Pose& T)
{
    std::ifstream In(Src,std::ios::binary);
    In.exceptions(std::ios::failbit|std::ios::badbit);
    std::ofstream Out(Dest,std::ios::binary);
    Out.exceptions(std::ios::failbit|std::ios::badbit);
    auto Copy=[&](auto& X)
    {
        In.read(reinterpret_cast<char*>(&X),sizeof(X));
        Out.write(reinterpret_cast<const char*>(&X),sizeof(X));
    };
    U32 Header[3];
    Copy(Header);
    if (Header[0]!=0x4d353350 || Header[1]!=1 || Header[2]>256) throw std::runtime_error("bad P35M");
    const Point Origin{100*T.Origin.Z,-100*T.Origin.X,100*T.Origin.Y};
    for (U32 S=0;S<Header[2];++S)
    {
        U32 Section[3];
        Copy(Section);
        if (Section[1]>10000000 || Section[2]>60000000) throw std::runtime_error("bad section");
        std::vector<Vertex> V(Section[1]);
        In.read(reinterpret_cast<char*>(V.data()),sizeof(Vertex)*V.size());
        for (auto& A:V)
        {
            const Point P{A.P[0],A.P[1],A.P[2]},N{A.N[0],A.N[1],A.N[2]};
            Point D{},Axis=N;
            if (Grid)
            {
                D=Grid->At(P);
                const Point C=Grid->At(P,1)*N.X+Grid->At(P,2)*N.Y+Grid->At(P,3)*N.Z;
                if (C.Dot(C)>1.e-10) Axis=C*(1./C.Length());
            }
            Store(A.P,Origin+Turn(T,P+D));
            Store(A.N,Turn(T,Axis));
        }
        Out.write(reinterpret_cast<const char*>(V.data()),sizeof(Vertex)*V.size());
        std::vector<U32> F(Section[2]);
        In.read(reinterpret_cast<char*>(F.data()),sizeof(U32)*F.size());
        Out.write(reinterpret_cast<const char*>(F.data()),sizeof(U32)*F.size());
    }
}

template<class Rack>
void Export(const Rack& Panels,const Field& Frame,const std::string& Name,const fs::path& Src,const fs::path& Dest,
            PosadkaPanels::Frame Road)
{
    if (fs::equivalent(Src,Dest)) throw std::runtime_error("need a separate output");
    if (fs::exists(Src/"lineup.json")) fs::copy_file(Src/"lineup.json",Dest/"lineup.json",fs::copy_options::overwrite_existing);
    Field Scratch,Core;
    const Field* Shared=&Frame;
    if constexpr (requires { Panels.Foundation(Frame,Core); })
        Shared=&Panels.Foundation(Frame,Core);
    for (int K=0;K<15;++K)
    {
        const int I=K==4 ? -1 : K<4 ? K-1 : K-2;
        Pose T{};
        const Field* Grid=Shared;
        if (I>=0)
        {
            T=Panels.Get(I,Road);
            const bool Lamp=I==3 || I==4;
            if (const auto* Frozen=Panels.Frozen(I)) Grid=Frozen;
            // Тот же экспортёр можно скомпилировать с заголовками снимка 9f78081.
            if constexpr (requires { Panels.BuildLive(I,Frame,Scratch); })
            {
                if (Lamp) Grid=nullptr;
                else if (Panels.BuildLive(I,Frame,Scratch)) Grid=&Scratch;
            }
            else if (Lamp && T.Mode>=2) Grid=nullptr;
            std::cout<<I<<','<<T.Mode<<','<<Panels.Broken(I)<<','<<Panels.SheetBreaks(I)<<','
                     <<(!Grid ? "rigid":Grid==Shared ? "shared":Grid==&Scratch ? "sheet":"frozen")<<'\n';
        }
        const std::string File=Name+"_"+std::to_string(K)+".p35";
        Mesh(Src/File,Dest/File,Grid,T);
    }
}
}

int main(int argc,char** argv)
{
#ifndef PREVIOUS
    // --sequence перед runtime. По каталогу на каждый шаг 120 Гц,
    // плюс исходная поза 0. Тот же профиль установки, что в BumperLoads.
    const bool Sequence=argc>1 && std::string(argv[1])=="--sequence";
    if (Sequence) { --argc; ++argv; }
#endif
    const bool Corner=argc==8 && std::string(argv[6])=="--corner";
    const bool Variant=argc==8 && std::string(argv[6])=="--variant";
    bool Load=false,Door=false;
#ifndef PREVIOUS
    DoorTrial::Stand Stand;
    Door=argc==6 && (std::string(argv[5])=="doorway" || std::string(argv[5])=="doorpost");
    if (Door && std::string(argv[5])=="doorway") Stand.Test=DoorTrial::Trial::Aperture;
    int Side=0;
    const bool Post=argc==9 && std::string(argv[6])=="--post";
    Load=Post || (argc==9 && std::string(argv[6])=="--load");
    if (Load)
    {
        const std::string Arg=argv[8];
        if (Arg!="-1" && Arg!="0" && Arg!="1") return 2;
        Side=std::stoi(Arg);
        if (Post && !Side) return 2;
    }
#endif
    if (argc!=6 && !Corner && !Variant && !Load) return 2;
    const int Steps=std::stoi(argv[4]);
    const bool Wagon=std::string(argv[5])=="saray72";
    const bool Wall=std::string(argv[5])=="wall70";
    if (((Wagon || Wall) && (Corner || Load)) || (Variant && !Wall)) return 2;
    const int Id=Corner || Variant || Load ? std::stoi(argv[7]) : Wagon ? 0 : 3;
    if (Id<0 || Id>=PosadkaLineup::Count) return 2;
    const auto& Entry=PosadkaLineup::Cars[Id];
    const int Model=PosadkaPanels::Profile(Id,Entry.Base);
    const std::string Name=PosadkaDamage::Bodies::File(Entry.Source);
    constexpr auto Trial=DebrisFixture::Trial;
    const double Speed=Door ? 16. : Wall ? Trial.Speed : Wagon ? 16. : std::stod(argv[5]);
    if (Steps<1 || Steps>1200 || !(Speed>=2. && Speed<=40.)) return 2;
    PosadkaDamage::Bodies Car;
    std::ifstream In(fs::path(argv[1])/(std::string(PosadkaDamage::Bodies::File(Entry.Base))+".soft"),std::ios::binary);
    const std::vector<std::uint8_t> Bytes(std::istreambuf_iterator<char>(In),{});
    if (!Car.Load(Entry.Base,Bytes) || !Car.Select(Entry.Base,Id)) return 1;
    // В режиме --corner учитываем скорость, которую наследуют оторванные детали.
    using PosadkaPanels::Frame;
    const auto Road=Corner ? Frame{1.,-2.,.4,.31,6.,-3.} : Frame{};
    const double Front=PosadkaPanels::Shapes[Model].FrontBumper;
    const Vec P=Wall ? Vec{Trial.Centre.X,Trial.Centre.Y,Trial.Centre.Z} : Corner ? Vec{-.59,.45,Front-.05} : Wagon ? Vec{.22,.58,2.15} : Vec{.59,.45,2.02};
    const Vec N=Wall ? Vec{Trial.Normal.X,Trial.Normal.Y,Trial.Normal.Z} : Corner ? Vec{.6,0,-.8} : Wagon ? Vec{0.,0.,-1.} : Vec{-.6,0.,-.8};
    const double Width=Wall ? Trial.Radius : Wagon ? .16 : .19,Slide=Corner ? 6. : Wagon ? -12. : 0.;
#ifndef PREVIOUS
    DebrisFixture::Map World;
    if (Wall || Load) World=DebrisFixture::FromPanels(argv[2],Name);
    if (Load) BumperTrials::Hit(Car,Model,Side,Speed,Post);
    else
#endif
    if (!Door)
    {
        Car.Shell().Hit(P,N,Speed,Width,Slide);
        Car.Panels().Hit(Model,P,N,Speed,Width,Slide);
    }
#ifndef PREVIOUS
    if (Sequence && !Load && !Wall) return 2;
    const auto Hubs=[&](const fs::path& Folder)
    {
        std::ofstream Out(Folder/"hubs.csv");
        Out.precision(17);
        Out<<"corner,x,y,z,dx,dy,dz,toe\n";
        for (int I=0;I<4;++I)
        {
            const auto H=PosadkaDamage::StockHub(Id,I);
            const auto D=Car.AtStrut(I,PosadkaDamage::StrutSite(I,H));
            // На плоскости RestStroke компенсирует смятие по вертикали.
            Out<<I<<','<<H.X+D.Shift.X<<','<<H.Y+D.Shift.Y<<','<<H.Z<<','
               <<D.Shift.X<<','<<D.Shift.Y<<','<<D.Shift.Z<<','<<D.Toe<<'\n';
        }
        if (!Out.flush()) throw std::runtime_error("incomplete hubs.csv");
    };
    const auto FrameAt=[&](int Tick)
    {
        const auto Folder=fs::path(argv[3])/std::to_string(Tick);
        fs::create_directories(Folder);
        if (!Car.Refresh()) throw std::runtime_error("invalid body field");
        Export(Car.Panels(),Car.Grid,Name,argv[2],Folder,Road);
        ClipTrack::Write(Car.Panels(),Folder);
        Hubs(Folder);
    };
    if (Sequence) FrameAt(0);
#endif
    for (int I=0;I<Steps;++I)
    {
#ifndef PREVIOUS
        if (Door) { Stand.Advance(Car,I); continue; }
#endif
        Car.Shell().Step(PosadkaDrive::StepTime);
#ifndef PREVIOUS
        Car.Panels().Step(PosadkaDrive::StepTime,Car.Shell(),Road,(Wall || Load) ? &World:nullptr);
        if (Sequence) FrameAt(I+1);
#else
        Car.Panels().Step(PosadkaDrive::StepTime,Car.Shell(),Road);
#endif
    }
#ifndef PREVIOUS
    if (Sequence) return 0;
#endif
    if (!Car.Refresh()) return 1;
    fs::create_directories(argv[3]);
#ifndef PREVIOUS
    Hubs(argv[3]);
#endif
    std::cout<<"panel,mode,broken_mount_mask,broken_links,field\n";
    Export(Car.Panels(),Car.Grid,Name,argv[2],argv[3],Road);
}
