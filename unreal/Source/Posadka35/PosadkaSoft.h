// Решётка кузова из soft.js. Локальные метры Three.js, X влево, Y вверх, Z вперёд.
// За движение машины отвечает PosadkaDrive, здесь остаются смещения относительно её пола.
#pragma once

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>
#include <span>
#include <utility>
#include <vector>

namespace PosadkaSoft
{
struct Vec
{
    double X=0, Y=0, Z=0;
    Vec operator+(Vec V) const { return {X+V.X,Y+V.Y,Z+V.Z}; }
    Vec operator-(Vec V) const { return {X-V.X,Y-V.Y,Z-V.Z}; }
    Vec operator*(double K) const { return {X*K,Y*K,Z*K}; }
    double Dot(Vec V) const { return X*V.X+Y*V.Y+Z*V.Z; }
    double Squared() const { return Dot(*this); }
};

class Body
{
    static constexpr int Nodes=7*5*20, Links=8363;
    static constexpr double GridStep=1./2200;
    double H=GridStep;
    static constexpr double NoTear=std::numeric_limits<double>::max();
    struct Beam
    {
        // В файле индексы 16-битные. Решётка содержит 700 узлов и три оси.
        std::uint16_t A,B;
        std::uint8_t Axis;
        bool Broken=false;
        float K, L0, Yield, MaxRatio, Damping, Stop;
        double Length, Limit, Cap, Threshold;
        // Вычисляем только после изменения длины или предела текучести.
        // Порядок умножений для демпфера важен при повторном ударе.
        void UpdateBounds()
        {
            Cap=.4*K*Limit*Length;
            Threshold=Limit*Length;
        }
        // Только для точек сварки. До этой длины прочность не нужна.
        double TearAt=NoTear;
        void SetWeld() { TearAt=L0*(1.+1.65*Yield); }
    };
    struct Node
    {
        double Mass, Tie;
        Vec Velocity, Force;
    };
    struct Contact
    {
        Vec Point, Normal, Side;
        double Radius=0, Depth=0, Speed=0, Mass=0, Travel=0, Brake=0, Slide=0;
        double Elapsed=0.,HalfHeight=0.;
    };
    // Контакты действуют в течение нескольких подшагов. Следующий
    // автомобиль или столб не отменяет уже приложенную нагрузку.
    std::vector<Contact> Walls;
    std::vector<Vec> Origin, P;
    std::vector<Node> State;
    std::vector<Beam> Beams;
    double Accumulator=0, Age=0, Quiet=0;
    bool Awake=false;
    int Fractures=0;

    // Предел текучести и потеря устойчивости листа из tools/wasm/c.c, flow.
    void Plastic(Beam& B, double Len, double Err, double Rate) const
    {
        if (std::abs(Err)>B.Threshold)
        {
            const double Target=Len/(Err>0 ? 1+B.Limit : 1-B.Limit);
            B.Length=std::clamp(Target,.22*B.L0,double(B.MaxRatio)*B.L0);
            const double Fold=1-B.Length/B.L0;
            const double Scale=Fold>0 ? 1-.45*std::min(1.,Fold*9)+3.4*std::max(0.,Fold-.5)
                                       : 1+std::min(.6,-Fold*1.6);
            B.Limit=B.Yield*Scale;
            B.UpdateBounds();
        }
        else if (Err<-.004*B.Length && Rate>.4)
        {
            B.Length+=Err*(H==GridStep ? .005 : .0025);
            B.UpdateBounds();
        }
    }

