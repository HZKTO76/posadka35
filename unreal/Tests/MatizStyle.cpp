// ./MatizStyle [каталог] — при наличии пути выгрузить изменённые панели
// в каталоги по номеру стиля для подмены в экспорте Coachwork ... klin 20.
#include "../Source/PosadkaBake/Private/P35Matiz.h"
#include "../Source/PosadkaBake/Private/P35MatizMotor.h"
#include "../Source/PosadkaBake/Private/P35MatizCabin.h"
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <set>

namespace
{
using namespace PosadkaBake;
using Niva::Point;
using Niva::Vec;
namespace fs=std::filesystem;

void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
    fs::create_directories(File.parent_path());
    std::ofstream Out(File,std::ios::binary);
    auto U32=[&](std::uint32_t V){ Out.write(reinterpret_cast<const char*>(&V),4); };
    Out.write("P35M",4);
    U32(1); U32(std::uint32_t(Parts.size()));
    for (const auto& S:Parts)
    {
        U32(S.Material); U32(S.NumVertices); U32(S.NumIndices);
        Out.write(reinterpret_cast<const char*>(S.Vertices),S.NumVertices*sizeof(FVertex));
        Out.write(reinterpret_cast<const char*>(S.Indices),S.NumIndices*4);
    }
    assert(Out);
}

void CheckUnderbody()
{
    // При одном тангаже минимум по машине равен минимуму по её частям.
    // Запекаем каждую панель один раз, включая мотор и салон.
    constexpr int Steps=21,FrontCount=PosadkaMatiz::Variants(2),RearCount=PosadkaMatiz::Variants(3);
    using Heights=std::array<double,Steps>;
    const auto Pitch=[](int K){return (K-10)*.0024;};
    const auto Measure=[&](int Panel,int Style,Heights& Low)
    {
        std::vector<FSection> Parts;
        std::vector<FRefinedSection> Storage;
        assert(Matiz::Build(Panel,Parts,Storage,Style));
        assert(MatizMotor::Build(Panel,Parts,Storage));
        assert(MatizCabin::Build(Panel,Parts,Storage));
        for (int K=0;K<Steps;++K)
        {
            const double Sn=std::sin(Pitch(K)),Cs=std::cos(Pitch(K));
            for (const auto& Section:Storage) for (const auto& V:Section.Vertices)
            {
                const auto P=Point(V);
                Low[K]=std::min(Low[K],26.6+P.X*Sn+(P.Z-26.6)*Cs);
            }
        }
    };
    Heights Base;
    Base.fill(std::numeric_limits<double>::infinity());
    for (int Panel=0;Panel<PosadkaMatiz::PanelCount;++Panel)
        if (Panel!=2 && Panel!=3) Measure(Panel,0,Base);
    std::array<Heights,FrontCount> Front;
    std::array<Heights,RearCount> Rear;
    Front.fill(Base);
    Rear.fill(Base);
    for (int F=0;F<FrontCount;++F) Measure(2,F,Front[F]);
    for (int R=0;R<RearCount;++R) Measure(3,R,Rear[R]);
    double MaxError=0.;
    for (int F=0;F<FrontCount;++F) for (int R=0;R<RearCount;++R) for (int K=0;K<Steps;++K)
    {
        const double Actual=std::min(Front[F][K],Rear[R][K]);
        const double Estimate=PosadkaMatiz::Underbody(F,R,Pitch(K));
        const double Error=std::abs(Estimate-Actual);
        if (!(Error<=.001)) std::cerr<<"front "<<F<<" rear "<<R<<" pitch "<<Pitch(K)
            <<" mesh "<<Actual<<" underbody "<<Estimate<<" error "<<Error<<" cm\n";
        assert(Error<=.001);
        MaxError=std::max(MaxError,Error);
    }
    std::cout<<"Matiz underbody: "<<FrontCount*RearCount*Steps<<" combinations, max error "<<MaxError<<" cm\n";
}

