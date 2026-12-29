// g++ -std=c++20 -O3 Tests/PlateClearance.cpp -o plate
// ./plate Content/PosadkaData/runtime Saved/Guides/fleet/3 [--baseline] [--folds]
// Номер ВАЗ-2114 и две детали за ним. Все расчёты в локальных см UE.
#include "BumperTrials.h"
#include "DamageSampling.h"
#include <iomanip>

namespace
{
using namespace ReleaseMesh;

PanelMesh Front(const fs::path& Root,int File,bool Holder=false)
{
    const auto Data=Read(Root/("torp_"+std::to_string(File)+".p35"));
    std::vector<PosadkaBake::FSection> Sections;
    if (auto Error=PosadkaBake::Parse(Data,Sections)) throw std::runtime_error(Error);
    PanelMesh Out;
    for (const auto& S:Sections)
    {
        if (File==2 && (S.Material==18)==Holder) continue;
        std::vector<unsigned> MapIndex(S.NumVertices,~0u);
        const auto Vertex=[&](unsigned I)
        {
            const auto V=S.Vertex(I);
            return Point{V.Position[0],V.Position[1],V.Position[2]};
        };
        for (unsigned I=0;I<S.NumIndices;I+=3)
        {
            Triangle T{S.IndexAt(I),S.IndexAt(I+1),S.IndexAt(I+2)};
            auto A=Vertex(T[0]);
            Box Bounds{A,A};
            Bounds.Add(Vertex(T[1]));
            Bounds.Add(Vertex(T[2]));
            // Передняя часть основания и вставки, с запасом по смятию.
            if (Bounds.Hi.X<155. || Bounds.Lo.Z>90.) continue;
            for (auto& J:T)
            {
                auto& Index=MapIndex[J];
                if (Index==~0u)
                {
                    if (S.Material!=20 && !((S.Material==18 || S.Material==1) && S.Vertex(J).Color[3]>=128))
                        throw std::runtime_error("unexpected shader branch");
                    Index=unsigned(Out.Rest.size());
                    Out.Rest.push_back(Vertex(J));
                }
                J=Index;
            }
            Out.Faces.push_back(T);
        }
    }
    if (File==2 && !Holder && Out.Rest.size()!=67) throw std::runtime_error("plate mesh changed");
    if (Out.Faces.empty()) throw std::runtime_error("missing section");
    Out.Split(0,unsigned(Out.Faces.size()));
    Out.Now.resize(Out.Rest.size());
    Out.Bounds.resize(Out.Faces.size());
    return Out;
}

void Place(PanelMesh& Mesh,const Field& Grid,Pose T,bool Folds)
{
    if (!Folds) return Mesh.Update(&Grid,T);
    auto Undo=Mesh.Rest;
    for (auto& P:Mesh.Rest) P=P+DamageSampling::Metal(Grid,P);
    Mesh.Update(nullptr,T);
    Mesh.Rest.swap(Undo);
}

// Растеризация по нормали знака. Сравниваем интерполированные глубины
// на шаге 5 мм, а сквозные проходы измеряем отдельно на самих гранях.
struct Projection
{
    static constexpr int W=108,H=26;
    Point Center,N,Y,Z;
    double Plate[H][W]{},Back[H][W]{};
    explicit Projection(const PanelMesh& Sign)
    {
        Point Across{},Up{};
        for (unsigned I=0;I<Sign.Rest.size();++I)
        {
            Center=Center+Sign.Now[I]*(1./Sign.Rest.size());
        }
        for (unsigned I=0;I<Sign.Rest.size();++I)
        {
            Across=Across+(Sign.Now[I]-Center)*Sign.Rest[I].Y;
            Up=Up+(Sign.Now[I]-Center)*(Sign.Rest[I].Z-41.9);
        }
        Y=Across*(1./Across.Length());
        N=Y.Cross(Up);
        N=N*(1./N.Length());
        Z=N.Cross(Y);
        if (!std::isfinite(Z.Length())) throw std::runtime_error("collapsed plate");
        for (int J=0;J<H;++J) for (int I=0;I<W;++I) Plate[J][I]=Back[J][I]=-1.e9;
        Render(Sign,Plate);
    }
    void Render(const PanelMesh& Mesh,double (&Depth)[H][W]) const
    {
        std::vector<Point> Local;
        Local.reserve(Mesh.Now.size());
        for (const auto& V:Mesh.Now)
        {
            const auto D=V-Center;
            Local.push_back({D.Dot(N),2.*D.Dot(Y)+.5*(W-1),2.*D.Dot(Z)+.5*(H-1)});
        }
        for (const auto& T:Mesh.Faces)
        {
            const auto A=Local[T[0]],B=Local[T[1]],C=Local[T[2]];
            const int Left=std::max(0,int(std::ceil(std::min({A.Y,B.Y,C.Y}))));
            const int Right=std::min(W-1,int(std::floor(std::max({A.Y,B.Y,C.Y}))));
            if (Left>Right) continue;
            const int Low=std::max(0,int(std::ceil(std::min({A.Z,B.Z,C.Z}))));
            const int High=std::min(H-1,int(std::floor(std::max({A.Z,B.Z,C.Z}))));
            if (Low>High) continue;
            const auto E=B-A,F=C-A;
            const double Area=E.Cross(F).X;
            if (std::abs(Area)<1.e-10) continue;
            for (int J=Low;J<=High;++J) for (int I=Left;I<=Right;++I)
            {
                const Point Q{0.,I-A.Y,J-A.Z};
                const double U=Q.Cross(F).X/Area,V=E.Cross(Q).X/Area;
                if (U>=-1.e-7 && V>=-1.e-7 && U+V<=1.0000001)
                    Depth[J][I]=std::max(Depth[J][I],A.X+U*E.X+V*F.X);
            }
        }
    }
};

bool Report(const PanelMesh& Sign,const PanelMesh& Shell,const PanelMesh& Insert,const PanelMesh& Holder,bool Folds)
{
    Projection View(Sign);
    View.Render(Shell,View.Back);
    View.Render(Insert,View.Back);
    // Максимум изменения расстояния между любой парой вершин знака.
    double Distortion=0.,Plane=0.;
    for (unsigned I=0;I<Sign.Now.size();++I)
    {
        Plane=std::max(Plane,std::abs((Sign.Now[I]-View.Center).Dot(View.N)));
        for (unsigned J=0;J<I;++J)
        {
            const double Length=(Sign.Rest[I]-Sign.Rest[J]).Length();
            Distortion=std::max(Distortion,std::abs(Length-(Sign.Now[I]-Sign.Now[J]).Length()));
        }
    }
    int Samples=0,Hidden=0;
    double Peak=-1.e9;
    for (int J=0;J<View.H;++J) for (int I=0;I<View.W;++I)
    {
        if (View.Plate[J][I]<-1.e8) continue;
        ++Samples;
        if (View.Back[J][I]<-1.e8) continue;
        const double Gap=View.Back[J][I]-View.Plate[J][I];
        Hidden+=Gap>=0.;
        Peak=std::max(Peak,Gap);
    }
    if (Samples<2000) throw std::runtime_error("missing plate area");
    if (Sign.Mode<2 && Peak<-1.e8) throw std::runtime_error("missing backing");
    const unsigned A=Sign.Count(Shell),B=Sign.Count(Insert);
    std::cout<<','<<A<<','<<B<<','<<Samples<<','<<Hidden<<',';
    if (Peak>-1.e8) std::cout<<10.*Peak;
    std::cout<<','<<10.*Distortion<<','<<10.*Plane;
    for (auto& Row:View.Back) for (auto& D:Row) D=-1.e9;
    View.Render(Holder,View.Back);
    double Clearance=1.e9;
    for (int J=0;J<View.H;++J) for (int I=0;I<View.W;++I)
        if (View.Plate[J][I]>-1.e8 && View.Back[J][I]>-1.e8)
            Clearance=std::min(Clearance,View.Plate[J][I]-View.Back[J][I]);
    if (Clearance>1.e8) throw std::runtime_error("missing plate holder");
    const unsigned Hits=Sign.Count(Holder);
    std::cout<<','<<Hits<<','<<10.*Clearance;
    const double Tolerance=Folds ? .025 : .001;
    return !A && !B && !Hits && Clearance>0. && !Hidden && Distortion<Tolerance && Plane<Tolerance;
}
}

