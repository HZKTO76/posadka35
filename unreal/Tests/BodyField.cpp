// Запись точных полей UE для контрольной визуализации без видеокарты.
#include "../Source/Posadka35/PosadkaSoft.h"
#include "../Source/Posadka35/PosadkaBench.h"
#include <array>
#include <cassert>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

using namespace PosadkaDamage;
using PosadkaSoft::Body;

static void Apply(Body& B, Field& F, const Scenario& S)
{
    const auto V=[](Point P){return PosadkaSoft::Vec{P.X,P.Y,P.Z};};
    B.Hit(V(S.Centre),V(S.Normal),S.Speed,S.Radius,S.Slip);
    F.Scratch(V(S.Centre),V(S.Normal),S.Slip,S.Speed,S.Radius);
}

static void Sheet(const Body& B,Field& F)
{
    // Параллельный перенос всех узлов не должен порождать складок.
    auto V=B.Rest();
    for (auto& P:V) P=P+PosadkaSoft::Vec{-.05,.03,.04};
    assert(F.Update(V));
    for (int I=0;I<Field::Band;++I)
        assert((F.Texels[I].Vector()-Point{4,5,3}).Length()<1e-5);

    // Укоротим передний свес на 28%. Длина трёх продольных полос листа
    // над каркасом должна сохраняться за счёт пластических сгибов.
    V=B.Rest();
    const double Back=100*V[(Field::NZ-9)*Field::NX*Field::NY].Z, Front=100*V.back().Z-8;
    for (auto& P:V) P.Z-=.28*std::max(0.,P.Z-Back*.01);
    assert(F.Update(V));
    double Secondary=0.;
    std::cout<<"Hood arc / span:";
    for (double Y:{-47.,0.,47.})
    {
        double Peak=0.,Valley=100.,Arc=0.;
        Point Prev{};
        for (int I=0;I<=100;++I)
        {
            const Point P{Back+(Front-Back)*I/100.,Y,100.};
            const Point D=F.At(P);
            Peak=std::max(Peak,D.Z);
            if (I>60)
            {
                Valley=std::min(Valley,D.Z);
                Secondary=std::max(Secondary,D.Z-Valley);
            }
            if (I>0) Arc+=(P+D-Prev).Length();
            Prev=P+D;
        }
        const double Ratio=Arc/(Front-Back);
        assert(Ratio>.94 && Ratio<1.04 && Peak>20 && Peak<38);
        assert(std::abs(F.At({Back,Y,100}).Z)<2. && std::abs(F.At({Front,Y,100}).Z)<4.);
        std::cout<<" "<<Ratio;
    }
    assert(Secondary>4 && Secondary<12);
    std::cout<<", second fold "<<Secondary<<" cm\n";
}

static void Scrapes(const Body& B,Field& F)
{
    // По правой двери. Положительное скольжение при нормали +X в Three
    // должно идти к задней оси в UE, отрицательное — к передней.
    const PosadkaSoft::Vec Contact{-.8,.56,0}, Normal{1,0,0};
    const Point Back{-55,80,56}, Front{55,80,56};
    F.Scratch(Contact,Normal,0,12,.19);
    F.Scratch(Contact,Normal,12,0,.19);
    assert(F.Update(B.Rest()) && F.At(Back).Length()==0);
    F.Scratch(Contact,Normal,12,7,.19);
    assert(F.Update(B.Rest()));
    const auto Dent=F.At(Back);
    assert(Dent.Y<-.7 && F.At(Front).Length()==0 && F.At({-55,-80,56}).Length()==0);
    assert(F.At({-55,80,98}).Length()==0);
    int Marks=0;
    for (int I=0; I<Field::Band; ++I)
    {
        const auto Pressure=F.Texels[I+Field::Band].A;
        if (Pressure<=.01f) continue;
        const double Centre=170.*F.Texels[I+2*Field::Band].A/Pressure;
        assert(Pressure<=1.f && Centre>51. && Centre<57.);
        ++Marks;
    }
    assert(Marks>20 && Marks<500);
    // Повторный кадр не копит глубину. Следы переживают смену модели.
    Field Saved;
    Saved.CopyScratches(F);
    assert(F.Update(B.Rest()) && (F.At(Back)-Dent).Length()==0);
    F.Scratch(Contact,Normal,-12,7,.19);
    assert(F.Update(B.Rest()) && F.At(Front).Y<-.7 && F.At(Back).Y<-.7);
    assert(F.Init(B.Rest()) && F.Update(B.Rest()) && F.At(Back).Length()==0);
    F.CopyScratches(Saved);
    assert(F.Update(B.Rest()) && (F.At(Back)-Dent).Length()==0 && F.At(Front).Length()==0);
    F.ClearScratches();
    assert(F.Update(B.Rest()) && F.At(Back).Length()==0);
}

