// Подвижный участок между кузовом и тормозом SX/M150. Сантиметры UE.
// Frame задаёт оси неподвижной относительно кулака ступицы с масштабом.
// Ось Y направлена вправо с обеих сторон. Вращение шины не входит в Frame.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <vector>

namespace PosadkaHalfshaft
{
struct Vec
{
    double X=0.,Y=0.,Z=0.;
    Vec operator+(Vec B) const {return {X+B.X,Y+B.Y,Z+B.Z};}
    Vec operator-(Vec B) const {return {X-B.X,Y-B.Y,Z-B.Z};}
    Vec operator*(double K) const {return {X*K,Y*K,Z*K};}
    double Dot(Vec B) const {return X*B.X+Y*B.Y+Z*B.Z;}
    Vec Cross(Vec B) const {return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X};}
    double Length() const {return std::sqrt(Dot(*this));}
    Vec Unit() const {const double L=Length();return L>1.e-8 ? *this*(1./L) : Vec{};}
};
struct Frame
{
    Vec Origin,X,Y,Z;
};
struct Vertex
{
    Vec Position,Normal;
    double U,V;
    unsigned RGB;
};
struct Mesh
{
    std::vector<Vertex> Vertices;
    std::vector<int> Indices;
    std::size_t ShaftVertices=0,ShaftIndices=0,PortVertices=0,PortIndices=0;
    void Reset()
    {
        Vertices.clear(); Indices.clear();
        ShaftVertices=ShaftIndices=PortVertices=PortIndices=0;
    }
};

inline constexpr bool Enabled(int Id,int Corner)
{
    return Corner>=0 && (Id==20 ? Corner<4 : Id==22 && Corner<2);
}
inline constexpr int Side(int Corner){return Corner%2 ? 1 : -1;}
// Одинаковая F8CV. Для SX учитываем масштаб и сдвиг из Tico::MotorBay.
inline Vec MotorBase(int Id,Vec P)
{
    return Id==22 ? Vec{.935*P.X+1.1,.921*P.Y,.886*P.Z+1.04} : P;
}
inline Vec ShaftBase(int Id,int Corner)
{
    const int S=Side(Corner);
    return MotorBase(Id,{105.75,S*47.8,26.6});
}
inline Vec HoseBase(int Id,int Corner)
{
    const int S=Side(Corner);
    if (Corner>=2) return {-128.75,S*55.58,27.};
    return MotorBase(Id,{104.2,S*42.72,32.3});
}
inline Vec ShaftEnd(const Frame& F,int Corner)
{
    return F.Origin-F.Y*(6.09*Side(Corner));
}
inline Vec HoseEnd(const Frame& F,int Corner)
{
    // Ось заглушки P35BrakeCasting::Cylinder. Левый суппорт развёрнут вокруг Z.
    static const double A=std::atan2(7.2,-8.5)-.068;
    const int S=Side(Corner);
    return F.Origin+F.X*(S*11.26*std::cos(A))+F.Z*(11.26*std::sin(A))-F.Y*(S*(4.25+3.11*1.20/1.23));
}

