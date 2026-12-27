// ВАЗ-2115. Крышка, проём и спойлер после общей формовки кузова.
#pragma once
#include "P35FifteenBody.h"
#include "P35Samara.h"

namespace PosadkaBake::FifteenWing
{
using Coachwork::V3;
using Coachwork::Step;
using Coachwork::FrontTrim::Match;
using Vintage::Grid;
using Vintage::Point;

inline double SkinX(double Y,double Z)
{
    const double Bend=std::max(0.,Z-73.),Corner=std::max(0.,std::abs(Y)-45.);
    return -212.15+.00134*Y*Y+.025*(Z-56.)+.004*Bend*Bend+.005*Corner*Corner;
}

constexpr double LidHalf=64.,Shoulder=69.,DeckZ=90.;
inline double RearX(double Y,double Z)
{
    const double Q=std::max(0.,std::abs(Y)-66.),S=std::max(0.,std::abs(Y)-72.);
    return SkinX(Y,Z)+Q*Q*.069+S*S*S*.036;
}

inline double Cut(double Z)
{
    const double W=44.5+(Z-61.)*(9.4/16.5);
    return std::lerp(W,LidHalf,Step(77.5,79.3,Z));
}

inline FVertex Enamel(double X,double Y,double Z,double U,double V)
{
    return {{float(X),float(Y),float(Z)},{},{float(U),float(V)},{255,255,255,255}};
}

// Две штатные сетки донора сходятся у заднего торца. На одной U идёт
// по периметру кузова, на второй V отсчитывается от среза крышки.
inline bool OldPaint(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const double U=V.UV[0],T=V.UV[1],A=std::abs(Y);
    const auto Station=[](double D){return std::abs(D-std::round(D))<.0003;};
    if (X< -190. && Z>104.) return true;
    if (X< -194. && A>43. && A<53. && Z>96. && Station(16.*U) && Station(4.*T)) return true;
    if (X> -193. || Z<53.6 || Z>93. || U<.89471 || T>.61) return false;
    return !(Z>89.8 && Station(56.*U) && Station(36.*T));
}

inline bool OldTrim(const FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    if (X> -192.) return false;
    const double A=std::abs(Y);
    if (Z>104. && A<13. && Match(V,.21,.12)) return true;
    if (Z>=51. && Z<92. && Match(V,.63,0.)) return true;
    if (X> -208. || A>29. || Z<60. || Z>83.) return false;
    return Match(V,.5,0.) || Match(V,.46,0.) || Match(V,.4,0.) || Match(V,.34,0.) ||
           Match(V,.31,.37) || Match(V,.24,.87) || Match(V,.23,.73);
}

// Скругление верхнего угла в плане. У крышки и у крыла разное число
// станций, но срезы обеих деталей проходят через одну и ту же дугу.
inline V3 ShoulderAt(double T)
{
    return {RearX(Shoulder,DeckZ)+T*(2.93+8.165*T),Shoulder+T*(3.45-.833*T),DeckZ+4.12*T*T};
}

// На сгибе исходный лист содержит дубли с разными нормалями по обе
// стороны одной точки. Задаём всем дублям одно поле направлений.
// Линейное изменение угла у начала дуги сохраняет непрерывность блика
// и в тех рядах, где есть дополнительная вершина посередине ребра.
inline void EdgeNormal(FVertex& V,double Along=0.)
{
    const auto [X,Y,Z]=Point(V);
    const double A=std::abs(Y);
    const double T=std::clamp((A-Shoulder)/2.617,0.,1.);
    const double D=A>Shoulder ? (2.93+16.33*T)/(3.45-1.666*T) :
        (RearX(A+.005,Z)-RearX(A-.005,Z))*100.;
    const double Angle=std::atan2(.161+T*T*3.4,std::hypot(1.,D));
    const double Arc=std::sin(std::min(1.,Along/.28)*std::numbers::pi*.5);
    const double Pitch=std::lerp(Angle,1.34-.13*Step(46.,72.,A),Arc);
    const double Yaw=std::lerp(std::atan(D),.98*Step(25.,72.,A),Step(.025,.22,Along));
    const double Gain=Step(.18,.28,Along);
    const double NX=std::lerp(-std::cos(Pitch)*std::cos(Yaw),double(V.Normal[0]),Gain);
    const double NY=std::lerp(std::copysign(std::cos(Pitch)*std::sin(Yaw),Y),double(V.Normal[1]),Gain);
    const double NZ=std::lerp(std::sin(Pitch),double(V.Normal[2]),Gain);
    const double L=std::hypot(NX,NY,NZ);
    V.Normal[0]=float(NX/L);
    V.Normal[1]=float(NY/L);
    V.Normal[2]=float(NZ/L);
}

// Обе половины отгиба крыла формуются одной картой. Радиус сопряжения
// у стекла и верхние точки крепления к петлям остаются исходными.
inline void Shape(FVertex& V)
{
    const auto [X,Y,Z]=Point(V);
    const double A=std::abs(Y),U=V.UV[0],T=V.UV[1];
    if (X> -165. || Z<49.) return;
    const bool Deck=A<62. || U<.16 || (std::abs(56.*U-std::round(56.*U))<.0003 &&
                                         std::abs(36.*T-std::round(36.*T))<.0003);
    if (Deck && Z>89.8 && T<.59 && A<72.)
    {
        const double Blend=1.-Step(0.,.57,T),Face=1.-Step(0.,.23,T);
        const double R=std::clamp((A-67.84)/3.777,0.,1.);
        const auto Q=ShoulderAt(R);
        const double W=A<=59.285 ? A*LidHalf/59.285 :
            A<67.84 ? std::lerp(LidHalf,Shoulder,(A-59.285)/8.555) : Q.Y;
        const double B=std::lerp(A,W,Blend);
        const double H=std::lerp(Z,Q.Z+(67.-42.*R)*T-(129.-77.*R)*T*T,Face);
        const double D=(R>0. ? Q.X : RearX(B,DeckZ))+T*(11.+100.*T);
        V.Position[0]=float(std::lerp(X,D,Face));
        V.Position[1]=float(std::copysign(B,Y));
        V.Position[2]=float(H);
        if (T<.28) EdgeNormal(V,T);
    }
    else if (X< -181. && T<.72 && U>.85 && U<.895 && Z<97. && A>61.)
    {
        const double S=std::max(0.,136.-152.*U);
        const double Blend=(1.-Step(4.,6.65,S))*Step(49.,55.,Z);
        const auto Q=ShoulderAt(.25*std::min(S,4.));
        const double Top=1.-Step(.07143,.193,T);
        const double B=Shoulder+1.67*std::min(4.,S);
        const double H=std::lerp(Z,Q.Z-(T-1./14.)*65.,Top);
        V.Position[0]=float(std::lerp(X,std::lerp(RearX(B,H),Q.X+.155*(H-Q.Z),Top),Blend));
        V.Position[1]=float(std::copysign(std::lerp(A,std::lerp(B,Q.Y,Top),Blend),Y));
        V.Position[2]=float(std::lerp(Z,H,Blend));
        if (T<.072 && S<4.5) EdgeNormal(V);
    }
}

// Нижняя панель проходит под бампер, верхняя отгибается под крышку.
// Шов следует диагонали разреза блок-фонарей, затем уходит на плечо.
inline void Press(FRefinedSection& Paint,FRefinedSection& Trim,bool Lid)
{
    const auto Begin=Paint.Vertices.size();
    constexpr double Rows[]={56.8,57.1,57.8,59.,61.,63.,65.,67.,69.,71.,73.,75.,77.,77.5,
        77.7,77.92,78.15,78.4,78.65,78.9,79.12,79.3,79.55,80.,81.,82.,84.,86.,88.,89.,90.};
    constexpr int Last=int(std::size(Rows))-1;
    const auto ZAt=[&](double V){return Rows[std::lround(V*Last)];};
    const auto Gap=[](double Z){return .20+.13*Step(77.5,78.4,Z)*(1.-Step(78.4,79.3,Z));};
    const auto Rear=[&](double Y,double Z,double D)
    {
        return Enamel(RearX(Y,Z)+D,Y,Z,.5-Y/150.,(Z-48.)/50.);
    };
    if (Lid)
    {
        Grid(Paint,56,Last,[&](double U,double V)
        {
            const double Z=ZAt(V),Y=(2.*U-1.)*(Cut(Z)-Gap(Z));
            return Rear(Y,Z,.23*(1.-Step(56.8,57.3,Z)));
        },true);
        Grid(Paint,56,3,[&](double U,double V)
        {
            const double Y=(2.*U-1.)*(Cut(Rows[0])-Gap(Rows[0]));
            return Rear(Y,56.8-.14*std::sin(V*std::numbers::pi*.5),.23+2.84*V*V);
        });
    }
    else
    {
        Grid(Paint,60,4,[&](double U,double V)
        {
            const double Y=(2.*U-1.)*Shoulder;
            return Rear(Y,53.6+2.7*V,.13+2.6*(1.-V)*(1.-V));
        },true);
    }
    for (int S:{-1,1})
    {
        if (!Lid)
        {
            Grid(Paint,12,Last,[&](double U,double V)
            {
                const double Z=ZAt(V),Y=S*std::lerp(Cut(Z)+Gap(Z),Shoulder,U);
                return Rear(Y,Z,0.);
            },S>0);
            Grid(Paint,12,1,[&](double U,double V)
            {
                return Rear(S*std::lerp(Cut(56.8)+Gap(56.8),Shoulder,U),56.3+.5*V,.13*(1.-V));
            },S>0);
        }
        // Внутренние фланцы. Видимая щель заполнена утопленной резиной.
        Grid(Paint,3,Last,[&](double U,double V)
        {
            const double Z=ZAt(V),Y=S*(Cut(Z)+(Lid ? -1. : 1.)*(Gap(Z)+.15*U));
            return Rear(Y,Z,2.55*U*U+(Lid ? .23*(1.-Step(56.8,57.3,Z)) : 0.));
        },Lid==(S>0));
        if (!Lid)
            Grid(Trim,2,Last,[&](double U,double V)
            {
                const double Z=ZAt(V),Y=S*(Cut(Z)+std::lerp(-.86,.86,U));
                auto P=Rear(Y,Z,1.36);
                Vintage::FinishVertex(P,Vintage::Black);
                return P;
            },S>0);
    }
    if (!Lid)
        Grid(Trim,48,2,[&](double U,double V)
        {
            auto P=Rear((2.*U-1.)*44.,56.15+.85*V,1.02);
            Vintage::FinishVertex(P,Vintage::Black);
            return P;
        },true);
    for (auto K=Begin;K<Paint.Vertices.size();++K)
    {
        auto& V=Paint.Vertices[K];
        if (V.Position[2]==DeckZ && V.Normal[0]<-.5f) EdgeNormal(V);
    }
}

// Низкое антикрыло 2115 с тремя опорами. На концах не только
// уменьшается хорда, но и сама дуга поворачивает вниз, в ножку.
inline V3 Section(double Y,double Chord,double H)
{
    const double A=std::abs(Y),Q=Y/65.,R=Step(54.,65.,A);
    const double T=Step(64.,65.,A);
    const double X=std::lerp(Chord,10.,.16*R+.26*T);
    return {-216.31+6.65*Q*Q+2.68*R+X,Y,105.66-1.56*Q*Q-3.06*R+H*(1.-.34*T)};
}

inline void Bridge(FRefinedSection& Paint)
{
    constexpr double Arc[][2]={{0.,.18},{.08,-.64},{.33,-1.02},{.79,-1.23},
        {1.8,-1.36},{5.,-1.51},{10.,-1.79},{15.,-2.06},{17.86,-2.24},{18.69,-2.19},
        {19.15,-1.96},{19.35,-1.67},{19.32,-1.47},{18.98,-1.19},{18.08,-.78},
        {16.,-.19},{11.,.75},{6.,1.32},{2.46,1.62},{1.18,1.61},{.51,1.44},{.14,.99},{0.,.18}};
    constexpr int Rows=int(std::size(Arc))-1,Span=88;
    const auto Start=Paint.Vertices.size();
    Grid(Paint,Span,Rows,[&](double U,double V)
    {
        const auto& D=Arc[std::lround(V*Rows)];
        const auto P=Section(65.*std::sin((U-.5)*std::numbers::pi),D[0],D[1]);
        return Enamel(P.X,P.Y,P.Z,U,V);
    });
    for (int K=0;K<=Span;++K)
    {
        auto& A=Paint.Vertices[Start+K];
        auto& B=Paint.Vertices[Start+Rows*(Span+1)+K];
        const double L=std::hypot(A.Normal[0]+B.Normal[0],A.Normal[1]+B.Normal[1],A.Normal[2]+B.Normal[2]);
        for (int J=0;J<3;++J) A.Normal[J]=B.Normal[J]=float((A.Normal[J]+B.Normal[J])/L);
    }
    for (int Side:{-1,1})
    {
        const auto Base=std::uint32_t(Paint.Vertices.size());
        for (int J=-1;J<=Rows;++J)
        {
            const auto P=J<0 ? Section(Side*65.,10.,-.5) :
                Point(Paint.Vertices[Start+J*(Span+1)+(Side>0 ? Span : 0)]);
            auto V=Enamel(P.X,P.Y,P.Z,.5,.5);
            V.Normal[1]=float(Side);
            Paint.Vertices.push_back(V);
            if (J>0) Paint.Indices.insert(Paint.Indices.end(),{Base,Base+J+(Side<0),Base+J+(Side>0)});
        }
    }
}

inline bool Mount(const FRefinedSection& Lid,FRefinedSection& Bases,FRefinedSection& Trim,int S)
{
    constexpr int N=40;
    V3 Low[N+1],High[N+1];
    for (int K=0;K<N;++K)
    {
        const double T=2.*std::numbers::pi*K/N;
        const auto Shaped=[](double A){return std::copysign(std::pow(std::abs(A),.62),A);};
        const double C=Shaped(std::cos(T)),D=Shaped(std::sin(T));
        const double X=S ? -197.65+4.17*C : -202.5+4.97*C;
        const double Y=S ? S*58.31+2.08*D : 11.47*D;
        const double Z=Samara::Support(Lid,X,Y);
        if (!(Z>89. && Z<103.)) return false;
        Low[K]={X,Y,Z};
        High[K]=Section(S ? 59.52*S+4.66*D : 15.25*D,9.82+(S ? 6.33 : 8.62)*C,-.44);
    }
    Low[N]=Low[0]; High[N]=High[0];
    Grid(Trim,N,2,[&](double U,double V)
    {
        const auto Q=Low[std::lround(N*U)];
        auto P=Enamel(Q.X,Q.Y,Q.Z-.21+.41*V,U,V);
        Vintage::FinishVertex(P,Vintage::Black);
        return P;
    });
    Grid(Bases,N,8,[&](double U,double V)
    {
        const auto K=std::lround(N*U);
        const auto A=Low[K],B=High[K];
        const double Blend=V*(.17+.83*V);
        return Enamel(std::lerp(A.X,B.X,Blend),std::lerp(A.Y,B.Y,Blend),
            std::lerp(A.Z+.2,B.Z,V*(1.57-.57*V)),U,V);
    });
    return true;
}

// Сигнал посажен в нишу центральной опоры. Только рассеиватель
// относится к MI4, наружный кант остаётся тёмным при торможении.
inline void Brake(FRefinedSection& Trim,FRefinedSection& Lamp)
{
    constexpr double Ring[][3]={{14.76,1.97,4.85},{13.78,1.94,1.05},{13.52,1.84,-.12},
        {13.34,1.76,-.22},{12.87,1.56,-.22},{12.69,1.42,-.14},{12.61,1.39,-.28}};
    const auto At=[&](double U,double V,int K,double Depth)
    {
        const auto& R=Ring[K];
        const double Z=2.*V-1.,B=Step(.25,1.,std::abs(Z));
        const double Y=(2.*U-1.)*(R[0]-.75*B);
        return Enamel(-216.31+.00157*Y*Y+R[2]-Depth,Y,103.1+R[1]*Z-.16*B,U,1.-V);
    };
    for (int S=0;S<4;++S)
        Grid(Trim,S%2 ? 12 : 64,6,[&](double U,double V)
        {
            const double A[]={U,1.,1.-U,0.},B[]={0.,U,1.,1.-U};
            const int K=int(std::lround(6.*V));
            auto P=At(A[S],B[S],K,0.);
            Vintage::FinishVertex(P,K>=5 ? Vintage::Ruby : Vintage::Black);
            return P;
        },true);
    Grid(Lamp,64,12,[&](double U,double V)
    {
        const int K=int(std::lround(U*64.)),J=int(std::lround(V*12.));
        const double Crown=4.*V*(1.-V)*4.*U*(1.-U);
        const double Rib=K%2 ? .079 : .023;
        const bool Rim=K==0 || K==64 || J==0 || J==12;
        auto P=At(U,V,6,Rim ? 0. : .12*Crown+Rib+.013*(J%2));
        P.Color[0]=std::uint8_t(Rim ? 93 : 103+67*Crown+690*Rib);
        P.Color[1]=7; P.Color[2]=6;
        return P;
    },true);
}

inline bool Apply(int Panel,std::vector<FSection>& Parts,std::vector<FRefinedSection>& Storage)
{
    if (Panel>0 && Panel!=14) return true;
    if (Parts.size()!=Storage.size()) return false;
    const auto Find=[&](unsigned Material)
    {
        return std::size_t(std::find_if(Parts.begin(),Parts.end(),[&](const auto& S)
            {return S.Material==Material;})-Parts.begin());
    };
    const auto I=Find(21),J=Find(1),K=Find(4);
    if (I>=Parts.size() || J>=Parts.size() || (Panel!=0 && K>=Parts.size())) return false;
    auto& Paint=Storage[I];
    auto& Trim=Storage[J];
    Vintage::Remove(Paint,OldPaint);
    Vintage::Remove(Trim,OldTrim);
    for (auto& Vertex:Paint.Vertices) Shape(Vertex);
    if (Panel<=0) Press(Paint,Trim,false);
    if (Panel!=0)
    {
        Press(Paint,Trim,true);
        FRefinedSection Bases;
        for (int Side:{-1,0,1}) if (!Mount(Paint,Bases,Trim,Side)) return false;
        const auto Offset=std::uint32_t(Paint.Vertices.size());
        Paint.Vertices.insert(Paint.Vertices.end(),Bases.Vertices.begin(),Bases.Vertices.end());
        for (auto Index:Bases.Indices) Paint.Indices.push_back(Offset+Index);
        Bridge(Paint);
        auto& Light=Storage[K];
        if (Panel==14) Light={};
        Brake(Trim,Light);
        TorpBody::FinishFaces(Light);
        Parts[K]=Light.View(4);
    }
    TorpBody::FinishFaces(Paint);
    TorpBody::FinishFaces(Trim);
    Parts[I]=Paint.View(21);
    Parts[J]=Trim.View(1);
    return true;
}
}