// Тот же косой удар с частотой подачи кадров от 30 до 180 Гц.
// На общих отметках времени проверяем вектор смятия и разрыв связей.
// Воспроизведение в Blender: --bake saray.soft hit.bin 180 91 .22 .58 2.15 0 0 -1 16 .16 -12
static void ObliqueRebound(Body& B,Field& F)
{
    constexpr Point Corner{201.,-75.,56.};
    std::array<Point,15> Reference{};
    std::array<int,15> Breaks{};
    for (int Hz:{180,120,60,30})
    {
        B.Reset();
        B.Hit({.22,.58,2.15},{0,0,-1},16.,.16,-12.);
        double Peak=0.;
        for (int I=1;I<=Hz/2;++I)
        {
            B.Step(1./Hz);
            assert(F.Update(B.Positions()));
            const auto P=F.At(Corner);
            Peak=std::max(Peak,-P.X);
            if (I%(Hz/30)) continue;
            const auto K=I/(Hz/30)-1;
            if (Hz==180)
            {
                Reference[K]=P;
                Breaks[K]=B.BrokenBeams();
            }
            else
            {
                assert((P-Reference[K]).Length()<1.e-4);
                assert(B.BrokenBeams()==Breaks[K]);
            }
        }
        const double Permanent=-F.At(Corner).X;
        assert(!B.Active() && B.BrokenBeams()>0);
        assert(Permanent>30. && Peak>Permanent+6. && Peak<85.);
        std::cout<<"Oblique 72 km/h at "<<Hz<<" Hz, sampled peak "<<Peak
                 <<" cm, residual "<<Permanent<<" cm, broken "<<B.BrokenBeams()<<"\n";
    }
    B.Reset();
    assert(F.Update(B.Positions()));
}

static void Test(Body& B, Field& F)
{
    Sheet(B,F);
    Scrapes(B,F);
    ObliqueRebound(B,F);
    assert(F.Update(B.Rest()));
    for (const auto& P:F.Texels) assert(P.A==0);
    const Point Corner{215,-78,90};
    assert(F.At(Corner).Length()==0 && std::abs(F.At(Corner,1).X-1)<1e-8);
    B.Hit({-.58,.45,2.15},{0,0,-1},19,.19);
    for (int Frame=0;Frame<36;++Frame)
    {
        B.Step(1./60);
        assert(F.Update(B.Positions()));
        for (const auto& V:F.Texels)
        {
            assert(std::isfinite(V.X+V.Y+V.Z+V.A));
            assert(V.A>=0 && V.A<=1);
            assert(V.Vector().Length()<240);
        }
    }
    assert(F.At({204,58,50}).X<-7);
    assert(F.At({204,58,50}).X<F.At({204,-58,50}).X);
    assert(F.At({-185,0,54}).Length()<4);
    std::cout<<"Field OK, 4x32x16x16, dent "<<-F.At({204,58,50}).X<<" cm, far end "<<F.At({-185,0,54}).Length()<<" cm\n";
    B.Reset();
    assert(F.Update(B.Positions()));
    for (const auto& S:Bench)
    {
        for (int I=0;I<Field::Band;++I) assert(F.Texels[I].Vector().Length()==0);
        Apply(B,F,S);
        assert(B.Active());
        for (int Frame=0;Frame<95;++Frame) B.Step(1./180);
        assert(F.Update(B.Positions()));
        const auto UE=[](Point P){return Point{P.Z,-P.X,P.Y};};
        const Point P=UE(S.Centre)*100, N=UE(S.Normal);
        const auto Depth=F.At(P).Dot(N);
        std::cout<<S.Name<<"  "<<Depth<<" cm\n";
        if (S.Slip)
        {
            assert(Depth>.15 && Depth<5.);
            assert(std::any_of(F.Texels.begin()+Field::Band,F.Texels.begin()+2*Field::Band,
                [](Pixel A){return A.A>.25;}));
        }
        else assert(Depth>8 && Depth<145);
        F.ClearScratches();
        B.Reset();
        assert(F.Update(B.Positions()));
    }
}

int main(int Argc,char** Argv)
{
    const bool Preset=Argc==5 && std::string(Argv[1])=="--preset";
    const bool Bake=Preset || (Argc>=4 && std::string(Argv[1])=="--bake");
    const int Input=Bake ? 2 : 1;
    std::ifstream In(Argc>Input ? Argv[Input] : "unreal/Content/PosadkaData/runtime/saray.soft",std::ios::binary);
    std::vector<std::uint8_t> Data(std::istreambuf_iterator<char>(In),{});
    Body B;
    Field F;
    if (!B.Load(Data) || !F.Init(B.Rest())) return 2;
    if (!Bake) { Test(B,F); return 0; }
    // --bake saray.soft поля.bin Гц кадров X Y Z nx ny nz скорость_м_с полуширина_м [скольжение_м_с]
    const auto Val=[&](int I,double D){return Argc>I ? std::atof(Argv[I]) : D;};
    const double Fps=Preset ? 180 : Val(4,120), Frames=Preset ? 96 : Val(5,60);
    if (!(Fps>0 && Fps<=2200 && Frames>0 && Frames<=2200)) return 3;
    std::ofstream Out(Argv[3],std::ios::binary);
    if (Preset)
    {
        const std::string Index(Argv[4]);
        if (Index.size()!=1 || Index[0]<'0' || Index[0]-'0'>=int(std::size(Bench))) return 3;
        Apply(B,F,Bench[Index[0]-'0']);
    }
    else B.Hit({Val(6,0),Val(7,.5),Val(8,2.15)}, {Val(9,0),Val(10,0),Val(11,-1)}, Val(12,20),Val(13,.22),Val(14,0));
    for (int Frame=0; Frame<Frames; ++Frame)
    {
        if (!F.Update(B.Positions())) return 4;
        Out.write(reinterpret_cast<const char*>(F.Texels.data()),std::streamsize(sizeof(Pixel)*F.Texels.size()));
        B.Step(1./Fps);
    }
    return Out.flush() ? 0 : 5;
}
