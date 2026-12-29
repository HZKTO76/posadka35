// Локальная сетка штамповки, метры Three. Поперечины, продольные
// рёбра и диагонали связывают соседние узлы только внутри этой детали.
#pragma once
#include "PosadkaSoft.h"
#include <array>

namespace PosadkaPanels
{
class Sheet
{
    using Vec=PosadkaSoft::Vec;
    static constexpr int A=9,B=5;
    struct Node
    {
        Vec Rest,Pos,V,Drive;
        int Target=-1;
        double Fold=0.;
    };
    struct Link { int I,J; double Rest,Length; bool Broken; };
    std::array<Node,A*B> Nodes{};
    std::array<Link,6*A*B> Links{};
    int Used=0,Kind=0;
    unsigned Revision=0;
    Vec Center{},Half{};
    void Join(int I,int J)
    {
        const double L=std::sqrt((Nodes[I].Rest-Nodes[J].Rest).Squared());
        Links[Used++]={I,J,L,L,false};
    }
public:
    void Build(int Id,Vec C,Vec R,Vec Hinge,double Lip)
    {
        if (Used || Id==3 || Id==4) return;
        Kind=Id; Center=C; Half=R;
        for(int Y=0;Y<B;++Y) for (int X=0;X<A;++X)
        {
            const double U=2.*X/(A-1)-1., V=2.*Y/(B-1)-1.;
            const int I=X+Y*A;
            Vec P=C+Vec{U*R.X,V*R.Y,0};
            if (!Id)
            {
                P.Y=Hinge.Y+(Lip-Hinge.Y)*(.5+.5*V)+.029*(1.-U*U)*(1.-V*V);
                P.Z=C.Z+R.Z*V-.04*U*U;
            }
            else if (Id==12)
            {
                // Штамповка идёт от нижней кромки вертикальной панели
                // через перегиб полки к петлям у стекла либо на крыше.
                const double T=.5+.5*V;
                const bool Hatch=Hinge.Y>Lip+.25;
                const double Land=Hatch?.36:.64;
                const double Upper=std::max(0.,(T-Land)/(1.-Land));
                const double Corner=Hatch?Lip:Hinge.Y-.06;
                P.Y=C.Y-R.Y+(Corner-C.Y+R.Y)*std::min(1.,T/Land)+(Hinge.Y-Corner)*Upper;
                P.Z=C.Z-R.Z+2.*R.Z*(.036*T+.964*Upper)+.034*U*U;
            }
            else if (Id>=6)
            {
                P.X=Id<8 ? C.X*(1.-.04*V) :
                    C.X*(1.-.38*std::max(0.,P.Y-Lip))+.013*(C.X>0?1.:-1.)*(1.-U*U);
                P.Z=C.Z+R.Z*U;
            }
            else
            {
                const double Curl=Id==5?.012:.154;
                P.Z+=(Id==2?-1.:1.)*Curl*(1.-2.6*U*U*U*U*U*U*U*U);
            }
            Nodes[I]={P,P,{},{}};
            if(X) Join(I,I-1);
            if(Y) Join(I,I-A);
            if(X&&Y) { Join(I,I-A-1); Join(I-1,I-A); }
            // Продольный брус усиления двери и жёсткая рамка окна.
            if (Id>=8 && X>=2 && (Y==1||Y==B-1)) Join(I,I-2);
            if (Id>=8 && Y>=2 && (X==0||X==A-1)) Join(I,I-2*A);
        }
    }
    // Удар о кромку на петлях возбуждает только ближайшие узлы
    // собственной штамповки. Не передаём вмятину в закрытый проём.
    void Press(Vec At,Vec Direction,double Speed,double Width)
    {
        if (!Used || Kind<8) return;
        const double Radius=.24+std::min(.25,Width);
        for (int K=0;K<A*B;++K)
        {
            auto& N=Nodes[K];
            const double D=(N.Rest-At).Squared()/(Radius*Radius);
            if (D>=1.) continue;
            const Vec Face=Out(K);
            const double Into=Direction.Dot(Face);
            const double Response=std::min(3.6,.18*Speed)*(1.-D)*(1.-D);
            N.V=N.V+(Face*(.8*Into)+Direction*.2)*Response;
        }
    }
    void Step(const PosadkaSoft::Body& Shell,double Dt,bool Free)
    {
        if (!Used) return;
        ++Revision;
        for (auto& N:Nodes)
        {
            if (N.Target<0)
            {
                double Min=1.e6;
                for(int I=0;I<int(Shell.Rest().size());++I)
                {
                    const double D=(N.Rest-Shell.Rest()[I]).Squared();
                    if(D<Min){ Min=D; N.Target=I; }
                }
            }
            const Vec Drive=Shell.Positions()[N.Target]-Shell.Rest()[N.Target];
            // Пока лист зажат, в него давят перемещающиеся опоры каркаса.
            // При потере последнего крепления движение каркаса больше не передаётся.
            if (!Free)
            {
                N.Drive=Drive;
                N.V=N.V+(N.Rest+Drive-N.Pos)*(Dt*9300.);
            }
            N.V=N.V*std::max(.0,1.-Dt*(Free?55.:74.));
            N.Pos=N.Pos+N.V*Dt;
        }
        for (int Pass=0;Pass<3;++Pass)
        for (int K=0;K<Used;++K)
        {
            auto& E=Links[K];
            if (E.Broken) continue;
            auto& L=Nodes[E.I]; auto& R=Nodes[E.J];
            const Vec Edge=R.Pos-L.Pos;
            const double Length=std::sqrt(Edge.Squared()+1.e-12);
            const double Error=Length-E.Length;
            const double Yield=Kind==0?.055:.085;
            if (Length>E.Rest*1.57 && Error>.26*E.Length) { E.Broken=true; continue; }
            if (!Pass && std::abs(Error)>Yield*E.Length)
            {
                E.Length=std::clamp(E.Length+.37*(Error-std::copysign(Yield*E.Length,Error)),.38*E.Rest,1.29*E.Rest);
                // Недостающая длина ребра после текучести уходит в складку.
                // Для V-образного сгиба высота равна половине корня разности
                // квадратов. Часть длины теряется в самой зоне смятия.
                const int Stride=E.I-E.J;
                if ((Stride==1 || Stride==A) && E.Length<.98*E.Rest)
                {
                    const int Column=Stride==1 ? E.I%A : E.I/A;
                    auto& Ridge=(Column<=(Stride==1 ? A : B)/2) ? L : R;
                    // Диагонали и удвоенные рёбра усилителей не дублируют
                    // изгиб. От разгрузки пластическая складка не исчезает.
                    const double Rise=.34*std::sqrt(std::max(0.,.9604*E.Rest*E.Rest-E.Length*E.Length));
                    Ridge.Fold=std::max(Ridge.Fold,std::min(.068,Rise));
                }
            }
            const Vec Shift=Edge*(.27*(Length-E.Length)/Length);
            L.Pos=L.Pos+Shift; R.Pos=R.Pos-Shift;
            L.V=L.V+Shift*(.32/Dt); R.V=R.V-Shift*(.32/Dt);
        }
    }
private:
    // Нормаль исходной штамповки. У крышки багажника гребень
    // постепенно переходит с задней стенки на полку.
    Vec Out(int K) const
    {
        if (!Kind) return {0,1,0};
        if (Kind==12)
        {
            const int I=K/A;
            const Vec D=Nodes[std::min(B-1,I+1)*A].Rest-Nodes[std::max(0,I-1)*A].Rest;
            return Vec{0,D.Z,-D.Y}*(1./std::sqrt(D.Squared()+1.e-12));
        }
        if (Kind>=6) return {Center.X<0. ? -1. : 1.,0,0};
        return {0,0,Kind==2 ? -1. : 1.};
    }
    // В поле каркаса уже есть общий ход опор закреплённого листа.
    // При Local добавляем лишь собственный изгиб и остаточное смятие.
    Vec OffsetAt(int K,bool Local,bool Held) const
    {
        const auto& N=Nodes[K];
        const Vec Warp=N.Pos-N.Rest;
        const Vec Normal=Out(K);
        const Vec Crease=Normal*N.Fold;
        if (!Local) return Warp+Crease;
        const Vec Bend=Warp-N.Drive;
        const double Height=Bend.Dot(Normal);
        const Vec Slide=Bend-Normal*Height;
        // Ограничиваем сдвиг вдоль панели, чтобы при разрыве связи
        // не вытянуть соседнюю ячейку сквозь место удара.
        const double Limit=Held ? .018 : .035;
        const double Travel=Held ? .05 : .085;
        return Slide*(Limit/std::sqrt(Limit*Limit+Slide.Squared()))+
            Normal*std::clamp(Height,-Travel,Travel)+Crease;
    }
public:
    using Offsets=std::array<Vec,A*B>;
    // Смещения 45 опор постоянны, пока строится поле одной панели.
    Offsets Prepare(bool Held) const
    {
        Offsets D;
        for (int K=0;K<A*B;++K) D[K]=OffsetAt(K,true,Held);
        return D;
    }
private:
    Vec Sample(Vec P,bool Local,bool Held,const Offsets* Cached=nullptr) const
    {
        const double U=Kind>=6 && Kind!=12 ? (P.Z-Center.Z)/Half.Z : (P.X-Center.X)/Half.X;
        double V=Kind==0 ? (P.Z-Center.Z)/Half.Z : (P.Y-Center.Y)/Half.Y;
        if (Kind==12)
        {
            // Ближайший отрезок исходной ломаной по сечению; различаем
            // нижний фартук и почти горизонтальную полку седана.
            double Best=1.e6;
            for (int K=0;K<B-1;++K)
            {
                const Vec L=Nodes[K*A+A/2].Rest;
                const Vec D=Nodes[(K+1)*A+A/2].Rest-L;
                const double T=std::clamp((P-L).Dot(D)/D.Squared(),0.,1.);
                const double Dist=(P-L-D*T).Squared();
                if (Dist<Best) { Best=Dist; V=2.*(K+T)/(B-1)-1.; }
            }
        }
        const double X=std::clamp(.5+.5*U,0.,1.)*(A-1),Y=std::clamp(.5+.5*V,0.,1.)*(B-1);
        const int I=std::min(A-2,int(X)),J=std::min(B-2,int(Y));
        const auto D=[&](int K){return Cached ? (*Cached)[K] : OffsetAt(K,Local,Held);};
        const auto Row=[&](int K){return D(K)*(I+1.-X)+D(K+1)*(X-I);};
        Vec Result=Row(I+J*A)*(J+1.-Y)+Row(I+(J+1)*A)*(Y-J);
        if (Local && Held)
        {
            // В завальцовке панели сходятся на исходный шов. Открытая
            // створка удерживается только у сохранившихся креплений.
            const double T=std::clamp(std::min({X,A-1.-X,Y,B-1.-Y}),0.,1.);
            Result=Result*(T*T*(3.-2.*T));
        }
        return Result;
    }
public:
    Vec Delta(Vec P) const { return Sample(P,false,false); }
    Vec Correction(Vec P,bool Held,const Offsets* Cached=nullptr) const
    {
        return Sample(P,true,Held,Cached);
    }
    unsigned Version() const { return Revision; }
    Vec Rest(int I) const { return Nodes[I].Rest; }
    int Size() const {return Used ? int(Nodes.size()):0;}
    int Broken() const
    {
        int N=0;
        for(int K=0;K<Used;++K) if(Links[K].Broken) ++N;
        return N;
    }
};
}