namespace Detail
{
constexpr Vec Up{0.,0.,1.},Front{1.,0.,0.};
struct Coat {unsigned RGB;double R,M;};
constexpr Coat Rubber{0x060607,.55,.04},Band{0x77766a,.31,.71},Dark{0x18191b,.48,.55},
               Rod{0x282728,.48,.68},Hose{0x040403,.62,.04},Zinc{0x696761,.35,.72};

template<int N>
inline const std::array<Vec,N>& Circle()
{
    static const auto Directions=[]
    {
        std::array<Vec,N> Out{};
        for (int K=0;K<N;++K)
        {
            const double T=6.283185307179586*K/N;
            Out[K]={std::cos(T),std::sin(T),0.};
        }
        return Out;
    }();
    return Directions;
}

// Параллельный перенос поперечных осей по шлангу. На неизменном числе
// колец сохраняются UV, материал, индексы и направление обхода P35M.
template<int N>
struct Tube
{
    Mesh& Out;
    Vec U=Up;
    int Last=-1;
    void Ring(Vec P,Vec D,double R,Coat C,double Slope=0.)
    {
        const int Base=int(Out.Vertices.size());
        U=(U-D*D.Dot(U)).Unit();
        if (U.Dot(U)<.5) U=D.Cross(Front).Unit();
        const auto V=D.Cross(U);
        const double Inv=1./std::sqrt(1.+Slope*Slope);
        for (auto T:Circle<N>())
        {
            const auto Radial=U*T.X+V*T.Y;
            Out.Vertices.push_back({P+Radial*R,(Radial-D*Slope)*Inv,-12.-C.R,-12.-C.M,C.RGB});
        }
        if (Last>=0) for (int K=0;K<N;++K)
        {
            const int J=(K+1)%N;
            Out.Indices.insert(Out.Indices.end(),{Last+K,Base+K,Last+J,Last+J,Base+K,Base+J});
        }
        Last=Base;
    }
};

// Привод между двумя шарнирами. Изменение длины компенсирует вход
// штока в обойму. Диаметр штока и длина скоб не меняются.
inline void Shaft(Mesh& M,Vec A,Vec B,Vec Out,Vec Axis)
{
    const Vec P=A+Out*1.4,Q=B-Axis*3.85,D=(Q-P).Unit();
    Tube<16> In{M},End{M},Link{M};
    In.Ring(A,Out,1.76,Dark);
    In.Ring(A+Out*.17,Out,1.79,Zinc);
    In.Ring(A+Out*.55,Out,1.79,Zinc);
    In.Ring(P,Out,1.55,Dark);
    In.Ring(P+Out*.75,Out,1.30,Dark,-.5);
    In.Ring(P+Out*1.19,Out,.85,Dark,-1.);
    In.Ring(P+Out*1.44,Out,.06,Dark,-2.);
    End.Ring(B-Axis*4.68,Axis,.07,Dark,2.);
    End.Ring(B-Axis*4.38,Axis,1.25,Dark,1.);
    End.Ring(B-Axis*3.68,Axis,1.87,Rod,.38);
    End.Ring(B-Axis*3.1,Axis,2.03,Rod);
    End.Ring(B-Axis*1.06,Axis,2.03,Rod);
    End.Ring(B-Axis*.87,Axis,2.14,Zinc);
    End.Ring(B-Axis*.43,Axis,2.14,Zinc);
    End.Ring(B-Axis*.28,Axis,2.01,Dark);
    End.Ring(B-Axis*.002,Axis,2.01,Dark);
    const auto At=[&](double X){return Q-D*X;};
    const double Length=std::min(5.64,(Q-P).Length()*.70);
    Link.Ring(P,D,0.95,Rod);
    Link.Ring(At(Length+.28),D,0.95,Rod);
    Link.Ring(At(Length+.16),D,1.19,Band);
    Link.Ring(At(Length-.12),D,1.19,Band);
    for (int K=0;K<=16;++K)
    {
        const double T=K/16.,Wave=K%4==2 ? .325 : K%4 ? .15 : 0.;
        const double Slope=K%4==1 ? 1.18 : K%4==3 ? -1.18 : .13;
        Link.Ring(At(Length*(.94-.73*T)),D,1.16+.68*T+Wave,Rubber,Slope);
    }
    Link.Ring(At(.17*Length),D,1.9,Dark);
    Link.Ring(At(.13*Length),D,1.96,Band);
    Link.Ring(At(.07*Length),D,1.96,Band);
    Link.Ring(Q,D,1.83,Rubber);
}

inline bool Line(Mesh& M,Vec A,Vec B,Vec Out,Vec Axis,Vec Forward,Vec Vertical,bool Rear,double Width)
{
    Tube<8> Start{M},End{M};
    Tube<10> Pipe{M};
    const auto Arc=[&](double T)
    {
        return Rear ? B-Axis*(.20+.52*T) : B-Axis*(.20+1.12*std::sin(1.52*T))+Vertical*(1.12*(1.-std::cos(1.52*T)));
    };
    const auto Aim=[&](double T){return Rear ? Axis : Axis*std::cos(1.52*T)-Vertical*std::sin(1.52*T);};
    const Vec Elbow=Aim(1.);
    const Vec P=A+Out*.84,Q=Arc(1.)-Elbow*.42,Span=Q-P;
    Start.Ring(A,Out,.64,Zinc);
    Start.Ring(A+Out*.22,Out,.64,Zinc);
    Start.Ring(A+Out*.32,Out,.54,Dark);
    Start.Ring(P,Out,.54,Dark);
    Start.Ring(P+Out*.1,Out,.44,Zinc);
    // Суппорты обращены в разные стороны. Длина свободной части
    // и направление петли подобраны по месту отдельно слева и справа.
    const auto D=Span.Unit();
    const Vec Want=Up+Forward*.19;
    const Vec Raw=Rear ? D.Cross(Out).Unit() : (Want-D*Want.Dot(D)).Unit();
    const Vec Rise=(Raw-Axis*std::max(0.,Raw.Dot(Axis)+(Rear ? .30 : Out.Y>0. ? .21 : .41))).Unit();
    const double Target=Rear ? 21.5 : Out.Y>0 ? 30.1 : 32.0;
    const double Length=Rear ? 17. : 18.9;
    const auto Twist=Rear ? Vec{} : D.Cross(Rise).Unit()*(Out.Y*8.2*std::clamp((Target-Span.Length())/14.,0.,1.));
    const auto Kick=Rear ? Vec{} : Axis*(-2.3*std::clamp((10.-(B-A).Dot(Axis))*.25,0.,1.));
    // Касательные кубической кривой Эрмита совпадают с обоими штуцерами.
    // Добавки, отводящие шланг от обода, на концах имеют нулевую производную.
    constexpr int Count=24;
    std::array<Vec,Count+1> Base;
    std::array<double,Count+1> Bow;
    for (int K=0;K<=Count;++K)
    {
        const double T=double(K)/Count,U=1.-T;
        Bow[K]=16.*T*T*U*U;
        Base[K]=P+Span*(T*T*(3.-2.*T))+(Out*U-Elbow*T)*(Length*T*U)+Kick*(34.*T*T*U*U*U*U)+Twist*(Bow[K]*(2.*T-1.));
    }
    // Подбираем подъём по длине ломаной из тех же 24 пролётов, что идут в сетку.
    double Low=0.,High=18.;
    for (int I=0;I<12;++I)
    {
        const double H=(Low+High)*.5;
        double ArcLength=0.;
        for (int K=1;K<=Count;++K)
            ArcLength+=(Base[K]-Base[K-1]+Rise*((Bow[K]-Bow[K-1])*H)).Length();
        if (ArcLength<Target) Low=H; else High=H;
    }
    const double Lift=(Low+High)*.5;
    Vec Previous{},Direction{};
    double Actual=0.;
    for (int K=0;K<=Count;++K)
    {
        const double T=double(K)/Count,U=1.-T;
        const Vec Tangent=Span*(6.*T*U)+Out*(Length*U*(1.-3.*T))+Elbow*(Length*T*(3.*T-2.))+
                          (Rise*Lift+Twist*(2.*T-1.))*(32.*T*U*(1.-2.*T))+Twist*(32.*T*T*U*U)+Kick*(68.*T*U*U*U*(1.-3.*T));
        const Vec Centre=Base[K]+Rise*(Bow[K]*Lift),Along=Tangent.Unit();
        if (K)
        {
            // После сильного удара соседние сечения не должны складываться
            // друг в друга, а разошедшиеся штуцеры — вытягивать шланг.
            const Vec Step=Centre-Previous;
            const double Bend=.43*Along.Cross(Direction).Length();
            if (!(Step.Dot(Along)>Bend && Step.Dot(Direction)>Bend && Direction.Dot(Along)>0.)) return false;
            Actual+=Step.Length();
        }
        Previous=Centre;
        Direction=Along;
        Pipe.Ring(Centre,Along,.43,Hose);
    }
    if (std::abs(Actual-Target)>.02*Target) return false;
    M.PortVertices=M.Vertices.size(); M.PortIndices=M.Indices.size();
    End.Ring(Q-Elbow*.09,Elbow,.45,Zinc);
    End.Ring(Q,Elbow,.56,Zinc);
    End.Ring(Q+Elbow*.26,Elbow,.56,Dark);
    for (int K=4;K>=0;--K)
        End.Ring(Arc(K*.25),Aim(K*.25),.50,Zinc);
    End.Ring(B-Axis*.11,Axis,.55,Zinc);
    End.Ring(B,Axis,.54,Dark);
    End.Ring(B+Axis*(Width*.39),Axis,.54,Dark);
    return true;
}
}