    void Springs()
    {
        constexpr Vec Axes[]={{},{1,0,0},{0,1,0},{0,0,1}};
        // В P35S соседние связи часто начинаются в одном узле. До смены
        // узла копим его силу локально. Порядок сложения остаётся прежним
        // и для несортированного файла. Петли A == B запрещены при загрузке.
        for (std::size_t I=0;I<Beams.size();)
        {
            const auto Id=Beams[I].A;
            auto& A=State[Id];
            const auto Start=P[Id],V=A.Velocity;
            auto Net=A.Force;
            do
            {
                auto& B=Beams[I++];
                if (B.Broken) continue;
                Node& D=State[B.B];
                const Vec Edge=P[B.B]-Start;
                const double Len=std::sqrt(Edge.Squared()+1e-12);
                const double Rate=(D.Velocity-V).Dot(Edge)/Len;
                const double Cap=B.Cap;
                const double Err=Len-B.Length;
                const double Axial=B.K*Err+std::clamp(B.Damping*Rate,-Cap,Cap);
                // Точечные сварные связи обшивки рвутся от растяжения. После
                // смятия остаётся меньший запас прочности. Осевые лонжероны и
                // связи клетки салона продолжают работать в пластическом режиме.
                if (Len>B.TearAt &&
                    Axial>std::max(520.,1.04*B.K*B.L0*B.Yield)*std::clamp(B.Length/B.L0,.55,1.))
                {
                    B.Broken=true;
                    ++Fractures;
                    continue;
                }
                Vec F=Edge*(Axial/Len);
                if (B.Axis)
                {
                    // Упор не даёт соседним слоям свободно пройти друг сквозь друга.
                    const Vec Axis=Axes[B.Axis];
                    const double Gap=.28*B.L0-(B.Axis==1 ? Edge.X:B.Axis==2 ? Edge.Y:Edge.Z);
                    if (Gap>0) F=F-Axis*(B.Stop*Gap-260*std::min(0.,Rate));
                }
                Net=Net+F;
                D.Force=D.Force-F;
                Plastic(B,Len,Err,Rate);
            } while (I<Beams.size() && Beams[I].A==Id);
            A.Force=Net;
        }
    }

    // Скругляем узкую опору и распределяем её по двум соседним рядам решётки,
    // чтобы столб уже расстояния между узлами не проваливался в зазор.
    static double Relief(double Offset,double Radius)
    {
        const double Edge=std::max(0.,std::abs(Offset)-std::max(0.,Radius-.22));
        return 1.9*Edge*Edge;
    }

    // Ограниченный по высоте упор. Между соседними рядами решётки до
    // 38 см. За краем площадки нагрузка плавно уходит на ближайший ряд,
    // иначе узкая балка между двумя уровнями проходит сквозь кузов.
    static constexpr double Shoulder=.23;
    static double Outside(double Y,double HalfHeight)
    {
        return HalfHeight>0. ? std::max(0.,std::abs(Y)-HalfHeight) : 0.;
    }
    static double Lip(double OutsideMetres)
    {
        return 3.6*OutsideMetres*OutsideMetres;
    }

    void Obstacle(Contact& Wall)
    {
        if (Wall.Speed<=0) return;
        const double Move=std::min(Wall.Speed*H,Wall.Travel);
        Wall.Depth+=Move;
        Wall.Travel-=Move;
        // Точка препятствия перемещается вдоль кузова в системе решётки.
        // Одинаковая касательная скорость для переноса пятна и трения:
        // узлы, уже увлечённые препятствием, не получают повторный толчок.
        const Vec Drift=Wall.Side*Wall.Slide;
        Wall.Point=Wall.Point+Drift*H;
        double Reaction=0, Shear=0;
        for (int I=0; I<Nodes; ++I)
        {
            const Vec Local=P[I]-Wall.Point;
            const double Side=Local.Dot(Wall.Side);
            const double Fraction=std::clamp((Wall.Radius+.2-std::abs(Side))/.2,0.,1.);
            if (Fraction<=0) continue;
            const double Beyond=Outside(Local.Y,Wall.HalfHeight);
            if (Beyond>=Shoulder) continue;
            const double Pen=Wall.Depth-Local.Dot(Wall.Normal)-Relief(Side,Wall.Radius)-Lip(Beyond);
            if (Pen<=0) continue;
            auto& N=State[I];
            const double Rate=N.Velocity.Dot(Wall.Normal)-Wall.Speed;
            const double Pressure=Fraction*(1.-Beyond/Shoulder)*std::clamp(Pen*1.2e6*(Rate>0 ? .1 : 1.)-Rate*500.,0.,1.2e5);
            const Vec Slip=N.Velocity-Wall.Normal*N.Velocity.Dot(Wall.Normal)-Drift;
            const double Friction=std::min(.4*Pressure/std::sqrt(Slip.Squared()+1e-9),.25*N.Mass/H);
            N.Force=N.Force+Wall.Normal*Pressure-Slip*Friction;
            Reaction+=Pressure;
            Shear-=Slip.Dot(Wall.Side)*Friction;
        }
        // Отдача трения снимает часть касательного импульса. Не меняем
        // направление скольжения после остановки и не разгоняем опору.
        Wall.Slide=std::clamp(Wall.Slide-H*Shear/Wall.Mass,
                              std::min(0.,Wall.Slide),std::max(0.,Wall.Slide));
        Wall.Speed=std::min(Wall.Speed-H*Reaction/Wall.Mass,std::sqrt(Wall.Brake*Wall.Travel));
        if (Wall.Travel<=0 || Wall.Elapsed>.16) Wall.Speed=0;
        Wall.Elapsed+=H;
    }

