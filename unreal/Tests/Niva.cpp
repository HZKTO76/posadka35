// Полный проход от P35M «Классика» до 21213 и 2131, без сохранения панелей.
#include "../Source/PosadkaBake/Private/P35Niva.h"
#include "../Source/PosadkaBake/Private/P35Coachwork.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace PosadkaBake;
namespace fs=std::filesystem;
using Niva::Vec;

// Проверяем кривизну в координатах готового стекла. У прямоугольной
// кромки две касательные в углу образовали бы прямой угол.
static void Glazing(bool Extended)
{
    for (int K=0;K<(Extended ? 5 : 4);++K)
    {
        Niva::Car C{false,0,Extended};
        if (K<2) C.Screen(K!=0);
        else if (K<4) C.SideWindow(1,K==3);
        else C.RearDoor(1);
        assert(C.Valid);
        const auto& Pane=C.Out[2].Vertices;
        const auto Cols=std::find_if(Pane.begin(),Pane.end(),[](const auto& V)
            {return V.UV[1]<1.f;})-Pane.begin();
        assert(Cols>32 && Pane.size()%Cols==0);
        const int Last=int(Pane.size())-1;
        for (int Edge:{0,Last-int(Cols)+1}) for (int Side:{0,int(Cols)-1})
        {
            const int I=Edge+Side;
            const auto P=Niva::Point(Pane.at(I));
            const auto A=Niva::Point(Pane.at(I+(Side ? -1 : 1)))-P;
            const auto B=Niva::Point(Pane.at(I+(Edge ? -Cols : Cols)))-P;
            assert(A.Unit().Dot(B.Unit())<-.25);
        }
        const auto& Trim=C.Out[1].Vertices;
        assert(std::count_if(Trim.begin(),Trim.end(),[](const auto& V)
            {return V.Color[0]==0xd5 && V.Color[1]==0xdb && V.Color[2]==0xdf;})>200);
    }
}

static std::vector<uint8_t> Read(const fs::path& File,std::vector<FSection>& Parts)
{
    std::ifstream In(File,std::ios::binary|std::ios::ate);
    assert(In);
    std::vector<uint8_t> Bytes(std::size_t(In.tellg()));
    In.seekg(0);
    assert(In.read(reinterpret_cast<char*>(Bytes.data()),Bytes.size()));
    assert(!Parse(Bytes,Parts));
    return Bytes;
}

// Проверяем все новые поверхности, включая скругления, сетку арок и
// переход стекло-уплотнитель. Нормали UE направлены против обхода.
static void Winding(bool Police,bool Extended)
{
    Niva::Car Body{Police,-1,Extended};
    Body.Body();
    assert(Body.Valid);
    for (const auto& G:Body.Out)
        for (std::size_t I=0;I<G.Indices.size();I+=3)
        {
            const auto& A=G.Vertices.at(G.Indices[I]);
            const auto& B=G.Vertices.at(G.Indices[I+1]);
            const auto& C=G.Vertices.at(G.Indices[I+2]);
            const auto Face=(Niva::Point(B)-Niva::Point(A)).Cross(Niva::Point(C)-Niva::Point(A));
            assert(Face.Dot(Face)>1.e-13);
            const auto Normal=[](const auto& V){return Vec{V.Normal[0],V.Normal[1],V.Normal[2]};};
            if (Face.Dot(Normal(A)+Normal(B)+Normal(C))>=0.)
            {
                std::cerr<<"folded "<<A.Position[0]<<" "<<A.Position[1]<<" "<<A.Position[2]<<std::endl;
                std::abort();
            }
        }
}