struct PanelMesh
{
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    double Low=200.,High=0.,Front=-200.,Rear=200.,Width=0.;
    bool HasTip=false;
    unsigned Triangles=0;
    PanelMesh(int Panel,int Style)
    {
        assert(Matiz::Build(Panel,Parts,Storage,Style));
        assert(MatizMotor::Build(Panel,Parts,Storage));
        assert(MatizCabin::Build(Panel,Parts,Storage));
        assert(!Parts.empty() && Parts.size()==Storage.size() && Parts.front().Material==17);
        for (unsigned K=0;K<Parts.size();++K)
        {
            const auto& G=Storage[K];
            const auto& S=Parts[K];
            assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
            assert(S.NumVertices && S.NumIndices && S.NumIndices%3==0);
            Triangles+=S.NumIndices/3;
            for (const auto& V:G.Vertices)
            {
                const auto [X,Y,Z]=Point(V);
                assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
                Low=std::min(Low,Z);
                High=std::max(High,Z);
                Width=std::max(Width,std::abs(Y));
                if (Panel==2 && Z<21.3) Front=std::max(X,Front);
                if (Panel==14 && Z>135.) Rear=std::min(X,Rear);
                if (Panel==3 && X< -160.)
                {
                    double Radius=std::hypot(Y+36.8,Z-17.94);
                    if (Style==PosadkaMatiz::TurboRear) Radius=std::min(Radius,std::hypot(Y+45.4,Z-17.94));
                    // В вырезе юбки допускается только стенка насадки.
                    // Внутри радиуса трубы торец закрыт уже за её концом.
                    if ((Style==3 || Style==PosadkaMatiz::TurboRear) && S.Material==1 && X< -167. && Radius<=3.6)
                    {
                        assert(X< -172.2 || Radius>2.23);
                        if (X< -178. && Radius>3.) HasTip=true;
                    }
                    else assert(Radius>3.4);
                }
                if (Panel==2 || Panel==3)
                    assert(std::hypot(X-(Panel==2 ? 105.75 : -128.75),Z-26.6)>31.98);
            }
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                const auto& A=G.Vertices.at(S.IndexAt(I));
                const auto& B=G.Vertices.at(S.IndexAt(I+1));
                const auto& C=G.Vertices.at(S.IndexAt(I+2));
                const auto N=(Point(C)-Point(A)).Cross(Point(B)-Point(A));
                for (const auto* V:{&A,&B,&C})
                {
                    const Vec Normal{V->Normal[0],V->Normal[1],V->Normal[2]};
                    assert(std::abs(Normal.Dot(Normal)-1.)<.0001);
                    if (!(N.Dot(Normal)>0.))
                        std::cerr<<"panel "<<Panel<<" style "<<Style<<" material "<<S.Material<<" tri "<<I/3
                                 <<" at "<<A.Position[0]<<","<<A.Position[1]<<","<<A.Position[2]<<" dot "<<N.Dot(Normal)<<"\n";
                    assert(N.Dot(Normal)>0.);
                }
            }
        }
    }
    const FSection* Material(unsigned Id) const
    {
        for (const auto& S:Parts) if (S.Material==Id) return &S;
        return nullptr;
    }
    void Unchanged(const PanelMesh& Stock,unsigned Id) const
    {
        const auto* A=Material(Id);
        const auto* B=Stock.Material(Id);
        assert(A && B && A->NumVertices==B->NumVertices && A->NumIndices==B->NumIndices);
        assert(!std::memcmp(A->Vertices,B->Vertices,A->NumVertices*sizeof(FVertex)));
        assert(!std::memcmp(A->Indices,B->Indices,A->NumIndices*sizeof(std::uint32_t)));
    }
    bool Tint(unsigned Id,unsigned RGB) const
    {
        const auto* S=Material(Id);
        if (!S) return false;
        for (unsigned I=0;I<S->NumIndices;++I)
        {
            const auto V=S->Vertex(S->IndexAt(I));
            if (unsigned((V.Color[0]<<16)|(V.Color[1]<<8)|V.Color[2])==RGB) return true;
        }
        return false;
    }
    void Shared(const PanelMesh& Stock,int Panel) const
    {
        if (Panel==2 || Panel==3)
        {
            // Накладки и противотуманки у штатного бампера отдельные.
            // Контролируем общие узлы верхней части и посадку номера.
            if (Panel==2) Unchanged(Stock,Niva::Plate.Id);
            std::set<std::array<float,3>> PaintNodes;
            for (const auto& V:Storage.front().Vertices)
                PaintNodes.insert({V.Position[0],V.Position[1],V.Position[2]});
            unsigned SharedNodes=0;
            for (const auto& V:Stock.Storage.front().Vertices)
                SharedNodes+=unsigned(PaintNodes.erase({V.Position[0],V.Position[1],V.Position[2]}));
            assert(SharedNodes>=400);
            return;
        }
        assert(Parts.size()==Stock.Parts.size() && Triangles>Stock.Triangles);
        for (unsigned K=0;K<Parts.size();++K)
        {
            const auto& S=Parts[K];
            const auto& T=Stock.Parts[K];
            assert(S.Material==T.Material);
            std::set<std::array<float,3>> Points;
            for (const auto& V:Storage[K].Vertices)
                Points.insert({V.Position[0],V.Position[1],V.Position[2]});
            for (const auto& V:Stock.Storage[K].Vertices)
            {
                assert(Points.contains({V.Position[0],V.Position[1],V.Position[2]}));
            }
        }
    }
    void Mounts(const PanelMesh& Stock,bool Sprint) const
    {
        // Не допускаем «парения» спойлера при изменении профиля рамки.
        // Оба края основания каждого крепления должны попадать точно в узлы
        // штамповки. Считаем только новые вершины, без самой двери.
        using Key=std::array<float,3>;
        std::set<Key> Rail,Contact;
        for (const auto& V:Stock.Storage.front().Vertices) if (V.Position[2]>120.)
            Rail.insert({V.Position[0],V.Position[1],V.Position[2]});
        for (std::size_t K=0;K<Storage.size();++K)
            for (auto I=Stock.Storage[K].Vertices.size();I<Storage[K].Vertices.size();++I)
            {
                const auto& P=Storage[K].Vertices[I].Position;
                const Key XYZ{P[0],P[1],P[2]};
                assert(P[0]>-174.75 && P[2]<151.8);
                if (Rail.contains(XYZ)) Contact.insert(XYZ);
            }
        assert(Contact.size()==(Sprint ? 2*3*2 : 33*2));
        for (int I=2;I<=34;++I)
        {
            if (Sprint && (std::abs(I-18)<12 || std::abs(I-18)>14)) continue;
            for (double T:{0.,1.})
            {
                const auto P=Matiz::Shell::HatchRail(I/36.,T);
                assert(Contact.contains({float(P.X),float(P.Y),float(P.Z)}));
            }
        }
    }
};
}

