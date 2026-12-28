// Посадка существующих елей остаётся в world.json. В редакторе строим
// три детализации из осей и ярусов конкретного P35M, в сантиметрах UE.
// Прежние слоты коры 61 и хвои 62, прежняя капсула для столкновений.
#pragma once
#include "P35Refine.h"
#include <array>
#include <cmath>
#include <string_view>

namespace PosadkaBake::Spruce
{
inline constexpr std::array<float,3> Screen{1.f,.54f,.20f};
inline constexpr double Circle=6.283185307179586;
inline int Species(std::string_view Name)
{
    return Name=="nature_8" ? 8 : Name=="nature_9" ? 9 : Name=="nature_10" ? 10 : 0;
}

struct Level
{
    FRefinedSection Bark,Needles;
    std::vector<FSection> Parts() const { return {Bark.View(61),Needles.View(62)}; }
    int Triangles() const { return int((Bark.Indices.size()+Needles.Indices.size())/3); }
};
using Tree=std::array<Level,3>;

struct V3
{
    double X,Y,Z;
    V3 operator+(V3 B) const { return {X+B.X,Y+B.Y,Z+B.Z}; }
    V3 operator-(V3 B) const { return {X-B.X,Y-B.Y,Z-B.Z}; }
    V3 operator*(double T) const { return {X*T,Y*T,Z*T}; }
    V3 Cross(V3 B) const { return {Y*B.Z-Z*B.Y,Z*B.X-X*B.Z,X*B.Y-Y*B.X}; }
    double Dot(V3 B) const { return X*B.X+Y*B.Y+Z*B.Z; }
    double Size() const { return std::sqrt(Dot(*this)); }
    V3 Unit() const { return *this*(1./std::max(Size(),1.e-9)); }
};
inline constexpr V3 Up{0.,0.,1.};
inline V3 Position(const FVertex& V) { return {V.Position[0],V.Position[1],V.Position[2]}; }
inline V3 Mix(V3 A,V3 B,double T) { return A+(B-A)*T; }
inline double Sat(double V) { return std::clamp(V,0.,1.); }
inline double Smooth(double V) { V=Sat(V); return V*V*(3.-2.*V); }
inline V3 Facing(double Angle) { return {std::cos(Angle),std::sin(Angle),0.}; }

// Отдельное зерно для каждой ветви. Число деталей в другом LOD не
// меняет ни одну из осей, ни оттенок соседней ветви.
struct Jitter
{
    std::uint32_t State;
    double operator()()
    {
        State=1664525u*State+1013904223u;
        return (State>>8)*(1./16777216.);
    }
};

inline FVertex Make(V3 P,V3 N,double U,double V,V3 Tint)
{
    const auto Channel=[](double C){return std::uint8_t(std::clamp(C+.5,0.,255.));};
    N=N.Unit();
    return {{float(P.X),float(P.Y),float(P.Z)},{float(N.X),float(N.Y),float(N.Z)},
            {float(U),float(V)},{Channel(Tint.X),Channel(Tint.Y),Channel(Tint.Z),255}};
}

inline void Face(FRefinedSection& S,std::uint32_t A,std::uint32_t B,std::uint32_t C)
{
    S.Indices.insert(S.Indices.end(),{A,B,C});
}

struct Stem
{
    int Id;
    double Height,Lean,Limit;
    V3 Centre(double Z) const
    {
        const double H=Sat(Z/Height);
        // Небольшое отклонение верхней части при неподвижном комле.
        const double Drift=Id==8 ? -19. : Id==9 ? 28. : -41.;
        const double Bend=Smooth((H-.36)/.62);
        const double Curl=std::sin(Circle*(H-.4))*Bend;
        return {Drift*Bend+8.*Curl,Lean*H+.55*Drift*Bend-6.*Curl,Z};
    }
    double Radius(double Z) const
    {
        const double H=Sat(Z/Height);
        return 1.38+20.8*std::pow(1.-H,.84)+6.3*std::exp(-std::max(Z,0.)/28.);
    }
    V3 Point(double Z,double A) const
    {
        // Корневые наплывы продолжаются по стволу и сходят на нет.
        const double R=Radius(Z);
        const double T=A+Id*.83;
        const double Flare=(1.+std::cos(5.*T+Z*.0014))*.5;
        const double Ridge=4.3*Flare*Flare*std::exp(-std::max(0.,Z)/45.);
        return Centre(Z)+Facing(A)*(R*(1.+.032*std::sin(3.*T)+.022*std::cos(7.*T-.004*Z))+Ridge);
    }

