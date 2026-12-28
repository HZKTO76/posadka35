// Из unreal, C++20. ./GrilleClearance Content/PosadkaData/runtime Saved/ContactReview/fleet
// С --fleet480 проверяются все 24 модели на каждом подшаге решателя.
// ВАЗ-2110, удар о стену по Bench[3]. Измеряем минимальный зазор между
// бампером (Rack 1 / P35M 2) и решёткой (Rack 5 / P35M 7) после отрыва обеих
// деталей на каждом шаге 120 Гц вплоть до покоя, не менее секунды после удара.
// Внешние выпуклые оболочки включают воздух в зазорах и здесь не используются.
#include "ReleaseMesh.h"
#include <iomanip>

namespace
{
using namespace ReleaseMesh;
double Squared(Point P) { return P.Dot(P); }

// Минимум квадрата расстояния между двумя отрезками, в том числе
// вырожденными. Если проекция выходит за конец, пересчитываем второй
// параметр на границе. Для параллельных начинаем от конца первого.
double Segments(Point P,Point Q,Point S,Point T)
{
    const auto U=Q-P,V=T-S,R=P-S;
    const double A=Squared(U),B=U.Dot(V),C=Squared(V),D=U.Dot(R),E=V.Dot(R);
    double X=0.,Y=0.;
    if (A>1.e-20)
    {
        const double Den=Squared(U.Cross(V));
        if (Den>1.e-25) X=std::clamp((B*E-C*D)/Den,0.,1.);
        if (C>1.e-20) Y=(B*X+E)/C;
        if (Y<=0.) { Y=0.; X=std::clamp(-D/A,0.,1.); }
        if (Y>=1.) { Y=1.; X=std::clamp((B-D)/A,0.,1.); }
    }
    else if (C>1.e-20) Y=std::clamp(E/C,0.,1.);
    return Squared(R+U*X-V*Y);
}

double Separation(const Box& A,const Box& B)
{
    const auto L=A.Lo-B.Hi,H=B.Lo-A.Hi;
    return Squared({std::max({L.X,H.X,0.}),std::max({L.Y,H.Y,0.}),std::max({L.Z,H.Z,0.})});
}

// Учитываем проекцию вершины только внутри грани. Граница проверена
// всеми девятью сочетаниями рёбер, включая параллельные и вырожденные.
double VertexPlane(Point X,const Face& F)
{
    const auto U=F.B-F.A,V=F.C-F.A,N=U.Cross(V),R=X-F.A;
    const double L=Squared(N),B=R.Cross(V).Dot(N),C=U.Cross(R).Dot(N);
    if (L<1.e-24 || B<0. || C<0. || B+C>L) return 1.e20;
    const double D=R.Dot(N);
    return D*D/L;
}

void Nearest(const PanelMesh& A,const PanelMesh& B,unsigned I,unsigned J,double& Best)
{
    const auto& L=A.Tree[I];
    const auto& R=B.Tree[J];
    if (Separation(L.Bounds,R.Bounds)>=Best) return;
    if (L.Left && (!R.Left || L.End-L.Begin>R.End-R.Begin))
    {
        Nearest(A,B,L.Left,J,Best);
        Nearest(A,B,L.Right,J,Best);
        return;
    }
    if (R.Left)
    {
        Nearest(A,B,I,R.Left,Best);
        Nearest(A,B,I,R.Right,Best);
        return;
    }
    for (unsigned X=L.Begin;X<L.End;++X)
    {
        if (Separation(A.Bounds[X],R.Bounds)>=Best) continue;
        for (unsigned Y=R.Begin;Y<R.End;++Y)
        {
            if (Separation(A.Bounds[X],B.Bounds[Y])>=Best) continue;
            const auto F=A.Get(X),G=B.Get(Y);
            const Point P[]={F.A,F.B,F.C},Q[]={G.A,G.B,G.C};
            for (int K=0;K<3;++K)
            {
                Best=std::min({Best,VertexPlane(P[K],G),VertexPlane(Q[K],F)});
                for (int U=0;U<3;++U)
                    Best=std::min(Best,Segments(P[K],P[(K+1)%3],Q[U],Q[(U+1)%3]));
            }
        }
    }
}

bool Run(const fs::path& Runtime,const fs::path& Root,int Id,bool Fleet)
{
    static_assert(PosadkaDrive::StepTime==1./120.);
    const auto& Model=PosadkaLineup::Cars[Id];
    const auto File=Runtime/(std::string(Bodies::File(Model.Base))+".soft");
    Bodies Car;
    if (!Car.Load(Model.Base,Read(File)) || !Car.Select(Model.Base,Id))
        throw std::runtime_error(File.string());
    const auto Dir=Root/std::to_string(Id);
    const std::string Name=Bodies::File(Model.Source);
    const auto World=FromPanels(Dir,Name);
    PanelMesh Trim,Grille;
    Trim.Load(Dir/(Name+"_2.p35"));
    Grille.Load(Dir/(Name+"_7.p35"));
    auto& Parts=Car.Panels();
    Hit(Car,Profile(Id,Model.Base));
    Field Temp;
    bool Good=true,Started=false;
    for (int Tick=1;Tick<=Steps;++Tick)
    {
        Car.Shell().Step(PosadkaDrive::StepTime);
        int Samples=0;
        const auto Check=[&](int Step)
        {
            const auto A=Parts.Get(1,{}),B=Parts.Get(5,{});
            if (A.Mode<2 || B.Mode<2)
            {
                if (Started) throw std::runtime_error("unexpected reattachment");
                return;
            }
            Started=true;
            bool Ready=false;
            const auto Update=[&](int I,PanelMesh& PanelAt,const Pose& P)
            {
                const auto* Grid=Parts.Frozen(I);
                if (!Grid)
                {
                    if (!Ready) Ready=Car.Refresh();
                    if (!Ready || !Parts.BuildLive(I,Car.Grid,Temp)) throw std::runtime_error("missing field");
                    Grid=&Temp;
                }
                PanelAt.Update(Grid,P);
            };
            Update(1,Trim,A);
            Update(5,Grille,B);
            const unsigned Hits=Trim.Count(Grille);
            double Best=Hits ? 0.:1.e20;
            if (!Hits) Nearest(Trim,Grille,0,0,Best);
            if (!std::isfinite(Best) || Best>=1.e20) throw std::runtime_error("invalid distance");
            const double Mm=10.*std::sqrt(Best);
            std::cout<<Id<<','<<Model.Spec.Type<<','<<Step<<','<<A.Mode<<','<<B.Mode<<','<<Hits<<','<<Mm<<'\n';
            if (Hits || Mm<=0.) Good=false;
        };
        if (Fleet)
        {
            Parts.StepObserved(PosadkaDrive::StepTime,Car.Shell(),{},&World,[&](int K,int N)
            {
                if (N!=4 || K!=Samples++) throw std::runtime_error("expected four 480 Hz substeps");
                Check(4*(Tick-1)+K+1);
            });
            if (Samples!=4) throw std::runtime_error("missing 480 Hz samples");
        }
        else
        {
            Parts.Step(PosadkaDrive::StepTime,Car.Shell(),{},&World);
            Check(Tick);
        }
        if (Started && Parts.Get(1,{}).Mode==3 && Parts.Get(5,{}).Mode==3 && Tick>=120) return Good;
    }
    throw std::runtime_error("bumper or grille failed to release and settle");
}
}

int main(int argc,char** argv)
try
{
    const bool Fleet=argc==4 && std::string(argv[3])=="--fleet480";
    if (argc!=3 && !Fleet) return 2;
    std::cout<<std::setprecision(9)<<"variant,car,"<<(Fleet ? "substep" : "step")<<",bumper_mode,grille_mode,triangle_pairs,clearance_mm\n";
    bool Good=true;
    if (Fleet) for (int Id=0;Id<PosadkaLineup::Count;++Id) Good&=Run(argv[1],argv[2],Id,true);
    else Good=Run(argv[1],argv[2],14,false);
    if (!std::cout.flush()) throw std::runtime_error("incomplete CSV");
    return Good ? 0:1;
}
catch (const std::exception& E)
{
    std::cerr<<E.what()<<'\n';
    return 2;
}