int main(int Argc,char** Argv)
{
    CheckUnderbody();
    std::vector<FSection> Parts;
    std::vector<FRefinedSection> Storage;
    constexpr std::array<int,PosadkaMatiz::PanelCount> Counts{4,5,6,5,1,10,10,1,5,5,3,3,3,3,4};
    for (int Panel=0;Panel<PosadkaMatiz::PanelCount;++Panel)
    {
        const auto* Slot=PosadkaMatiz::ForPanel(Panel);
        assert(PosadkaMatiz::Variants(Panel)==Counts[Panel] && (!Slot || Slot->Count<=Counts[Panel]));
        assert(!Matiz::Build(Panel,Parts,Storage,-1));
        assert(!Matiz::Build(Panel,Parts,Storage,Counts[Panel]));
    }
    std::set<std::string> Checked;
    const auto Save=[&](int Panel,int Style,const PanelMesh& Mesh)
    {
        const auto Name=PosadkaMatiz::Asset(Panel,Style);
        assert(Name!=PosadkaMatiz::Asset(Panel,0));
        assert(Checked.insert(Name).second);
        if (Argc>1) Write(fs::path(Argv[1])/std::to_string(Style)/("klin_"+std::to_string(Panel)+".p35"),Mesh.Parts);
        std::cout<<"Matiz "<<Panel<<" / "<<Style<<": "<<Mesh.Triangles<<" triangles\n";
    };
    const PanelMesh Plain(0,0),Rails(0,1);
    Rails.Shared(Plain,0);
    assert(Rails.High<=153. && Rails.High>=151.);
    Save(0,1,Rails);
    for (int Panel:{2,3,14})
    {
        const PanelMesh Stock(Panel,0),Line(Panel,1),Sprint(Panel,2);
        if (Panel==14) assert(Sprint.Rear<Line.Rear-3. && Sprint.High>Line.High+2.);
        else
        {
            assert(Stock.Low>Line.Low+2. && Sprint.Low<Line.Low-2. && Sprint.Low>12.);
            if (Panel==2) assert(Sprint.Front>Line.Front+2.);
        }
        for (int I:{1,2})
        {
            const auto& Mesh=I==1 ? Line : Sprint;
            Mesh.Shared(Stock,Panel);
            if (Panel==14) Mesh.Mounts(Stock,I==2);
            Save(Panel,I,Mesh);
        }
        const int Last=Counts[Panel]-1;
        const PanelMesh Boost(Panel,Last);
        Boost.Shared(Stock,Panel);
        if (Panel==14) Boost.Mounts(Stock,false);
        else
        {
            assert(Boost.Low>11. && Boost.Low<Line.Low);
            if (Panel==3) assert(Boost.HasTip);
        }
        Save(Panel,Last,Boost);
        if (Panel==14) continue;
        const PanelMesh Deep(Panel,3);
        assert(Deep.Low>12. && Deep.Low<Line.Low-2. && Deep.Triangles>Stock.Triangles);
        if (Panel==2)
        {
            const PanelMesh Closed(Panel,4);
            assert(Stock.Material(Niva::Lens.Id));
            Line.Unchanged(Sprint,Niva::Lens.Id);
            for (const auto* Mesh:{&Deep,&Closed})
            {
                Mesh->Unchanged(Stock,Niva::Plate.Id);
                assert(!Mesh->Material(Niva::Lens.Id));
            }
            assert(Deep.Front>Sprint.Front+2. && Closed.Low==Stock.Low);
            Save(2,4,Closed);
        }
        else assert(Deep.HasTip && !Stock.HasTip && !Line.HasTip && !Sprint.HasTip);
        Save(Panel,3,Deep);
    }
    for (int Panel:{5,6})
    {
        const PanelMesh Stock(Panel,0),Long(Panel,1),Short(Panel,2),Sport(Panel,3);
        for (const auto* Mesh:{&Long,&Short})
        {
            Mesh->Shared(Stock,Panel);
            Mesh->Unchanged(Stock,Niva::Lamp.Id);
            Mesh->Unchanged(Stock,Niva::Lens.Id);
            assert(Mesh->Tint(1,0x020204));
        }
        assert(Long.High>Short.High && Short.High>Stock.High+5.);
        assert(Long.Width>Short.Width && Short.Width>Stock.Width+3.);
        Sport.Unchanged(Stock,Niva::Paint.Id);
        assert(Sport.High==Stock.High && Sport.Width==Stock.Width && !Sport.Tint(1,0x020204));
        assert(Sport.Tint(Niva::Lamp.Id,0x334054) && Sport.Tint(Niva::Lens.Id,0x252e39));
        Save(Panel,1,Long);
        Save(Panel,2,Short);
        Save(Panel,3,Sport);
        for (int Style=4;Style<PosadkaMatiz::LampCount;++Style)
        {
            const auto& Lamp=PosadkaMatiz::DarkLamp(Style) ? Sport : Stock;
            const PanelMesh Trim(Panel,Style);
            Trim.Unchanged(Lamp,Niva::Paint.Id);
            Trim.Unchanged(Lamp,Niva::Lamp.Id);
            Trim.Unchanged(Lamp,Niva::Lens.Id);
            assert(Trim.Tint(1,0x020204) && Trim.High>Lamp.High+4. && Trim.Width>Lamp.Width+2.);
            Save(Panel,Style,Trim);
        }
    }
    for (int Panel:{1,8,9,10,11,12,13})
    {
        const PanelMesh Stock(Panel,0);
        for (int Style:{1,2})
        {
            if (!PosadkaMatiz::Effective(Panel,Style)) continue;
            const PanelMesh Printed(Panel,Style);
            Printed.Unchanged(Stock,Niva::Paint.Id);
            if (Panel>=10) Printed.Unchanged(Stock,Niva::Glass.Id);
            assert(Printed.Triangles>Stock.Triangles && Printed.Tint(1,0x100b13));
            assert(Printed.Tint(1,Style==1 ? 0xf54f92 : 0xdf063d));
            Save(Panel,Style,Printed);
        }
    }
    for (int Panel:{0,1,8,9}) for (int I:{0,1})
    {
        const int Style=Panel ? 3+I : 2+I;
        const PanelMesh Base(Panel,Panel ? 2*I : I),Wide(Panel,Style);
        assert(Wide.Triangles>Base.Triangles);
        if (!Panel) Wide.Unchanged(Base,Niva::Glass.Id);
        if (Panel==1) Wide.Unchanged(Base,Niva::Paint.Id);
        if (Panel>=8) assert(Wide.Width>Base.Width+3.);
        if (Panel && I) assert(Wide.Tint(1,0xdf063d));
        Save(Panel,Style,Wide);
    }
    assert(Checked.size()==50);
    for (int Panel=0;Panel<PosadkaMatiz::PanelCount;++Panel)
        for (int Style=1;Style<Counts[Panel];++Style)
        {
            const auto Name=PosadkaMatiz::Asset(Panel,Style);
            const bool Stock=Style==1 && (Panel==1 || Panel==8 || Panel==9);
            assert(PosadkaMatiz::Effective(Panel,Style)==(Stock ? 0 : Style));
            const auto Base="panel_matiz_"+std::to_string(Panel);
            assert(PosadkaMatiz::Asset(Panel,0)==Base);
            assert(Name==(Stock ? Base : Base+"_style"+std::to_string(Style)));
            assert(Checked.contains(Name)==!Stock);
        }
}