    void Trunk(FRefinedSection& Bark,int Lod) const
    {
        const int Sides=Lod==0 ? 28 : Lod==1 ? 16 : 10;
        const std::array<double,15> Zs{-30.,0.,9.,23.,44.,72.,110.,165.,.2*Height,
            .33*Height,.46*Height,.62*Height,.75*Height,.91*Height,Height};
        int Rows=0;
        for(int Row=0;Row<int(Zs.size());++Row)
        {
            if(Lod==1 && (Row==2 || Row==4 || Row==7 || Row==9 || Row==11 || Row==13)) continue;
            if(Lod==2 && Row!=0 && Row!=1 && Row!=5 && Row!=9 && Row!=12 && Row!=14) continue;
            const double Z=Zs[Row];
            for(int I=0;I<=Sides;++I)
            {
                const double A=Circle*(I%Sides)/Sides;
                const V3 Along=Point(Z+1.,A)-Point(Z-1.,A);
                const V3 Around=Point(Z,A+.015)-Point(Z,A-.015);
                const auto Tint=V3{112.,101.,91.}*((.70+.30*Smooth((Z+3.)/54.))*(.96+.04*std::cos(A*5.+Id)));
                const auto K=std::uint32_t(Bark.Vertices.size());
                Bark.Vertices.push_back(Make(Point(Z,A),Around.Cross(Along),2.*I/Sides,1.-Z/90.,Tint));
                if(Rows && I)
                {
                    const auto J=K-Sides-1;
                    Face(Bark,J-1,K-1,J);
                    Face(Bark,J,K-1,K);
                }
            }
            ++Rows;
        }
        const auto Top=std::uint32_t(Bark.Vertices.size());
        Bark.Vertices.push_back(Make(Centre(Height),Up,.5,.5,{87.,81.,68.}));
        for(int I=0;I<Sides;++I) Face(Bark,Top,Top-I-1,Top-I-2);
    }
};

// Древесная ось меняет направление вместе с хвоей. Для боковых веток
// нормали строим в поперечном сечении, а не по мировой вертикали.
template<std::size_t N>
inline void Limb(FRefinedSection& S,const std::array<V3,N>& Path,double Root,int Sides,V3 Color)
{
    const V3 Side=Up.Cross(Path.back()-Path.front()).Unit();
    double Distance=0.;
    for(std::size_t J=0;J<N;++J)
    {
        const V3 D=(Path[std::min(J+1,N-1)]-Path[J ? J-1 : 0]).Unit();
        const V3 Binormal=D.Cross(Side).Unit(),Cross=Binormal.Cross(D);
        if(J) Distance+=(Path[J]-Path[J-1]).Size();
        const double T=double(J)/(N-1);
        for(int I=0;I<=Sides;++I)
        {
            const double A=Circle*(I%Sides)/Sides;
            const auto K=std::uint32_t(S.Vertices.size());
            const auto Normal=Cross*std::cos(A)+Binormal*std::sin(A);
            double Radius=Root*(1.-.86*T)*(N==4 && J==1 ? 1.42 : 1.);
            V3 Outward=Normal+D*.018;
            V3 Tint=Color*(.86+.14*T);
            if constexpr(N==5)
            {
                // Сухой сучок выходит из плавного наплыва. Первые два
                // кольца близки к нормали ствола, к третьему виден изгиб.
                constexpr double Width[]{1.,.61,.35,.223,.055};
                constexpr double Lift[]{.14,.32,.92,1.,1.};
                constexpr double Slope[]{1.,.98,.29,.04,.018};
                Radius=Root*Width[J];
                const auto Across=V3{D.X,D.Y,0.}.Unit();
                Outward=Normal*Lift[J]+(J<2 ? Across : D)*Slope[J];
                Tint=Mix(V3{109.,99.,89.},Tint,Smooth(T*1.7));
            }
            const auto P=Path[J]+Normal*Radius;
            // M_SpruceBark сшивает две выборки в пределах оборота.
            // Ширина старой развёртки в A сохраняет масштаб коры. A=255 у ствола.
            auto Vertex=Make(P,Outward,double(I)/Sides,1.-Distance/73.,Tint);
            Vertex.Color[3]=std::uint8_t(.5+255.*std::min(.75,Circle*Root/62.));
            S.Vertices.push_back(Vertex);
            if(J && I)
            {
                const auto H=K-Sides-1;
                Face(S,H-1,K-1,H);
                Face(S,H,K-1,K);
            }
        }
    }
}

struct Bough
{
    V3 Root,Elbow,Tip,Side;
    double Width,Twist,Drape;
    V3 At(double T) const
    {
        return T<=.5 ? Mix(Root,Elbow,2.*T) : Mix(Elbow,Tip,2.*T-1.);
    }
};

// Читаем центры трёх рядов по раскладке UV. В каждом полном ярусе
// есть основные лапы (3 x 3) и более узкие боковые побеги (2 x 3).
inline bool Grid(const FSection& S,std::uint32_t Start,bool Main,std::array<V3,3>& Axis)
{
    constexpr int Left[]={0,3,7},Right[]={4,5,8},Middle[]={1,2,6};
    constexpr int SmallLeft[]={0,3,5},SmallRight[]={1,2,4};
    for(int J=0;J<3;++J)
    {
        const auto L=S.Vertex(Start+(Main ? Left[J] : SmallLeft[J]));
        const auto R=S.Vertex(Start+(Main ? Right[J] : SmallRight[J]));
        const float V=1.f-float(J)*.5f;
        if(L.UV[0]!=0 || R.UV[0]!=1 || L.UV[1]!=V || R.UV[1]!=V) return false;
        Axis[J]=Mix(Position(L),Position(R),.5);
        if(Main)
        {
            const auto C=S.Vertex(Start+Middle[J]);
            if(C.UV[0]!=.5f || C.UV[1]!=V) return false;
            Axis[J]=Position(C);
        }
    }
    return true;
}

inline V3 Bound(V3 P,const Stem& Pine)
{
    const double F=std::min(1.,Pine.Limit/std::max(.1,std::hypot(P.X,P.Y)));
    // Сохраняем просвет у земли без плоского среза нижней кромки.
    return {P.X*F,P.Y*F,std::min(Pine.Height,P.Z>=45. ? P.Z : 18.+27.*std::exp((P.Z-45.)/27.))};
}

inline Bough Major(const Stem& Pine,const std::array<V3,3>& Axis,Jitter& Random)
{
    const auto D=Axis[2]-Axis[0];
    const double H=Axis[0].Z/Pine.Height;
    const double Z=Axis[0].Z+(Random()-.5)*(42.-18.*H);
    const auto Root=Pine.Centre(Z);
    const double Az=std::atan2(D.Y,D.X);
    const double Aspect=std::max(0.,std::cos(Az-Pine.Id*2.37+H*.65));
    const double Age=(Pine.Id-8)*.5;
    const double Sparse=Smooth((.29-H)*6.);
    const double Shade=Age*Aspect*Aspect*(.22+.24*Sparse);
    // Три характера кроны. Густая вершина, широкая раскидистая
    // середина или открытая нижняя часть со старыми, короткими лапами.
    const double Taper=Pine.Id==8 ? .10-.26*H*H : Pine.Id==9 ? .06*H-.035 :
        .36*Smooth((.26-H)/.15)+.04-.10*H;
    const double Gap=std::pow(std::max(0.,std::cos(2.4*Az+23.*H+Pine.Id)),6.);
    const double Width=std::max(.26,1.04-Shade-Taper-.14*Random()-.20*Gap+.10*H*H);
    const auto Dir=Facing(Az+.12*(Random()-.5));
    const auto Side=Up.Cross(Dir);
    const double Span=std::hypot(D.X,D.Y)*Width;
    const double Drop=(.18*Age-.059)*(1.-H)*Span;
    const double Lift=(Random()-.38)*Span*.18;
    const double TipZ=Z+D.Z-Drop+Lift+(Pine.Id==8 ? 5. : -3.)*H;
    const double ElbowZ=Z+(Axis[1].Z-Axis[0].Z)*.78-Drop*.7+Lift*.44;
    const auto Elbow=Bound(Root+Dir*(Span*.50)+Side*(Span*.077*(Random()-.5))+Up*(ElbowZ-Z),Pine);
    const auto Tip=Bound(Root+Dir*Span+Up*(TipZ-Z),Pine);
    const double Tilt=(Random()-.5)*1.25;
    return {Root,Elbow,Tip,Side,Span*(.278+.072*Random()),Tilt,.12+Age*.28};
}

inline Bough Hanging(const Stem& Pine,const Bough& Parent,Jitter& Random,double Sign)
{
    const double T=.23+.45*Random();
    const auto P=Parent.At(T);
    const auto Forward=Parent.Side.Cross(Up);
    const auto Dir=(Forward*.72+Parent.Side*Sign).Unit();
    const double L=Parent.Width*(1.12+.63*Random());
    const double Fall=.44+Random()*.43+(Pine.Id-8)*.16;
    const auto Elbow=Bound(P+Dir*(L*.48)-Up*(L*Fall*.42),Pine);
    const auto Tip=Bound(P+Dir*(L*.87)-Up*(L*Fall),Pine);
    return {P,Elbow,Tip,Up.Cross(Dir),L*.31,Sign*(.17+.5*Random()),.32};
}

// Маска хвои MI62, основание в (0.5, 1). Рёбра и центральный
// прожилок проходят по одним и тем же точкам в обеих ближних сетках.
inline void Frond(FRefinedSection& S,const Stem& Pine,const Bough& B,bool Fold,V3 Tint)
{
    const int Columns=Fold ? 3 : 2;
    const auto Forward=B.Side.Cross(Up);
    for(int Row=0;Row<3;++Row)
    {
        const double T=.5*Row;
        const auto P=B.At(T);
        const auto Along=(Row==0 ? B.Elbow-B.Root : Row==1 ? B.Tip-B.Root : B.Tip-B.Elbow).Unit();
        const double Twist=B.Twist*(1.-.32*T);
        const auto Across=B.Side*std::cos(Twist)+Up*std::sin(Twist);
        const double Half=B.Width*(Row==0 ? .88 : Row==1 ? 1. : .78);
        const auto Normal=Along.Cross(Across).Unit();
        const auto Color=Tint*(Row==0 ? .42 : Row==1 ? .82 : 1.);
        for(int I=0;I<Columns;++I)
        {
            const double U=double(I)/(Columns-1);
            const double X=U*2.-1.;
            const auto V=Bound(P+Across*(X*Half)-Up*(std::abs(X)*Half*B.Drape),Pine);
            const auto N=Normal*.48+Up*.39+Forward*.65+B.Side*(X*.27);
            const auto K=std::uint32_t(S.Vertices.size());
            S.Vertices.push_back(Make(V,N,U,1.-T,Color));
            if(Row && I)
            {
                const auto L=K-Columns;
                Face(S,L-1,L,K);
                Face(S,L-1,K,K-1);
            }
        }
    }
}

inline void Wood(Level& Out,int Lod,const Bough& B,double H)
{
    const auto Span=(B.Tip-B.Root).Size();
    const V3 Color{91.,79.,68.};
    if(Lod==2 || (Lod==1 && H>.235)) return;
    const double R=std::clamp(.016*Span,.64,4.1);
    if(Lod==1)
    {
        Limb<2>(Out.Bark,{B.Root,B.Elbow},R,5,Color);
        return;
    }
    const auto Tip=B.At(.92);
    const int Facets=H<.36 ? 7 : 5;
    // У основания старых нижних веток кора образует воротник.
    const double Shoulder=std::min(.66,23./(B.Elbow-B.Root).Size());
    if(H<.28 && R>1.9)
    {
        const auto Collar=Mix(B.Root,B.Elbow,Shoulder);
        Limb<4>(Out.Bark,{B.Root,Collar,B.Elbow,Tip},R*1.27,Facets,Color);
    }
    else Limb<3>(Out.Bark,{B.Root,B.Elbow,Tip},R,Facets,Color);
    if(H<.36)
    {
        // Нижние лапы имеют короткие древесные развилки под хвоей.
        for(const double Sign:{-1.,1.})
        {
            const auto Root=B.At(.42+Sign*.05);
            const auto End=B.At(.67)+B.Side*(Sign*.57*B.Width)-Up*(B.Width*(B.Drape*.61-Sign*B.Twist*.52));
            Limb<2>(Out.Bark,{Root,End},R*.34,5,Color);
        }
    }
}

// Нижние сухие сучья. Обход вокруг собственного направления сохраняет
// сечение даже при почти горизонтальном росте ветки.
inline void Snags(FRefinedSection& Bark,const Stem& Pine,const FSection& Old,int Lod)
{
    if(Lod==2) return;
    for(int I=0;I<7;++I)
    {
        const auto A=Position(Old.Vertex(40+8*I));
        auto B=Position(Old.Vertex(41+8*I));
        // Локальная разводка с соседними ветвями на трёх исходных моделях.
        // Дальний уровень не содержит этих сучьев. Средний остаётся прежним.
        if(!Lod && Pine.Id==10 && I==2) B=B-Up.Cross(B-A).Unit()*10.;
        const auto Root=Pine.Centre(A.Z);
        const auto Kink=Mix(Root,B,.58)-Up*(4.+(I%4));
        const auto End=Mix(Kink,B,.72);
        const double R=1.95+(I%3)*.26;
        if(Lod==1) Limb<3>(Bark,{Root,Kink,End},R,5,{96.,89.,80.});
        else
        {
            // Ищем выход оси на поверхность с учётом сбежистости и
            // корневых наплывов. Начальное кольцо спрятано под корой.
            const bool Twin=Pine.Id==10 && I==6;
            const bool Crowded=(Pine.Id==8 && I==5) || (Pine.Id==9 && I==4);
            const auto Base=Pine.Centre(A.Z-(Twin ? 8. : Crowded ? 3. : 0.));
            const double Angle=std::atan2(Kink.Y-Base.Y,Kink.X-Base.X)-(Twin ? .10 : 0.);
            const auto Across=Facing(Angle);
            const auto Dir=(Across*std::hypot(Kink.X-Base.X,Kink.Y-Base.Y)+Up*(Kink.Z-Base.Z)).Unit();
            const double Inv=1./std::max(.1,Dir.Dot(Across));
            double Exit=Pine.Radius(Base.Z)*Inv;
            for(int Pass=0;Pass<3;++Pass)
                Exit=(Pine.Point(Base.Z+Exit*Dir.Z,Angle)-Base).Dot(Across)*Inv;
            const auto Seam=Base+Dir*Exit;
            Limb<5>(Bark,{Seam-Dir*3.8,Seam+Dir*.9,Seam+Dir*4.5,Kink,End},R*2.55,8,{96.,89.,80.});
            const double Fork=Pine.Id==9 && I==3 ? 2. : I%2 ? 8. : -8.;
            const auto Spur=Mix(Kink,B,.47)+Up*(5.+I)+Up.Cross(B-A).Unit()*Fork;
            Limb<2>(Bark,{Kink,Spur},.83,5,{105.,97.,86.});
        }
    }
}

inline bool Build(int Id,const std::vector<FSection>& Source,Tree& Result)
{
    if(Id<8 || Id>10 || Source.size()!=2) return false;
    const auto& Bark=Source[0];
    const auto& Leaves=Source[1];
    if(Bark.Material!=61 || Bark.NumVertices!=96 || Bark.NumIndices!=288 ||
       Leaves.Material!=62 || Leaves.NumVertices!=2715 || Leaves.NumIndices!=6774) return false;
    const double Height=Bark.Vertex(30).Position[2];
    double Radius=0.,Lean=0.;
    for(int I=30;I<39;++I) Lean+=Bark.Vertex(I).Position[1]/9.;
    for(std::uint32_t I=0;I<Leaves.NumVertices;++I)
    {
        const auto P=Position(Leaves.Vertex(I));
        Radius=std::max(Radius,std::hypot(P.X,P.Y));
    }
    if(Height<1200. || Height>1420. || Radius<275. || Radius>340. || std::abs(Lean)>15.) return false;
    const Stem Pine{Id,Height,Lean,Radius-.3};
    Tree Staged;
    for(int Lod=0;Lod<3;++Lod)
    {
        Pine.Trunk(Staged[Lod].Bark,Lod);
        Snags(Staged[Lod].Bark,Pine,Bark,Lod);
    }
    int Count=0;
    Bough Parent{};
    std::uint32_t Start=0;
    for(int I=0;I<338;++I)
    {
        if(Start+9>Leaves.NumVertices) return false;
        const bool Full=Leaves.Vertex(Start+1).UV[0]==.5f;
        if(!Full && !Count) return false;
        std::array<V3,3> Axis;
        if(!Grid(Leaves,Start,Full,Axis)) return false;
        Start+=Full ? 9 : 6;
        Jitter Random{unsigned(Id*15881+I*2543)};
        Bough B{};
        if(Full)
        {
            if(Axis[0].Z<70. || Axis[0].Z>Height || (Axis[2]-Axis[0]).Size()<12.) return false;
            B=Major(Pine,Axis,Random);
            Parent=B;
            ++Count;
        }
        else
        {
            const double Sign=(Axis[2]-Parent.Root).Dot(Parent.Side)<0. ? -1. : 1.;
            B=Hanging(Pine,Parent,Random,Sign);
        }
        const double H=B.Root.Z/Height;
        const double Exposure=(.79+.21*H)*(.90+.14*Random());
        const auto Tint=V3{Id==9 ? 246. : 223.,253.,Id==10 ? 242. : 211.}*Exposure;
        // Сильнее провисающие лапы оставляем со складкой, круто
        // повёрнутые без неё. Одинаковые UV и форма во всех трёх LOD.
        const bool Fold=Full && std::abs(B.Twist)<.23;
        if(Full && !Fold) B.Drape=0.;
        for(int Lod=0;Lod<3;++Lod)
        {
            auto& Layer=Staged[Lod];
            if(Full) Wood(Layer,Lod,B,H);
            Frond(Layer.Needles,Pine,B,Fold,Tint);
        }
    }
    if(Start!=2703 || Count!=225) return false;
    // Боковые побеги у проводника короче старших лап, растут вверх.
    // У верхушки не должно быть длинного голого шеста между ярусами.
    for(int J=0;J<9;++J)
    {
        const double Z=Height-83.+J*7.;
        const auto P=Pine.Centre(Z);
        const auto D=Facing(J*2.398+Id);
        const double Reach=(Height-Z)*.55;
        const Bough Leader{P,P+D*(Reach*.6)+Up*(Reach*.32),P+D*Reach+Up*(Reach*.97),
                           Up.Cross(D),Reach*.43,.22*std::sin(J+Id),.05};
        for(auto& LevelData:Staged)
            Frond(LevelData.Needles,Pine,Leader,false,{233.,255.,204.});
    }
    // Сохраняем три пересекающиеся ветви верхушки, включая ось наклона
    // исходного дерева. Единый контур лидера на всех дистанциях.
    for(auto& Layer:Staged)
    {
        auto& S=Layer.Needles;
        const auto Offset=std::uint32_t(S.Vertices.size());
        for(auto I=Start;I<Leaves.NumVertices;++I)
        {
            auto V=Leaves.Vertex(I);
            const double Z=V.Position[2];
            const auto New=Pine.Centre(Z);
            V.Position[0]+=float(New.X);
            V.Position[1]+=float(New.Y-Lean*Sat(Z/Height));
            // У исходной верхушки одна карточка обращена против своих
            // нормалей. Обе стороны MI62 следуют внешнему обходу.
            const auto Base=Start+((I-Start)/4)*4;
            const auto First=Position(Leaves.Vertex(Base));
            const auto Outer=(Position(Leaves.Vertex(Base+2))-First).Cross(Position(Leaves.Vertex(Base+1))-First);
            if(Outer.Dot({V.Normal[0],V.Normal[1],V.Normal[2]})<0.)
                for(auto& C:V.Normal) C=-C;
            S.Vertices.push_back(V);
        }
        for(auto I=Leaves.NumIndices-18;I<Leaves.NumIndices;++I)
        {
            const auto Index=Leaves.IndexAt(I);
            if(Index<Start || Index>=Leaves.NumVertices) return false;
            S.Indices.push_back(Offset+Index-Start);
        }
    }
    Result=std::move(Staged);
    return true;
}
}