    void Integrate()
    {
        Springs();
        for (auto& W:Walls) Obstacle(W);
        if (!Walls.empty())
            std::erase_if(Walls,[](const Contact& W){return W.Speed<=0.;});
        double Peak=0;
        const double Drag=Age<.1 ? 12 : 52;
        for (int I=0; I<Nodes; ++I)
        {
            auto& N=State[I];
            // Пол жёстко связан с локальной системой машины. Стойки и крыша держатся мягче.
            Vec V=N.Velocity+(N.Force*(1./N.Mass)+(Origin[I]-P[I])*N.Tie)*H;
            V=V*(1.-H*Drag);
            const double Speed=V.Squared();
            if (Speed>6400) V=V*(80./std::sqrt(Speed));
            if (P[I].Y+V.Y*H<.025) V.Y=(.025-P[I].Y)/H;
            // Сумма сил этого узла нужна только до вычисления скорости.
            // Сбрасываем её здесь, пока узел ещё в кэше.
            N.Force={};
            N.Velocity=V;
            P[I]=P[I]+V*H;
            Peak=std::max(Peak,Speed);
        }
        Age+=H;
        Quiet=Walls.empty() && Peak<.01 ? Quiet+H : 0.;
        if (Quiet>.02 || Age>.45)
        {
            Awake=false;
            Walls.clear();
            for (auto& N:State) N.Velocity={};
        }
    }

public:
    // P35S v1, little endian. Проверяем все поля до смены машины.
    bool Load(std::span<const std::uint8_t> Data, double ExpectedKg=0.)
    {
        if (Data.size()!=16+Nodes*16+Links*32) return false;
        std::size_t At=0;
        auto U16=[&]() { const int V=Data[At]+256*Data[At+1]; At+=2; return V; };
        auto U32=[&]() { const auto Lo=std::uint32_t(U16()); return Lo|(std::uint32_t(U16())<<16); };
        auto Float=[&]() { return std::bit_cast<float>(U32()); };
        if (U32()!=0x53353350u || U32()!=1 || U32()!=Nodes || U32()!=Links) return false;
        Body Fresh;
        Fresh.Origin.resize(Nodes);
        Fresh.State.resize(Nodes);
        Fresh.Beams.resize(Links);
        double TotalKg=4.*22.; // Массы колёс в решётку не входят.
        for (int I=0; I<Nodes; ++I)
        {
            const Vec V{Float(),Float(),Float()};
            const double Mass=Float();
            if (!(V.Squared()<10 && V.Y>.03 && Mass>.1 && Mass<10)) return false;
            TotalKg+=Mass;
            Fresh.Origin[I]=V;
            const bool Cabin=std::abs(V.Z)<.96 && std::abs(V.X)<.65;
            Fresh.State[I]={Mass,Cabin ? (V.Y<.6 ? 80000. : 5500.) : 0.,{},{}};
        }
        if (ExpectedKg>0 && std::abs(TotalKg-ExpectedKg)>.001) return false;
        // В коротком свесе «Клина» есть связи длиной всего 4 см. В soft.js
        // K обратно пропорциональна квадрату длины, а масса узла ограничивает
        // суммарную жёсткость при шаге H. Допуск учитывает округление float32.
        double Stiffness[Nodes]{};
        for (auto& B:Fresh.Beams)
        {
            B.A=std::uint16_t(U16()); B.B=std::uint16_t(U16());
            B.K=Float(); B.L0=Float(); B.Yield=Float(); B.MaxRatio=Float();
            B.Damping=Float();
            const float Axis=Float();
            B.Stop=Float();
            if (!(B.A<Nodes && B.B<Nodes && B.A!=B.B && B.K>0 && B.K<14.e6 && B.L0>.01 && B.L0<1.08 &&
                  B.Yield>0 && B.Yield<=.31 && B.MaxRatio>=1 && B.MaxRatio<3 && B.Damping>=0 &&
                  B.Damping<500 && B.Stop>0 && B.Stop<=2.6e6 && Axis>=0 && Axis<=3 && int(Axis)==Axis)) return false;
            B.Axis=std::uint8_t(Axis);
            const Vec Mid=(Fresh.Origin[B.A]+Fresh.Origin[B.B])*.5;
            if (!B.Axis && (std::abs(Mid.Z)>1.38 || std::abs(Mid.X)>.65))
                B.SetWeld();
            const Vec Edge=Fresh.Origin[B.B]-Fresh.Origin[B.A];
            if (std::abs(std::sqrt(Edge.Squared())-B.L0)>.0001) return false;
            Stiffness[B.A]+=B.K;
            Stiffness[B.B]+=B.K;
            // У пары лёгких узлов встречное колебание быстрее колебания
            // каждого по отдельности. Для него проверяем тот же предел 2,1
            // с приведённой массой. «Клин» и «Торпеда» требуют двух подшагов.
            const double InvMass=1./Fresh.State[B.A].Mass+1./Fresh.State[B.B].Mass;
            if (B.K*GridStep*GridStep*InvMass>2.1) Fresh.H=GridStep*.5;
        }
        for (int I=0; I<Nodes; ++I)
            if (Stiffness[I]*GridStep*GridStep>2.10001*Fresh.State[I].Mass) return false;
        Fresh.Reset();
        *this=std::move(Fresh);
        return true;
    }

