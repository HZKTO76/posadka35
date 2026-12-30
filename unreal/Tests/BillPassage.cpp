// №27. Движение и запас между сетками в см. Запустить из unreal/:
// c++ -std=c++20 -O2 -UNDEBUG Tests/BillPassage.cpp -o BillPassage && ./BillPassage
#include "BillReview.h"
#include "../Source/Posadka35/PosadkaBillStage.h"
#include "../Source/Posadka35/PosadkaBillRoom.h"
#include "../Source/Posadka35/PosadkaBillCart.h"
#include "../Source/Posadka35/PosadkaBillGate.h"
#include <cassert>
#include <cstdio>

namespace
{
namespace B=PosadkaBill;
namespace P=PosadkaBill::Props;
using PosadkaStory::Handset::Mesh;

// Тело не меняет ориентацию в UE. Объединение габаритов начала и конца шага
// накрывает весь прямой отрезок. В стенах ограничиваем каждую грань отдельно.
struct Box
{
    double Lo[3]{1.e4,1.e4,1.e4},Hi[3]{-1.e4,-1.e4,-1.e4};
    void Add(const float* V)
    {
        for (int I=0;I<3;++I)
        {
            Lo[I]=std::min(Lo[I],double(V[I]));
            Hi[I]=std::max(Hi[I],double(V[I]));
        }
    }
    Box Sweep(const B::Take& A,const B::Take& Z,int Prop) const
    {
        const auto U=B::Prop(A,Prop),V=B::Prop(Z,Prop);
        const double C[]{U.X,U.Y,U.Z},D[]{V.X,V.Y,V.Z};
        auto Result=*this;
        for (int I=0;I<3;++I)
        {
            Result.Lo[I]+=std::min(C[I],D[I]);
            Result.Hi[I]+=std::max(C[I],D[I]);
        }
        return Result;
    }
    double Gap(const Box& Other) const
    {
        double G=-1.e4;
        for (int I=0;I<3;++I) G=std::max({G,Lo[I]-Other.Hi[I],Other.Lo[I]-Hi[I]});
        return G;
    }
};
Box Bounds(const Mesh& M)
{
    Box Result;
    for (const auto& V:M.Vertices) Result.Add(V.Position);
    assert(Result.Hi[0]>Result.Lo[0]);
    return Result;
}

struct Geometry
{
    Box Cart=Bounds(P::Cart()),Gate=Bounds(P::PanelMesh()),Rails;
    std::vector<Box> Wall,Recess;
    Geometry()
    {
        Mesh RailSet;
        PosadkaBeat::Trolley::Rails(RailSet);
        // Поручни и верх ручек. Четыре внешних резиновых буфера ниже 77 см
        // учитывает полный габарит Cart, иначе они скроют запас для пальцев.
        for (const auto& V:RailSet.Vertices)
            if (V.Position[2]>77) Rails.Add(V.Position);
        assert(Rails.Hi[0]>42 && Rails.Hi[0]<Cart.Hi[0]);
        const auto Room=P::Room();
        for (size_t I=0;I<Room.Indices.size();I+=3)
        {
            Box T;
            for (int J=0;J<3;++J) T.Add(Room.Vertices[Room.Indices[I+J]].Position);
            // Пол касается шин. Оставляем запас снаружи проверяемого пути.
            if (T.Hi[2]>.001 && T.Lo[2]<Cart.Hi[2]+64 && T.Hi[0]>-296 && T.Lo[0]<296)
                Wall.push_back(T);
            if (T.Hi[2]>.001 && T.Hi[0]>27 && T.Lo[0]<223 && T.Hi[1]>597 && T.Lo[1]<623)
                Recess.push_back(T);
        }
        assert(!Recess.empty() && !Wall.empty() && Cart.Lo[2]>=-.001);
    }
};

struct Gaps
{
    double Cart=1.e3,Rail=1.e3,Gate=1.e3,Slide=1.e3,Under=1.e3,Floor=1.e3;
    void Check(const Geometry& G,const B::Take& A,const B::Take& Z)
    {
        const auto Body=G.Cart.Sweep(A,Z,0),Handles=G.Rails.Sweep(A,Z,0);
        for (const auto& T:G.Wall)
        {
            if (T.Lo[1]-Body.Hi[1]>=std::max(Cart,Rail) || Body.Lo[1]-T.Hi[1]>=std::max(Cart,Rail)) continue;
            Cart=std::min(Cart,Body.Gap(T));
            if (T.Hi[1]>=596 && T.Lo[1]<=624) Rail=std::min(Rail,Handles.Gap(T));
        }
        if (A.Clock==0. || A.Raise()!=Z.Raise())
        {
            for (int K=2;K<=4;++K)
            {
                const auto Panel=G.Gate.Sweep(A,Z,K);
                Floor=std::min(Floor,Panel.Lo[2]);
                for (const auto& T:G.Recess) Gate=std::min(Gate,Panel.Gap(T));
                for (int J=2;J<K;++J) Slide=std::min(Slide,Panel.Gap(G.Gate.Sweep(A,Z,J)));
            }
        }
        for (int J=2;J<=4;++J) Under=std::min(Under,Body.Gap(G.Gate.Sweep(A,Z,J)));
        assert(Cart>0 && Rail>0 && Gate>0 && Slide>0 && Under>0 && Floor>0);
    }
};

constexpr const char* Cases[]{"center","steer","countersteer","brake","straight","wrong","late_w","jam"};
B::Input Drive(int I,int Door,int Scenario)
{
    auto K=BillReview::Keys(I,Door);
    if (Scenario==7)
    {
        K.Held=true;
        if (I==552) K.Act=false;
    }
    if (I<1200 || !Scenario) return K;
    const int Side=Door==2 ? 1:-1; // A = +X, левый запасный выход.
    const int T=I-1200;
    K.Gas=true;
    K.Side=Side;
    switch (Scenario)
    {
    case 2: if (T>=296) K.Side=-Side;break;
    case 3: K.Brake=T>=176 && T<284;if (T>=176) K.Side=0;break;
    case 4: if (T<340) K.Side=0;break;
    case 5: if (T<360) K.Side=-Side;break;
    case 6: K.Gas=T>=48;if (T>=468) K.Side=-Side;break;
    default:break;
    }
    return K;
}
// Разница в один такт между W и рулением прежде могла обнулить 170 см/с
// за 1/120 с. Перебор охватывает оба направления и стык ограничений у Y451.
struct Peaks
{
    double Lateral=0.,Longitudinal=0.,Total=0.;
    void Measure(const B::Take& A,const B::Take& Z,int Hz)
    {
        const double X=std::abs(Z.VX-A.VX)*Hz,Y=std::abs(Z.VY-A.VY)*Hz;
        Lateral=std::max(Lateral,X);
        Longitudinal=std::max(Longitudinal,Y);
        Total=std::max(Total,std::hypot(X,Y));
        assert(X<=470.001 && Y<=520.001);
    }
};
void SweepKeys(int Door)
{
    const auto Start=BillReview::At(1200,Door);
    assert(Start.Now==B::Phase::Run);
    const int Sign=Door==2 ? 1:-1;
    Peaks Peak;
    for (int Script=0;Script<4;++Script) for (int Delay=0;Delay<480;++Delay)
    {
        auto V=Start;
        for (int I=0;I<1800 && V.Now==B::Phase::Run;++I)
        {
            const auto Old=V;
            int Side=Sign;
            if (Script==0 && I>=600) Side=-Sign;
            if (Script==1 && I<Delay) Side=0;
            if (Script==2 && I<Delay) Side=-Sign;
            if (Script==3 && I>=Delay && I<Delay+105) Side=-Sign;
            V.Advance(1./120.,{0,Side,Script!=0 || I>=Delay});
            Peak.Measure(Old,V,120);
            assert(V.Y>=Old.Y && (V.Y<=451. || V.Aligned()));
        }
        assert(V.Now==B::Phase::Shelter && V.Y==883.);
    }
    std::fprintf(stderr,"door=%d sweeps=1920 peak_cm_s2 x=%.3f y=%.3f total=%.3f\n",
        Door,Peak.Lateral,Peak.Longitudinal,Peak.Total);
}

}

