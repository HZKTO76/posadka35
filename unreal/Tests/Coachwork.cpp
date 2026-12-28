// Проверка геометрии, запекаемой для статических мешей UE.
// ./Coachwork [unreal/Content/PosadkaData [папка проверочных панелей для Blender [модель]]]
#include "../Source/PosadkaBake/Private/P35Lineup.h"
#include "../Source/PosadkaBake/Private/P35Arch.h"
#include "../Source/PosadkaBake/Private/P35FactoryBrake.h"
#include "../Source/PosadkaBake/Private/P35RoofRack.h"
#include "../Source/PosadkaBake/Private/P35Steering.h"
#include "../Source/PosadkaBake/Private/P35SamaraWheel.h"
#include "../Source/PosadkaBake/Private/P35Mounts.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
using namespace PosadkaBake;
namespace fs=std::filesystem;
using Coachwork::V3;

static V3 Point(const FVertex& V)
{
    return {V.Position[0],V.Position[1],V.Position[2]};
}
// На переднем стекле две резинки с опорами. Они остаются на каркасе
// после снятия капота. Старые прямые щётки не должны дублировать новые.
static void CheckWipers(int Id,int Panel,const std::vector<FSection>& Parts)
{
    if (Id!=0 && Id!=1 && Id!=10 && Id!=11 && !PosadkaLineup::Samara(Id)) return;
    const bool Eight=PosadkaLineup::Samara(Id);
    int Count[2]{};
    double Near[2]={100.,100.},Far[2]{};
    for (const auto& Part:Parts) if (Part.Material==1)
    {
        for (unsigned I=0;I<Part.NumVertices;++I)
        {
            const auto V=Part.Vertex(I);
            const auto [X,Y,Z]=Point(V);
            if (X<70. || X>110. || Z<91. || Z>108. || std::abs(Y)>64.) continue;
            using Coachwork::FrontTrim::Match;
            if (Id && V.Color[0]==3 && Match(V,.50,0.)) assert(false);
            if (V.Color[0]!=2 || V.Color[1]!=3 || V.Color[2]!=3 || !Match(V,.62,.01)) continue;
            const int Side=Y>0.;
            ++Count[Side];
            Near[Side]=std::min(Near[Side],std::abs(Y));
            Far[Side]=std::max(Far[Side],std::abs(Y));
        }
    }
    for (int S:{0,1})
    {
        if (Panel>0) assert(!Count[S]);
        else
        {
            assert(Count[S]>300);
            assert(Far[S]-Near[S]>(Eight ? 47. : 30.));
        }
    }
}

// Луч через низ фартука. На пяти поперечных сечениях штатная губа
// должна захватывать металл, не проваливаясь внутрь него целиком.
static void CheckApron(std::string_view Name,const std::vector<FSection>& Parts)
{
    const bool Bumper=Name=="mod_fbumper_0";
    if (!Bumper && !PosadkaEstate::SharedSplitter(Name)) return;
    for (double Y:{-51.1,-29.1,.17,29.1,51.1})
    {
        double Min=100.,Max=0.;
        for (const auto& S:Parts)
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            const auto A=Point(S.Vertex(S.IndexAt(I)));
            const auto B=Point(S.Vertex(S.IndexAt(I+1)))-A;
            const auto C=Point(S.Vertex(S.IndexAt(I+2)))-A;
            const double D=B.X*C.Y-B.Y*C.X;
            if (std::abs(D)<1.e-9) continue;
            const double X=204.3-A.X;
            const double U=(X*C.Y-(Y-A.Y)*C.X)/D,V=(B.X*(Y-A.Y)-B.Y*X)/D;
            if (U<0 || V<0 || U+V>1.) continue;
            const double Z=A.Z+U*B.Z+V*C.Z;
            Min=std::min(Min,Z);
            Max=std::max(Max,Z);
        }
        const double Corner=std::abs(Y)>40. ? .54 : 0.;
        if (Bumper) assert(Min>28.75+Corner && Min<28.96+Corner);
        else
        {
            assert(Min>26.2+Corner && Min<27.9+Corner);
            if (Name.back()=='0' || Name.back()=='1')
                assert(Max>29.0+Corner && Max<29.4+Corner);
        }
    }
    if (Name!="mod_splitter_2" && Name!="mod_splitter_4") return;
    for (int Side:{-1,1})
    {
        double Bottom=100.,Top=0.;
        for (const auto& S:Parts) for (unsigned I=0;I<S.NumVertices;++I)
        {
            const auto V=S.Vertex(I);
            if (S.Material!=1 || V.Position[1]*Side<0 || !EarlyClassic::Match(V,.40,.50)) continue;
            Bottom=std::min(Bottom,double(V.Position[2]));
            Top=std::max(Top,double(V.Position[2]));
        }
        assert(Bottom>27.8 && Bottom<28.1 && Top>40. && Top<40.6);
    }
}