int main(int Argc,char** Argv)
try
{
    using namespace ReleaseMesh;
    const bool Folds=Argc>=4 && std::string(Argv[Argc-1])=="--folds";
    const bool Before=Argc-int(Folds)==4 && std::string(Argv[3])=="--baseline";
    if (Argc-int(Folds)-int(Before)!=3) return 2;
    bool Good=true;
    Bodies Car;
    if (!Car.Load(3,Read(fs::path(Argv[1])/"torp.soft")) || !Car.Select(3,3))
        throw std::runtime_error("body");
    const auto World=FromPanels(Argv[2],"torp");
    auto Sign=Front(Argv[2],2),Shell=Front(Argv[2],0),Insert=Front(Argv[2],4);
    auto Holder=Front(Argv[2],2,true);
    auto& Rack=Car.Panels();
    Field Core,Live,HalfBase,HalfCover;
    std::vector<Point> Check;
    for (const auto* Mesh:{&Shell,&Insert})
        for (auto P:Mesh->Rest)
            if (P.X>166. && std::abs(P.Y)<54. && P.Z<68.) Check.push_back(P);
    if (Check.empty()) throw std::runtime_error("no backing samples");
    std::cout<<"mps,side,pole,tick,mode,mask,shell,insert,samples,hidden,peak_mm,pair_mm,plane_mm,holder_hits,holder_gap_mm,checks,inverted,min_det\n"
             <<std::fixed<<std::setprecision(4);
    for (double Speed:{19.4,13.,25.})
    for (int Side:{1,-1,0})
    for (bool Pole:{true,false})
    {
        if (!Side && Pole) continue;
        BumperTrials::Hit(Car,3,Side,Speed,Pole);
        for (int Step=0;Step<=120;++Step)
        {
            if (Step)
            {
                Car.Shell().Step(PosadkaDrive::StepTime);
                Rack.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
            }
            if (!Car.Refresh()) throw std::runtime_error("refresh");
            const auto T=Rack.Get(1,{});
            const auto& Base=Rack.Foundation(Car.Grid,Core);
            const Field* Grid=Rack.Frozen(1);
            if (!Grid) Grid=Rack.BuildLive(1,Car.Grid,Live) ? &Live:&Base;
            if (Folds)
            {
                HalfBase.Texels=Base.Texels;
                HalfCover.Texels=Grid->Texels;
                DamageSampling::ToHalf(HalfBase);
                DamageSampling::ToHalf(HalfCover);
            }
            Place(Sign,Folds ? HalfCover:*Grid,T,Folds);
            Place(Holder,Folds ? HalfCover:*Grid,T,Folds);
            Place(Shell,Folds ? HalfBase:Base,{},Folds);
            Place(Insert,Folds ? HalfBase:Base,{},Folds);
            std::cout<<Speed<<','<<Side<<','<<Pole<<','<<Step<<','<<T.Mode<<','<<Rack.Broken(1);
            Good&=Report(Sign,Shell,Insert,Holder,Folds);
            unsigned Bad=0;
            double Min=1.e8;
            for (auto P:Check)
            {
                const Point Move=Base.At(P);
                const auto Column=[&](Point U) { return U+(Base.At(P+U*.01)-Move)*100.; };
                const double Det=Column({1,0,0}).Dot(Column({0,1,0}).Cross(Column({0,0,1})));
                if (!std::isfinite(Det)) throw std::runtime_error("invalid field");
                Bad+=Det<=0.;
                Min=std::min(Min,Det);
            }
            Good&=Bad==0;
            std::cout<<','<<Check.size()<<','<<Bad<<','<<Min<<'\n';
        }
    }
    if (!std::cout.flush()) throw std::runtime_error("incomplete output");
    return (Good || Before) ? 0 : 1;
}
catch (const std::exception& Error)
{
    std::cerr<<Error.what()<<'\n';
    return 2;
}