// Сверяем фактически собранные кромки соседних панелей. Металл дверей
// разделён швом 3,6 мм, стойки и кромки рамок должны сходиться точно.
using Skins=std::array<std::vector<Vec>,15>;
static void CheckSeams(const Skins& Mesh,bool Extended)
{
    const double Extra=Extended ? 25. : 0.;
    const auto Find=[&](int K,Vec P,double Tolerance=.001)
    {
        return std::any_of(Mesh[K].begin(),Mesh[K].end(),[&](Vec Q)
        {
            return std::abs(P.X-Q.X)<.001 && std::abs(P.Z-Q.Z)<.001 && std::abs(P.Y-Q.Y)<Tolerance;
        });
    };
    for (int I=0;I<2;++I)
    {
        const int Side=I*2-1,Quarter=Extended ? 0 : 12+I;
        const auto Seam=[&](int Left,int Right,auto Station,double High)
        {
            int Lower=0,Upper=0;
            for (auto P:Mesh[Left])
            {
                if (Side*P.Y<64. || P.Z>High || std::abs(P.X+.18-Station(P.Z))>.001) continue;
                P.X+=.36;
                assert(Find(Right,P,.25));
                if (P.Z<=Niva::Belt) ++Lower; else ++Upper;
            }
            assert(Lower>=45 && (High==Niva::Belt || Upper>=12));
        };
        Seam(10+I,8+I,[&](double){return 68.+Extra;},Niva::Belt);
        Seam(12+I,10+I,[&](double){return Extended ? -4. : -42.;},Niva::Gutter);
        if (Extended) Seam(0,12+I,Niva::Car::RearEdge,Niva::Gutter);
        for (bool Back:{false,true})
            for (int J=0;J<=12;++J)
            {
                const double T=J/12.;
                auto P=Niva::Car::SideAt(Side,Niva::Car::GlassX(Back,T),T,0.);
                P.X+=Back ? -Extra : Extra;
                assert(Find(Back ? 14 : 0,P));
                assert(Find(Back ? Quarter : 10+I,P));
            }
        // Порог проёма пятой двери. Номер и стекло остаются на этой двери.
        for (int J=0;J<=22;++J)
        {
            assert(Find(0,{-177.-Extra,54.7*Side,64.+2.*J}));
            assert(Find(14,{-177.-Extra,54.3*Side,64.2+43.8*J/22.}));
        }
        // Продольный шов капота и крыла. У сеток разные шаги по X,
        // поэтому сравниваем высоту кромки капота с отрезками крыла.
        std::vector<std::pair<double,double>> Lip;
        for (const auto& P:Mesh[8+I])
            if (std::abs(P.Y-69.*Side)<.001 && P.Z>96.) Lip.emplace_back(P.X,P.Z);
        std::sort(Lip.begin(),Lip.end());
        int Matches=0;
        for (const auto& P:Mesh[1])
        {
            if (std::abs(P.Y-68.65*Side)>.001 || P.Z<Niva::Car::Deck(P.X-Extra)+1.) continue;
            auto R=std::lower_bound(Lip.begin(),Lip.end(),std::make_pair(P.X,0.));
            assert(R!=Lip.begin() && R!=Lip.end());
            const auto L=R-1;
            const double Z=std::lerp(L->second,R->second,(P.X-L->first)/(R->first-L->first));
            assert(std::abs(P.Z-Z)<.10);
            ++Matches;
        }
        assert(Matches>=33);
    }
    for (int J=0;J<=32;++J)
    {
        const Vec P{-150.-Extra,130.*(J/32.-.5),Niva::Gutter};
        assert(Find(0,P) && Find(14,P));
    }
}