static bool Flipped(V3 Before,V3 After)
{
    return Before.Dot(After)<=0 && Before.Dot(Before)>1.e-9;
}

// У наружной кромки и крыла должны совпасть даже промежуточные
// вершины, иначе при деформации в шве откроются мелкие треугольники.
static void CheckHems(const FRefinedSection& Raw,const FRefinedSection& Mesh,unsigned Edges,int Model)
{
    const auto Region=Arch::Detail(Model);
    std::map<Arch::Edge,unsigned> Matching;
    const auto Halve=[&](const auto& Self,const FVertex& A,const FVertex& B)->void
    {
        const auto D=Point(A)-Point(B);
        const auto Limit=Region.Limit(A.Position,B.Position,6.);
        if (D.Dot(D)>Limit*Limit)
        {
            const auto Mid=Refinement::Middle(A,B);
            Self(Self,A,Mid);
            Self(Self,Mid,B);
            return;
        }
        const auto L=Arch::Key(A),R=Arch::Key(B);
        assert(L!=R);
        Matching.emplace(std::minmax(L,R),0);
    };
    for (auto J=Raw.Indices.size()-18*Edges;J<Raw.Indices.size();J+=18)
        Halve(Halve,Raw.Vertices.at(Raw.Indices[J]),Raw.Vertices.at(Raw.Indices[J+1]));
    for (unsigned I=0;I<Mesh.Indices.size();I+=3)
        for (unsigned K=0;K<3;++K)
        {
            const auto& A=Mesh.Vertices[Mesh.Indices[I+K]];
            if (std::abs(A.Position[1])<65 || A.Position[2]>66) continue;
            const auto& B=Mesh.Vertices[Mesh.Indices[I+(K+1)%3]];
            const auto L=Arch::Key(A),R=Arch::Key(B);
            const auto It=Matching.find(std::minmax(L,R));
            if (It!=Matching.end()) ++It->second;
        }
    assert(Matching.size()>=Edges);
    for (const auto& Entry:Matching) assert(Entry.second==2);
}
static void Write(const fs::path& File,const std::vector<FSection>& Parts)
{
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

static unsigned Inspect(const fs::path& File,int Model,const fs::path& Output={},
                        const std::vector<FSection>* Steering=nullptr,bool Traffic=false,int Version=-1,int Panel=-1,
                        bool Expedition=false,const PosadkaSamara::Setup& Kit={},int Headlights=0,int Spoiler=0)
{
    std::vector<FSection> Parts;
    const auto Bytes=Read(File,Parts);
    std::vector<uint8_t> Trimmed;
    const bool Shell=File.parent_path().filename()=="panels" && File.stem().string().ends_with("_0");
    if (Steering)
    {
        assert(Model && PosadkaFleet::SplitIndex(File.stem().string())==Model);
        const auto Count=Parts.at(1).NumVertices;
        assert(SplitSteering(Model,Parts,*Steering,Trimmed));
        assert(Parts[1].NumVertices+PosadkaFleet::SteeringVertices==Count);
    }
    else if (Model && Shell)
        assert(Parts.at(1).Material==1); // В панели руль отделён ещё при экспорте.
    FRefinedSection Body;
    std::array<FRefinedSection,4> Hubs;
    if (Model && Shell) assert(FactoryBrake::Split(Model,Parts,Body,Hubs));
    unsigned Reversed=0,Changed=0;
    std::vector<std::vector<FVertex>> Fitted;
    {
        const auto Raw=Parts;
        const auto Seats=Coachwork::SeatRails(Model,Parts,Fitted);
        if (Model && (Steering || Shell) && Seats!=48 && Seats!=72)
        {
            std::cerr<<"SeatRails "<<File<<" changed "<<Seats<<std::endl;
            std::abort();
        }
        assert(Parts.size()==Raw.size());
        for (std::size_t K=0;K<Parts.size();++K)
        {
            const auto& S=Parts[K];
            const auto& R=Raw[K];
            assert(S.Material==R.Material && S.NumVertices==R.NumVertices && S.NumIndices==R.NumIndices);
            if (S.Vertices==R.Vertices) continue;
            std::vector<FVertex> RoofOnly;
            for (unsigned I=0;I<S.NumIndices;I+=3)
            {
                auto Area=[I](const FSection& P)
                {
                    const auto A=Point(P.Vertex(P.IndexAt(I)));
                    return (Point(P.Vertex(P.IndexAt(I+1)))-A).Cross(Point(P.Vertex(P.IndexAt(I+2)))-A);
                };
                if (!Flipped(Area(R),Area(S))) continue;
                // Лист крыши и профиль стоек исходно обращены внутрь.
                // При смене обхода проверяем направление всех трёх нормалей.
                if (RoofOnly.empty())
                {
                    RoofOnly.resize(R.NumVertices);
                    std::memcpy(RoofOnly.data(),R.Vertices,RoofOnly.size()*sizeof(FVertex));
                    assert(Roof::Fit(R,RoofOnly,!Model));
                }
                bool RoofFace=true;
                const auto Face=Area(S);
                for (unsigned J=I;J<I+3;++J)
                {
                    const auto Index=S.IndexAt(J);
                    const auto V=S.Vertex(Index),Old=R.Vertex(Index);
                    RoofFace&=std::memcmp(&RoofOnly[Index],&Old,sizeof(FVertex))!=0 &&
                        Face.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})<0.;
                }
                if (!RoofFace) ++Reversed;
            }
        }
    }
    FRefinedSection Arches;
    unsigned Edges=0;
    if (!Arch::Fit(Model,Parts,Arches,&Edges)) { std::cerr<<"Broken wheel opening "<<File<<std::endl; std::abort(); }
    if (Model && (Steering || Shell || File.stem().string().ends_with("_8") || File.stem().string().ends_with("_9")))
        assert(Edges>=(Steering ? 100u : Shell ? 50u : 25u));
    if (Edges)
    {
        // Проверяем направление каждой грани трёх рядов подворота.
        const auto PointAt=[&](unsigned I){ return Point(Arches.Vertices.at(Arches.Indices.at(I))); };
        for (unsigned I=unsigned(Arches.Indices.size())-18*Edges; I<Arches.Indices.size(); I+=3)
        {
            const auto Cross=(PointAt(I+1)-PointAt(I)).Cross(PointAt(I+2)-PointAt(I));
            const auto& N=Arches.Vertices[Arches.Indices[I]].Normal;
            assert(Cross.Dot({N[0],N[1],N[2]})<0);
        }
    }
    FRefinedSection Rack;
    if (!Model && (Shell || File.stem()=="saray_base" || File.stem()=="saray" || File.stem()=="saray_tuned"))
    {
        assert(RoofRack::Fit(Parts,Rack));
        assert(Rack.Vertices.size()>6*193);
    }
    const auto Lip=std::find_if(Parts.begin(),Parts.end(),[&](const auto& S)
    {
        return S.Vertices==reinterpret_cast<const std::uint8_t*>(Arches.Vertices.data());
    })-Parts.begin();
    std::vector<FRefinedSection> Storage;
    if (!RefineBody(Parts,Storage,Traffic ? Refinement::LimitCM : 6.,Arch::Detail(Traffic ? 0 : Model)))
    { std::cerr<<"Refine failed "<<File<<std::endl; std::abort(); }
    if (Edges && !Traffic) CheckHems(Arches,Storage.at(Lip),Edges,Model);
    assert(Coachwork::Dress(Model,File.stem().string(),Parts,Storage));
    const auto Original=Storage;
    if (!Coachwork::ShapeBody(Model,Storage)) { std::cerr<<"fold "<<File<<std::endl; std::abort(); }
    assert(Storage.size()==Original.size());
    for (std::size_t K=0;K<Storage.size();++K)
    {
        const auto& P=Storage[K];
        const auto& Old=Original[K].Vertices;
        assert(P.Vertices.size()==Old.size() && P.Indices==Original[K].Indices);
        for (unsigned I=0;I<Old.size();++I)
        {
            const auto& V=P.Vertices[I];
            assert(!std::memcmp(Old[I].UV,V.UV,sizeof(V.UV)) && !std::memcmp(Old[I].Color,V.Color,sizeof(V.Color)));
            const auto D=Point(V)-Point(Old[I]);
            assert(std::isfinite(D.Dot(D)) && D.Dot(D)<24.*24.);
            if (D.Dot(D)>.25) ++Changed;
            const double N=std::hypot(V.Normal[0],V.Normal[1],V.Normal[2]);
            assert(N<1.e-7 || std::abs(N-1.)<.001);
        }
        for (unsigned I=0;I<P.Indices.size();I+=3)
        {
            auto Area=[&](const auto& V)
            {
                const auto P0=Point(V[P.Indices[I]]);
                return (Point(V[P.Indices[I+1]])-P0).Cross(Point(V[P.Indices[I+2]])-P0);
            };
            const auto Before=Area(Old),After=Area(P.Vertices);
            if (Flipped(Before,After))
            {
                if (!Reversed) {
                    const auto A=Point(Old[P.Indices[I]]);
                    std::cerr<<"face "<<File<<' '<<A.X<<' '<<A.Y<<' '<<A.Z<<' '<<Before.Dot(Before)<<std::endl;
                }
                ++Reversed;
            }
        }
    }
    // Заднее стекло у седанов закреплено на каркасе, у хетчбэков
    // на пятой двери. Проверяем обе длинные кромки против их хорд.
    const bool Hatch=Model==2 || Model==3;
    const bool CheckPane=Model && (Steering || (Hatch ? File.stem().string().ends_with("_14") : Shell));
    if (CheckPane)
    {
        for (float Edge:{0.f,1.f})
        {
            std::vector<FVertex> Line;
            for (std::size_t K=0;K<Parts.size();++K)
                if (Parts[K].Material==2)
                    for (const auto& V:Storage[K].Vertices)
                        if (V.UV[0]==Edge && V.Position[0]<-70.f && V.Normal[0]<-.3f && std::abs(V.Normal[1])<.32f)
                            Line.push_back(V);
            assert(Line.size()>=7);
            std::sort(Line.begin(),Line.end(),[](const auto& A,const auto& B){return A.UV[1]<B.UV[1];});
            const auto Upper=Point(Line.front()),Lower=Point(Line.back());
            assert(Upper.Z-Lower.Z>30.);
            for (const auto& V:Line)
            {
                const double T=V.UV[1];
                const auto P=Point(V);
                assert(std::abs(P.Y-std::lerp(Upper.Y,Lower.Y,T))<1.);
                assert(std::abs(P.Z-std::lerp(Upper.Z,Lower.Z,T))<1.);
                assert(std::abs(P.X-std::lerp(Upper.X,Lower.X,T))<1.25);
            }
        }
    }
    Coachwork::MarkGlass(Parts,Storage);
    const auto CheckSplit=[](int,const auto& Group){ return !Group.empty(); };
    assert(BakeHeadlights(File.stem().string(),Parts,CheckSplit));
    assert(BakeMounts(File.stem().string(),Parts,CheckSplit));
    for (std::size_t K=0;K<Storage.size();++K)
        for (unsigned I=0;I<Parts[K].NumVertices;++I)
            assert(Parts[K].Vertex(I).UV[0]==Original[K].Vertices[I].UV[0]+(Parts[K].Material==2 ? 2.f : 0.f));
    if (Reversed) std::cerr<<File<<" flipped "<<Reversed<<std::endl;
    assert(Coachwork::Finish(Model,Parts,Storage));
    if (!Model && Panel==-1) Panel=Lineup::WorkshopPanel(File.stem().string());
    if (Version<0) Version=Model;
    if (Panel>=-1)
    {
        assert(Version>=0 && Version<PosadkaLineup::Count && PosadkaLineup::Cars[Version].Source==Model);
        const bool Trail=Expedition && PosadkaNiva::TrailPanel(Panel);
        int Style=int(Trail);
        if (PosadkaLineup::SamaraKit(Version))
            for (std::size_t I=0;I<Kit.size();++I)
                if (Panel==PosadkaSamara::Parts[I].Panel) Style=Kit[I];
        if (Panel==5 || Panel==6) Style=Headlights;
        if (Panel==PosadkaSamara::RearWing.Panel) Style=Spoiler;
        // Изолированная пара для BodyContour.py с одинаковой базой Tico SX.
#ifdef P35_BEFORE_CONTOUR
        if (!Lineup::BeforeContour(Version,Panel,Parts,Storage,Style))
#else
        // Повторяем BakeVersions → BakeSamaraKits для сменного бруса.
        const bool Rail=Panel==2 && Style && PosadkaLineup::ClassicStyle(Version);
        if (!Lineup::Build(Version,Panel,Parts,Storage,Rail ? 0 : Style) ||
            (Rail && !SamaraKits::Apply(Version,Panel,Style,Parts,Storage)))
#endif
        {
            std::cerr<<"Failed version "<<Version<<" panel "<<Panel<<" file "<<File<<std::endl;
            std::abort();
        }
        assert(!Parts.empty() && Parts.size()==Storage.size());
        CheckWipers(Version,Panel,Parts);
        if (Model && Panel<=0) assert(Parts.size()>=2 && Parts[1].Material==1);
        if (Model && Panel>=0)
        {
            const auto Has=[&](unsigned Id){
                return std::any_of(Parts.begin(),Parts.end(),[&](const auto& Sec){return Sec.Material==Id;});
            };
            if (Panel==0)
            {
                assert(Has(4));
                if (Version==PosadkaNiva::Model) assert(Has(3)==Trail);
            }
            if (Panel==5 || Panel==6) assert(Has(3));
            if (Version==PosadkaLineup::Kalina || Version==PosadkaLineup::Priora)
            {
                assert(Has(18)==(Panel==2 || Panel==14));
                assert(Has(4)==(Panel==0));
            }
            else if (Version==PosadkaLineup::Tico)
            {
                assert(Has(18)==(Panel==2 || Panel==3));
                assert(Has(4)==(Panel==0));
                assert(Has(2)==(Panel==0 || Panel>=10));
                if (Panel==2 || Panel==3) assert(Has(1) && Has(17)==(Style!=0));
            }
            else if (Version==PosadkaLineup::Lanos)
            {
                assert(Has(18)==(Panel==2 || Panel==14));
                assert(Has(4)==(Panel==0 || Panel==14));
                assert(Has(2)==(Panel==0 || Panel>=10));
                if (Panel==2 || Panel==3 || Panel==7) assert(Has(17) && Has(1));
            }
            else if (Version==PosadkaLineup::Fifteen || PosadkaLineup::TenFamily(Version))
            {
                assert(Has(18)==(Panel==2 || Panel==(Version==PosadkaLineup::Eleven ? 14 : 3)));
                assert(Has(4)==(Panel==0 || (Panel==14 && Version!=PosadkaLineup::Ten)));
            }
            if (PosadkaLineup::SamaraKit(Version) && Panel==2) assert(Has(3)==PosadkaSamara::HasFog(Version,Style));
            if (PosadkaLineup::RequiresEnamel(Version,Panel))
                assert(Has(17) || Has(19) || Has(20) || Has(21) || Has(22) || Has(23));
        }
        for (std::size_t K=0;K<Parts.size();++K)
        {
            const auto& S=Parts[K];
            assert(S.NumIndices && S.NumIndices%3==0 && S.NumVertices);
            assert(S.Vertices==reinterpret_cast<const std::uint8_t*>(Storage[K].Vertices.data()));
            for (unsigned J=0;J<S.NumIndices;++J) assert(S.IndexAt(J)<S.NumVertices);
            for (const auto& V:Storage[K].Vertices)
            {
                const auto P=Point(V);
                assert(std::isfinite(P.Dot(P)) && P.Dot(P)<300.*300.);
                assert(std::isfinite(V.Normal[0]+V.Normal[1]+V.Normal[2]));
            }
        }
    }
    if (!Model) CheckApron(File.stem().string(),Parts);
    if (!Output.empty()) Write(Output/File.filename(),Parts);
    if (Shell)
    {
        std::cout<<File.stem()<<" vertices moved >5mm: "<<Changed<<std::endl;
        assert(Changed>500);
    }
    return Reversed;
}