inline bool Build(int Id,int Corner,const Frame& F,Mesh& M,Vec ShaftShift={},Vec HoseShift={})
{
    M.Reset();
    if (!Enabled(Id,Corner)) return false;
    const int S=Side(Corner);
    const Vec Out{0.,double(S),0.},Axis=F.Y.Unit()*S,Forward=F.X.Unit()*S;
    const Vec A=ShaftBase(Id,Corner)+ShaftShift,B=ShaftEnd(F,Corner);
    const Vec P=HoseBase(Id,Corner)+HoseShift,Q=HoseEnd(F,Corner);
    const bool Rear=Corner>=2;
    const double L=(Q-P).Length();
    if (!(L>3. && L<70. && F.X.Cross(F.Y).Dot(F.Z)>.01)) return false;
    if (!Rear)
    {
        const double R=(B-A-Axis*3.85-Out*1.4).Length();
        if (!(R>4. && R<55.)) return false;
    }
    M.Vertices.reserve(Rear ? 384 : 1040);
    M.Indices.reserve(Rear ? 2112 : 5760);
    if (!Rear) Detail::Shaft(M,A,B,Out,Axis);
    M.ShaftVertices=M.Vertices.size(); M.ShaftIndices=M.Indices.size();
    if (Detail::Line(M,P,Q,Out,Axis,Forward,F.Z.Unit(),Rear,F.Y.Length())) return true;
    M.Reset();
    return false;
}
}