static void Inspect(const fs::path& Root,int Panel,bool Police,bool Extended,Skins& Mesh)
{
    std::vector<FSection> Parts,Steering;
    const auto File=Panel<0 ? Root/"meshes"/"klassik.p35" : Root/"panels"/("klassik_"+std::to_string(Panel)+".p35");
    const auto Bytes=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    if (Panel<0)
    {
        const auto Wheel=Read(Root/"meshes"/"saray_steering.p35",Steering);
        assert(SplitSteering(1,Parts,Steering,Trimmed));
    }
    FRefinedSection Body,Arches;
    std::array<FRefinedSection,4> Hubs;
    if (!Panel) assert(FactoryBrake::Split(1,Parts,Body,Hubs));
    std::vector<std::vector<FVertex>> Fitted;
    Coachwork::SeatRails(1,Parts,Fitted);
    assert(Arch::Fit(1,Parts,Arches));
    std::vector<FRefinedSection> Storage;
    assert(RefineBody(Parts,Storage,6.,Arch::Detail(1)));
    assert(Coachwork::Dress(1,File.stem().string(),Parts,Storage));
    assert(Coachwork::ShapeBody(1,Storage));
    Coachwork::MarkGlass(Parts,Storage);
    assert(Coachwork::Finish(1,Parts,Storage));
    assert(!Niva::Build(Police,15,Parts,Storage));
    if (Extended) assert(Niva::Long(Panel,Parts,Storage));
    else assert(Niva::Build(Police,Panel,Parts,Storage));
    const double Extension=Extended ? 25. : 0.;
    assert(!Parts.empty() && Parts.size()==Storage.size());
    std::array<unsigned,27> Counts{};
    Vec Min{300,300,300},Max{-300,-300,-300};
    double ArchDistance=100.;
    for (std::size_t K=0;K<Parts.size();++K)
    {
        const auto& S=Parts[K];
        const auto& G=Storage[K];
        assert(!Counts.at(S.Material) && !G.Indices.empty() && G.Indices.size()%3==0);
        Counts[S.Material]=S.NumVertices;
        assert(S.NumVertices==G.Vertices.size() && S.NumIndices==G.Indices.size());
        assert(S.Vertices==G.View(S.Material).Vertices && S.Indices==G.View(S.Material).Indices);
        for (auto J:G.Indices) assert(J<S.NumVertices);
        for (const auto& V:G.Vertices)
        {
            const auto [X,Y,Z]=Niva::Point(V);
            if (Panel>=0 && S.Material==17) Mesh[Panel].push_back({X,Y,Z});
            Min={std::min(Min.X,X),std::min(Min.Y,Y),std::min(Min.Z,Z)};
            Max={std::max(Max.X,X),std::max(Max.Y,Y),std::max(Max.Z,Z)};
            assert(std::isfinite(X+Y+Z+V.UV[0]+V.UV[1]));
            const auto& N=V.Normal;
            assert(std::abs(std::hypot(N[0],N[1],N[2])-1.)<.01);
            if (S.Material==2) assert(V.UV[0]>=2.f && V.UV[0]<=3.f);
            if (S.Material==26)
            {
                assert(Police && Panel<=0 && std::abs(X+20)<12. && std::abs(Y)>21.);
                assert(Y<0 ? V.Color[2]>V.Color[0] : V.Color[0]>V.Color[2]);
            }
            if (S.Material==4) assert(X< -178.-Extension && std::abs(Y)>55. && Z>84. && Z<94.);
            if (S.Material==3) assert(X>179.+Extension && std::abs(Y)>48. && Z>71. && Z<89.);
            if (std::abs(Y)>61. && std::abs(Y)<84.1)
            {
                const double D=std::hypot(X-(X>0 ? Niva::Front+Extension : Niva::Rear-Extension),Z-Niva::Radius);
                assert(D>Niva::Radius+1.);
                if (S.Material==17) ArchDistance=std::min(ArchDistance,D);
            }
        }
    }
    assert(Min.X> -187.2-Extension && Max.X<187.2+Extension && Min.Z>21.9 && Max.Z<=176.);
    assert(Counts[1]);
    if (Panel<=0)
    {
        assert(Parts[0].Material==17 && Parts[1].Material==1);
        assert(Counts[4] && Counts[5] && Counts[2]);
        assert((Counts[26]>0)==Police);
        assert(std::abs(Max.Z-(Police ? 176. : 164.))<.01);
        assert(std::abs(Min.Z-22.)<.01);
    }
    if (Panel<0 || Panel==8 || Panel==9 || (Extended ? Panel==0 : Panel==12 || Panel==13))
        assert(std::abs(ArchDistance-Niva::Arch)<.01);
    if (Panel<0 || Panel==5 || Panel==6) assert(Counts[3] && Counts[5]);
    if (Panel>=10) assert(Counts[17] && Counts[2]);
    if (Panel==14) assert(Counts[18] && Min.Z<65. && Max.Z>159.);
    if (Panel==2) assert(Counts[18]);
    if (Panel<0) assert(std::abs(Max.X-Min.X-(Extended ? 424. : 374.))<.01);
    if (Extended)
    {
        if (Panel==10 || Panel==11) assert(Min.X>=-4. && Max.X<=93.);
        if (Panel==12 || Panel==13)
        {
            assert(Min.X>=-100. && Min.X< -99. && Max.X<=-4.);
            assert(ArchDistance>Niva::Arch+3.);
        }
        if (Panel==14) assert(std::abs(Max.X+175.)<.01);
    }
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    Glazing(false);
    Glazing(true);
    for (int Variant=0;Variant<3;++Variant)
    {
        const bool Police=Variant==1,Extended=Variant==2;
        Winding(Police,Extended);
        Skins Mesh;
        for (int Panel=-1;Panel<15;++Panel) Inspect(Root,Panel,Police,Extended,Mesh);
        CheckSeams(Mesh,Extended);
    }
    std::cout<<"21213/2131: 3 bodies, 45 panels, arches, seams, glazing, lights and winding OK\n";
}
