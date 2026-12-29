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
#include "ImpactMesh.h"

int main(int argc,char** argv)
{
    using namespace ImpactMesh;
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