int main(int argc,char** argv)
{
    const fs::path Root=argc>1 ? argv[1] : "unreal/Content/PosadkaData";
    const fs::path Out=argc>2 ? argv[2] : "";
    if (!Out.empty()) fs::create_directories(Out);
    const int Version=argc>4 ? std::stoi(argv[4]) : -1;
    const bool Expedition=argc==6 && std::string_view(argv[5])=="--expedition";
    PosadkaSamara::Setup Kit{};
    if (Expedition && Version!=PosadkaNiva::Model) return 1;
    int Headlights=-1,Spoiler=-1;
    bool HasKit=false;
    for (int N=5;!Expedition && N<argc;++N)
    {
        const std::string_view Option=argv[N],Lamps="--headlights=";
        constexpr std::string_view Wing="--spoiler=";
        if (Option.starts_with(Wing))
        {
            if (!PosadkaSamara::HasSpoiler(Version) || Spoiler!=-1 || Option.size()!=Wing.size()+1) return 1;
            Spoiler=Option.back()-'0';
            if (Spoiler<0 || Spoiler>=PosadkaSamara::RearWing.Count) return 1;
            continue;
        }
        if (Option.starts_with(Lamps))
        {
            if (!PosadkaSamara::Paired(Version) || Headlights!=-1 || Option.size()!=Lamps.size()+1) return 1;
            Headlights=Option.back()-'0';
            if (Headlights<0 || Headlights>=PosadkaSamara::Headlamps[0].Count) return 1;
            continue;
        }
        // --samara=120 задаёт отдельно передний бампер, задний и решётку.
        constexpr std::string_view Flag="--samara=";
        if (HasKit || !PosadkaLineup::SamaraKit(Version) || !Option.starts_with(Flag) ||
            Option.size()!=Flag.size()+Kit.size()) return 1;
        HasKit=true;
        for (std::size_t I=0;I<Kit.size();++I) Kit[I]=Option[Flag.size()+I]-'0';
        if (!PosadkaSamara::Valid(Kit)) return 1;
    }
    const auto Meshes=Root/"meshes";
    std::vector<FSection> Steering;
    const auto WheelBytes=Read(Meshes/"saray_steering.p35",Steering);
    unsigned Reversed=0,Models=0;
    for (int Model:{3,6,4,5,0,1,2})
    {
        const std::string Name=Model ? PosadkaFleet::Cabin(Model).Id : "saray";
        if (argc>3 && Name!=argv[3]) continue;
        ++Models;
        if (!Out.empty() && argc>3 && (Version>=7 || Version==2 || Version==3 || Version==PosadkaLineup::Priora || Model==5))
        {
            const int I=Model==5 ? 5 : Version;
            const auto& E=PosadkaLineup::Cars[I];
            const auto& Origin=PosadkaFleet::Cabin(0).Pivot;
            const auto Pivot=PosadkaLineup::Layout(I).Pivot;
            if (PosadkaLineup::Samara(I))
            {
                FRefinedSection Rim,Needle;
                assert(SamaraWheel::Build(Rim) && SamaraCabin::Pointer(Needle));
                Write(Out/"samara_steering.p35",{Rim.View(1)});
                Write(Out/"samara_pointer.p35",{Needle.View(1)});
            }
            std::ofstream Meta(Out/"lineup.json");
            Meta<<"{\"source\":"<<E.Source<<",\"variant\":"<<I<<",\"base\":"<<E.Base<<",\"rgb\":"<<E.RGB
                <<",\"steeringOffset\":["<<Pivot.X-Origin.X<<","<<Pivot.Y-Origin.Y<<","<<Pivot.Z-Origin.Z<<"]"
                <<",\"widthScale\":"<<PosadkaLineup::WheelWidthScale(I)
                <<",\"cover\":\""<<(PosadkaLineup::SamaraRim(I) ? "samara" : PosadkaLineup::DaewooCover(I) ? E.Spec.Type : "")<<"\""
                <<",\"tyre\":\""<<(I==PosadkaLineup::Ten || I==PosadkaLineup::Eleven || I==PosadkaLineup::Kalina ? "lanos" : PosadkaLineup::Rim14(I) ? "vaz2112" : "")<<"\""
                <<",\"compact\":"<<(I==PosadkaLineup::Matiz ? "true" : "false")
                <<",\"niva\":"<<(PosadkaLineup::Offroad(I) ? "true" : "false")
                <<",\"expedition\":"<<(Expedition ? "true" : "false")
                <<",\"scale\":"<<PosadkaLineup::WheelScale(I)<<",\"hubs\":[";
            if (PosadkaLineup::CustomHubs(I)) for (int W=0;W<4;++W) {
                const auto Hub=PosadkaLineup::Hub(W,I);
                Meta<<(W ? ",[" : "[")<<Hub.X<<","<<Hub.Y<<","<<Hub.Z<<"]";
            }
            Meta<<"],\"gauges\":[";
            for (int J=0;J<PosadkaSamaraDials::Count(I);++J)
            {
                const auto Gauge=PosadkaSamaraDials::Get(I,J);
                const auto P=Gauge.Center;
                Meta<<(J ? ",[" : "[")<<P.X-PosadkaSamaraDials::Standoff<<","<<P.Y<<","<<P.Z<<","
                    <<Gauge.Angle(J ? 850. : 0.)<<","<<Gauge.Radius/PosadkaSamaraDials::ReferenceRadius<<"]";
            }
            Meta<<"]}\n";
        }
        for (int K=0;K<15;++K)
            Reversed+=Inspect(Root/"panels"/(Name+"_"+std::to_string(K)+".p35"),Model,Out,nullptr,false,
                              Version,K,Expedition,Kit,std::max(Headlights,0),std::max(Spoiler,0));
        if (Model)
            for (bool Traffic:{false,true})
                Reversed+=Inspect(Meshes/(Name+".p35"),Model,{},&Steering,Traffic,!Traffic && (Version==PosadkaLineup::Fifteen || PosadkaLineup::TenFamily(Version) || Version==18 || Version==19) ? Version : -1);
        for (double X:{-175.,-115.,-42.,30.,95.,130.,194.})
        for (double Z:{18.,37.,68.,84.,102.,133.})
        {
            auto L=Coachwork::Form(Model,X,-63.,Z),R=Coachwork::Form(Model,X,63.,Z);
            assert(std::abs(L.X-R.X)+std::abs(L.Y+R.Y)+std::abs(L.Z-R.Z)<1.e-8);
        }
    }
    if (argc>3)
    {
        if (!Models) { std::cerr<<"Unknown model "<<argv[3]<<std::endl; return 1; }
        return Reversed ? 1 : 0;
    }
    // Дополнительные ресурсы Bake и BakePanel не попадают в выгрузку Blender.
    for (const char* Variant:{"base","hood","lampL","lampR","grille","wingL","wingR","sideL","sideR",
                              "doorFL","doorFR","doorRL","doorRR","boot"})
        Reversed+=Inspect(Root/"panels"/(std::string("saray_")+Variant+".p35"),0);
    unsigned Modules=0;
    for (const auto& Entry:fs::directory_iterator(Meshes))
    {
        const auto& File=Entry.path();
        if (File.extension()!=".p35" || !Coachwork::WorkshopModule(File.stem().string())) continue;
        Reversed+=Inspect(File,0);
        ++Modules;
    }
    assert(Modules>=294); // Три сборки «Сарая» и 291 деталь без акустики салона.
    assert(Reversed==0);
    std::cout<<"Coachwork: 105 panels, 12 drive/traffic bodies, "<<Modules<<" workshop meshes\n";
}