int main()
{
    const Geometry Scene;
    std::puts("door,case,hz,t_s,stop_frames,x_cm,y_cm,max_offset_cm,cart_cm,rails_cm,gate_wall_cm,gate_floor_cm,gate_gate_cm,cart_gate_cm,ax_cm_s2,ay_cm_s2,accel_cm_s2");
    for (int Door:{1,2})
    {
        SweepKeys(Door);
        auto V=BillReview::Start();
        V.Choice=Door;
        for (double Sign:{-1.,1.})
        {
            V.X=V.Center()+Sign*39.;
            assert(V.Aligned());
            V.X+=Sign*.001;
            assert(!V.Aligned());
        }
        for (int Scenario=0;Scenario<int(std::size(Cases));++Scenario)
        {
            std::array<B::Take,BillReview::Ticks/4> Reference{};
            for (int Hz:{30,60,120})
            {
                auto N=BillReview::Start();
                Gaps G;
                double Offset=0.;
                Peaks Peak;
                int Stops=0;
                for (int I=0;I<BillReview::Ticks;I+=120/Hz)
                {
                    if (I%4==0)
                    {
                        auto& R=Reference[I/4];
                        if (Hz==30) R=N;
                        assert(R.Now==N.Now && R.X==N.X && R.Y==N.Y && R.VX==N.VX && R.VY==N.VY);
                    }
                    if (N.Now==B::Phase::Shelter) break;
                    const auto Prev=N;
                    N.Advance(1./Hz,Drive(I,Door,Scenario));
                    if (I==0 || N.X!=Prev.X || N.Y!=Prev.Y || N.Raise()!=Prev.Raise()) G.Check(Scene,Prev,N);
                    if (Prev.Now==B::Phase::Run)
                    {
                        Stops+=N.VY==0. && N.VX==0.;
                        Peak.Measure(Prev,N,Hz);
                        assert(N.Y>=Prev.Y && N.Y-Prev.Y<=170./Hz+.01 && std::abs(N.X-Prev.X)<=92./Hz+.01);
                        if (N.Y>451.) Offset=std::max(Offset,std::abs(N.X-N.Center()));
                    }
                }
                std::printf("%d,%s,%d,%.4f,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                    Door,Cases[Scenario],Hz,N.Clock,Stops,N.X,N.Y,Offset,G.Cart,G.Rail,G.Gate,G.Floor,G.Slide,G.Under,
                    Peak.Lateral,Peak.Longitudinal,Peak.Total);
                assert(N.Now==B::Phase::Shelter && N.Choice==Door && N.Y==883. && Offset<=39.);
                assert(N.Caught==(Scenario!=7) && N.VX==0. && N.VY==0.);
                if (Scenario>=3 && Scenario<=5) assert(Stops>3);
            }
        }
    }
}