    // Построение независимой недеформированной решётки для другой
    // колёсной базы. Пересчитываем длины связей и массу без изменения
    // отношения жёсткости к массе, чтобы сохранить устойчивость подшага.
    template<class Map>
    void Refit(double Kg,Map Position)
    {
        double Total=0;
        for (const auto& N:State) Total+=N.Mass;
        const double Factor=(Kg-88.)/Total;
        for (auto& N:State) N.Mass*=Factor;
        for (auto& V:Origin) V=Position(V);
        for (auto& B:Beams)
        {
            B.L0=float(std::sqrt((Origin[B.A]-Origin[B.B]).Squared()));
            B.K*=float(Factor);
            B.Damping*=float(Factor);
            B.Stop*=float(Factor);
            if (B.TearAt!=NoTear) B.SetWeld();
        }
        Reset();
    }

    void Reset()
    {
        P=Origin;
        for (auto& B:Beams) { B.Length=B.L0; B.Limit=B.Yield; B.Broken=false; B.UpdateBounds(); }
        Fractures=0;
        for (auto& N:State) { N.Velocity={}; N.Force={}; }
        Accumulator=Age=Quiet=0;
        Walls.clear();
        Awake=false;
    }

    // SlipMS — скорость опоры относительно кузова вдоль (Nz,0,-Nx),
    // в той же системе координат, что и след контакта в Field::Scratch.
    bool Hit(Vec Point, Vec Inward, double SpeedMS, double HalfWidthMetres, double SlipMS=0.,
             double HalfHeight=0.)
    {
        if (!std::isfinite(HalfHeight) || HalfHeight<0.) return false;
        if (P.empty() || !(SpeedMS>=1.5 && SpeedMS<1000 && HalfWidthMetres>0 && Point.Squared()<36 &&
            Inward.Squared()>1e-8 && Inward.Squared()<1e6)) return false;
        const Vec Normal=Inward*(1./std::sqrt(Inward.Squared()));
        const double Horizontal=std::hypot(Normal.X,Normal.Z);
        const Vec Side=Horizontal>.001 ? Vec{Normal.Z/Horizontal,0,-Normal.X/Horizontal} : Vec{1,0,0};
        const double Radius=std::clamp(HalfWidthMetres,.045,5.);
        double Start=10, RestStart=10;
        for (int I=0; I<Nodes; ++I)
        {
            const Vec Delta=P[I]-Point;
            const double S=Delta.Dot(Side);
            const double Beyond=Outside(Delta.Y,HalfHeight);
            if (std::abs(S)<Radius+.18 && Beyond<Shoulder)
                Start=std::min(Start,Delta.Dot(Normal)+Relief(S,Radius)+Lip(Beyond));
            const Vec Original=Origin[I]-Point;
            const double Offset=Original.Dot(Side);
            const double OriginalGap=Outside(Original.Y,HalfHeight);
            if (std::abs(Offset)<Radius+.18 && OriginalGap<Shoulder)
                RestStart=std::min(RestStart,Original.Dot(Normal)+Relief(Offset,Radius)+Lip(OriginalGap));
        }
        if (Start>1.2 || Start<-2.5) return false;
        const double Arm=Point.Dot(Side);
        // Приведённая масса уменьшается при ударе со смещением от центра.
        const double Effective=820./(1.+Arm*Arm/1.7);
        const double Speed=std::min(40.,SpeedMS);
        // При повторном ударе исключаем уже смятый объём. Ограничиваем ход
        // контакта, а сами панели продолжают двигаться по инерции и отскакивать.
        const double Room=.54+.45*std::abs(Normal.Z)-std::max(0.,Start-RestStart);
        const double Travel=std::min(Room,.046*(Speed-1.25));
        if (Travel<.002) return false;
        // При ударе крышей горизонтальная касательная не определена.
        const double Slide=Horizontal>.001 && std::isfinite(SlipMS) ? std::clamp(SlipMS,-40.,40.) : 0.;
        const Contact Fresh{Point,Normal,Side,Radius,Start,Speed,Effective,Travel,4.*Speed*Speed/Travel,Slide,0.,HalfHeight};
        // Повторный нажим на одну и ту же площадку заменяет нагрузку,
        // иначе два сообщения об одной грани удвоили бы усилие.
        const auto Same=[&](const Contact& W)
        {
            const Vec Gap=W.Point-Point;
            if (W.HalfHeight>0. && HalfHeight>0. && std::abs(Gap.Y)>W.HalfHeight+HalfHeight) return false;
            const double Reach=std::max(.08,.5*std::min(W.Radius,Radius));
            return W.Normal.Dot(Normal)>.94 && std::abs(Gap.Dot(Normal))<.30 &&
                (Gap-Normal*Gap.Dot(Normal)).Squared()<Reach*Reach;
        };
        const auto Match=std::find_if(Walls.begin(),Walls.end(),Same);
        const auto Energy=[](const Contact& W){return W.Mass*W.Speed*W.Speed;};
        if (Match!=Walls.end())
        {
            // Слабое касание соседнего коллайдера не снимает уже
            // приложенный сильный удар до первого подшага решётки.
            if (Energy(Fresh)<=Energy(*Match)) return false;
            *Match=Fresh;
        }
        else if (Walls.size()<4) Walls.push_back(Fresh);
        else
        {
            // При пяти и более одновременных упорах сохраняем четыре
            // с наибольшей оставшейся нормальной кинетической энергией.
            auto Least=std::min_element(Walls.begin(),Walls.end(),[&](const Contact& A,const Contact& B)
                {return Energy(A)<Energy(B);});
            if (Energy(Fresh)<=Energy(*Least)) return false;
            *Least=Fresh;
        }
        Age=Quiet=0;
        Awake=true;
        return true;
    }

    void Step(double Dt)
    {
        if (!Awake || !(Dt>0)) return;
        Accumulator+=std::min(.5,Dt);
        while (Awake && Accumulator+1e-12>=H) { Accumulator-=H; Integrate(); }
        if (!Awake) Accumulator=0;
    }
    bool Active() const { return Awake; }
    int BrokenBeams() const { return Fractures; }
    const std::vector<Vec>& Rest() const { return Origin; }
    const std::vector<Vec>& Positions() const { return P; }
};
}
