// Исходная система P35M, сантиметры. Одна непрерывная форма для панелей,
// оптики и внутреннего каркаса, включая общие вершины по краям проёмов.
#pragma once

#include "P35Mesh.h"
#include "P35NoseTrim.h"
#include <algorithm>
#include <cmath>

namespace PosadkaBake::Coachwork
{
inline void Nose(int Model,double X,double Y,double Z,double& DX,double& DY,double& DZ);

// Электрическая лампа и отражатель — один круглый узел под наклонным
// рассеивателем. Компенсируем растяжение проёма в касательной плоскости.
inline void FitProjector(int Model,FVertex& V,double End,double HalfWidth)
{
    const double X=V.Position[0],Y=std::abs(V.Position[1]),Z=V.Position[2];
    if (X<End-14. || Y<25. || Y>65. || Z<52. || Z>74.) return;
    const auto* C=V.Color;
    const bool Emitter=C[0]==66 && C[1]==76 && C[2]==80;
    const bool Bowl=C[0]==173 && std::abs(V.UV[0]+12.17f)<.001 && std::abs(V.UV[1]+12.85f)<.001;
    const bool Amber=C[0]==235 && std::abs(V.UV[0]+12.17f)<.001 && std::abs(V.UV[1]+12.17f)<.001;
    if (!Emitter && !Bowl && !Amber) return;
    const bool Outer=Y>(Model==3 ? 41. : Model==4 ? 43.3 : 44.35);
    const double Centre=Model==3 ? (Outer ? 48.07 : 34.01) :
        (Outer ? 49.78 : 37.01)+(Model==4 ? 0. : .95);
    const double Mid=Model==3 ? 60.9 : Model==4 ? 61.75 : Model==5 ? 65.85 : 62.75;
    const double Bow=8.5/std::pow(.945*HalfWidth,2);
    double A=1.,B=0.,D=0.,E=1.,U=Y,W=Z;
    if (Amber)
    {
        if (Model==3) return;
        A=Model==5 ? .72 : 1.55;
        E=Model==5 ? .76 : .22;
        U=Y+(Model==5 ? 0. : -6.05)+(A-1.)*(Y-(Model==4 ? 59.82 : 60.77));
        W=Mid+(Model==5 ? .45 : 3.42)+E*(Z-Mid);
    }
    else
    {
        const double R=(Model==3 ? 3.87 : Model==5 ? 6.61 : 5.04)*(Outer ? 1. : .83);
        if (Emitter && std::hypot(Y-Centre,Z-Mid)>.72*R) return; // полоска габарита
        const auto Sample=[&](double P,double Q)
        {
            double DX=0.,DY=0.,DZ=0.;
            Nose(Model,End-.16*(Q-50.)-Bow*P*P,P,Q,DX,DY,DZ);
            return std::pair{P+DY,Q+DZ};
        };
        const auto [Y0,Z0]=Sample(Centre,Mid);
        const auto [Y1,Z1]=Sample(Centre+.1,Mid);
        const auto [Y2,Z2]=Sample(Centre,Mid+.1);
        const double K=.1*(Outer ? 1.14 : 1.08)/((Y1-Y0)*(Z2-Z0)-(Y2-Y0)*(Z1-Z0));
        A=K*(Z2-Z0)/.945; B=K*(Y0-Y2);
        D=K*(Z0-Z1)/.945; E=K*(Y1-Y0);
        U=Centre+A*(Y-Centre)+B*(Z-Mid);
        W=Mid+D*(Y-Centre)+E*(Z-Mid);
    }
    // Глубину отсчитываем по исходной параболе стекла. Нормали переводим
    // обратной транспонированной матрицей до общей формовки.
    const double Sign=V.Position[1]<0 ? -1. : 1.;
    V.Position[0]=float(X-.16*(W-Z)-Bow*(U*U-Y*Y));
    V.Position[1]=float(Sign*U);
    V.Position[2]=float(W);
    const double NX=V.Normal[0],Det=A*E-B*D;
    const double NY=Sign*V.Normal[1]+NX*(.16*D+2.*Bow*(U*A-Y));
    const double NZ=V.Normal[2]+NX*(.16*(E-1.)+2.*Bow*U*B);
    V.Normal[1]=float(Sign*(NY*E-NZ*D)/Det);
    V.Normal[2]=float((NZ*A-NY*B)/Det);
}

// Совмещаем наружную отбортовку капота с верхним контуром крыла до
// разбиения. Развёртка одинаковая у целого кузова и съёмных панелей.
// У универсала свой четырёхрядный кант с подворотом и сменные капоты.
inline void FitBonnet(int Model,const FSection& S,std::vector<FVertex>& Buffer)
{
    if (Model<0 || Model>6) return;
    enum class Grid : unsigned char { Other, Body, Top, Hem };
    std::vector<Grid> Which(Buffer.size());
    struct Point { double X=0,Y=0,Z=0; };
    Point Rail[2][160]{};
    for (unsigned I=0;I<S.NumIndices;I+=3)
    {
        const unsigned Id[]={S.IndexAt(I),S.IndexAt(I+1),S.IndexAt(I+2)};
        const auto& A=Buffer[Id[0]];
        if (A.Position[0]<74. || A.Position[2]<51.) continue;
        const auto Delta=[&](int K)
        {
            const auto U=A.UV[K], V=Buffer[Id[1]].UV[K], W=Buffer[Id[2]].UV[K];
            return std::max({U,V,W})-std::min({U,V,W});
        };
        const double DU=Delta(0), DV=Delta(1);
        Grid Kind=Grid::Other;
        if (std::abs(18*DU-1.)<.0001 && DV==.5) Kind=Grid::Hem;
        else if (std::abs(28*DU-1.)<.0001 && std::abs(18*DV-1.)<.0001) Kind=Grid::Top;
        else if (DU>.006 && DU<.007 && DV>.034 && DV<.038) Kind=Grid::Body;
        if (Kind==Grid::Other) continue;
        for (unsigned J:Id)
        {
            Which[J]=Kind;
            if (Kind!=Grid::Body) continue;
            const auto& V=Buffer[J];
            const auto& P=V.Position;
            const int Column=int(std::round(V.UV[0]/DU));
            if (Column>=0 && Column<160)
            {
                auto& R=Rail[P[1]<0][Column];
                if (P[2]>R.Z) R={P[0],std::abs(P[1]),P[2]};
            }
        }
    }
    // На капоте и крыле разные узлы сетки. Снимаем высоту и ширину
    // с отрезка фактической верхней кромки при данном продольном X.
    const auto Rim=[&](double X,bool Left)
    {
        Point Last{};
        for (const auto& P:Rail[Left])
        {
            if (!P.X) continue;
            if (Last.X>=X && P.X<=X && Last.X>P.X)
            {
                const double T=(X-P.X)/(Last.X-P.X);
                return Point{X,P.Y+T*(Last.Y-P.Y),P.Z+T*(Last.Z-P.Z)};
            }
            Last=P;
        }
        return Last;
    };
    const auto Unit=[](FVertex& V,double NX,double NY,double NZ)
    {
        const double L=std::hypot(NX,NY,NZ);
        V.Normal[0]=float(NX/L);
        V.Normal[1]=float(NY/L);
        V.Normal[2]=float(NZ/L);
    };
    constexpr double Height[]={79.6,78.6,63.6,67.6,69.6,75.6,70.6};
    constexpr double Straight[]={72.6,71.7,65.7,62.4,63.3,66.2,64.3};
    for (std::size_t J=0;J<Buffer.size();++J)
    {
        auto& V=Buffer[J];
        auto& P=V.Position;
        const double X=P[0], Y=std::abs(P[1]), Z=P[2], Sign=P[1]<0 ? -1. : 1.;
        const double U=V.UV[0], W=V.UV[1];
        const auto& N=V.Normal;
        if (Model && (Which[J]==Grid::Hem || (Which[J]==Grid::Top && (U==0. || U==1.))))
        {
            const auto R=Rim(X,P[1]<0);
            if (!R.X || std::abs(R.Y-Y)>7.) continue;
            // Одна пологая грань до перегиба, затем подворот внутрь.
            // На исходном кузове неизменная ширина полосы оставляла
            // просвет над повторителем и выступ у передней стойки.
            const double Row=Which[J]==Grid::Top ? 1. : W;
            P[1]=float(Sign*(R.Y+(Row==1. ? -1.14 : Row==.5 ? .065 : -.48)));
            if (Row==.5) P[2]=float(std::min(R.Z+.035,Z+.36));
            if (Row==0.) P[2]+=2.4f;
            if (Row<1.)
            {
                const double Slope=Row==.5 ? .70 : -.24;
                Unit(V,N[0],Sign*std::abs(N[1]),std::abs(N[1])*Slope);
            }
        }
        else if (Which[J]==Grid::Top && W<.32 && U>0. && U<1.)
        {
            // Наклон передка утопил рамку фар на 14–41 мм относительно
            // капота. Подводим край к рамке, оставляя шов в 2.5 мм.
            const double F=std::clamp((Straight[Model]+4.5-Y)/4.5,0.,1.);
            const double T=1.-W/.32;
            const double Gap=(Height[Model]-50.)*(Model<=1 ? .05 : .16)-.25;
            P[0]-=float(Gap*F*F*(3.-2.*F)*T*T*(3.-2.*T));
        }
        else if (Which[J]==Grid::Body && X>160. && Y>59. && Z>73.8 && Z<74.2 && N[2]>.35)
        {
            // Продольное ребро не должно заканчиваться белым треугольником
            // в месте, где последний ряд пересекает кромку капота.
            const double T=std::clamp((X-160.)/22.,0.,1.);
            Unit(V,N[0],N[1],N[2]*(1.-.94*T*T*(3.-2.*T)));
        }
    }
}

inline void SeatFrontTrim(int Model,FVertex& V)
{
    if (Model<1 || Model>6 || V.Position[0]<158.f) return;
    constexpr double Ends[]={208.,206.,200.,207.,216.,212.,216.};
    constexpr double HalfWidths[]={83.,81.,82.5,83.,84.,85.,85.};
    if (Model>=3) FitProjector(Model,V,Ends[Model],HalfWidths[Model]);
    const double X=V.Position[0], Y=V.Position[1], Z=V.Position[2];
    const auto Matches=[&](double Rough,double Metal,unsigned R,unsigned G,unsigned B)
    {
        return std::abs(V.UV[0]+12.+Rough)<.001 && std::abs(V.UV[1]+12.+Metal)<.001 &&
            V.Color[0]==R && V.Color[1]==G && V.Color[2]==B;
    };
    // Устанавливаем тыльную стенку и бортики ниши по той же параболе,
    // что у отражателя. Плоский исходный короб проходил сквозь поворотник.
    if (X>Ends[Model]-10.1 && Z>50. && Z<77. && Matches(.35,0.,3,3,3))
    {
        const bool Box=Model==1;
        const double Tilt=Box ? .05 : .16, Taper=Box ? .975 : .945;
        const double Bow=(Box ? 2.8 : 8.5)/(HalfWidths[Model]*HalfWidths[Model]);
        V.Position[0]-=float(Bow*Y*Y+Tilt*(Z-50.));
        V.Position[1]=float(Y*Taper);
        V.Normal[1]=float((V.Normal[1]+2.*Bow*Y*V.Normal[0])/Taper);
        V.Normal[2]+=float(Tilt*V.Normal[0]);
        return;
    }
    if (Model==1) return;
    // Поддон под бампером закругляется раньше, чем наружная панель.
    if (Z>=17.49 && Z<=19.51 && std::abs(Y)>48. && Matches(1.,0.,3,3,3))
    {
        const double A=std::clamp((X-Ends[Model]+24.)/16.,0.,1.);
        const double B=std::clamp((std::abs(Y)-48.)/26.,0.,1.);
        const double T=A*A*(3.-2.*A), W=B*B*(3.-2.*B);
        const double DX=6.*A*(1.-A)*W/16., DY=std::copysign(6.*B*(1.-B)*T/26.,Y);
        V.Position[0]-=float(7.*T*W);
        V.Normal[0]=float(V.Normal[0]/(1.-7.*DX));
        V.Normal[1]+=float(7.*DY*V.Normal[0]);
        return;
    }
    // У пяти переднеприводных кузовов капот закруглён над поворотниками.
    // Прямоугольные углы двух внутренних усилителей выступали наружу до 13 мм.
    // Подгибаем лишь передние концы обоих профилей, сохраняя общую посадку
    // в точках их пересечения. Замок, петли и форсунки остаются на месте.
    if (Z<61. || std::abs(Y)<24.) return;
    if (!Matches(.53,.41,16,19,20) && !Matches(.59,.36,9,10,11)) return;
    const double U=std::clamp((X-Ends[Model]+42.)/26.,0.,1.);
    const double T=std::clamp((std::abs(Y)-24.)/34.,0.,1.);
    const double A=U*U*(3.-2.*U), B=T*T*(3.-2.*T);
    const double DX=6.*U*(1.-U)*B/26., DY=std::copysign(6.*T*(1.-T)*A/34.,Y);
    const double Inset=std::copysign(1.4,Y);
    V.Position[0]-=float(3.6*A*B);
    V.Position[1]-=float(Inset*A*B);
    V.Position[2]-=float(1.35*A*B);
    // Обратная транспонированная матрица подгиба. Нормализация в Shape.
    const double K=(3.6*V.Normal[0]+Inset*V.Normal[1]+1.35*V.Normal[2])/(1.-3.6*DX-Inset*DY);
    V.Normal[0]+=float(K*DX);
    V.Normal[1]+=float(K*DY);
}

inline void Nose(int Model,double X,double Y,double Z,double& DX,double& DY,double& DZ)
{
    if (X<=130. || Model<0 || Model>6) return;
    const auto S=[](double A,double B,double V)
    {
        const double T=std::clamp((V-A)/(B-A),0.,1.);
        return T*T*(3.-2.*T);
    };
    struct Section
    {
        double End,Low,High,Start,Tip; // кромка капота, низ и верх фар, края блока по Y
        double Crown,Rib,Roll;         // выпуклость капота, ребро, скругление угла
        double Sweep,Lift,Slash;       // уход внешнего угла фары назад, вверх, наклон торца
        double Overhang,Chin;          // форма боковой части бампера и подворот снизу
    };
    // Границы взяты по сечениям 1, 2, 5 и 7 моделей panel_* в координатах
    // до правки. Более высокая кромка капота у ДПС сохраняет зазор до фары.
    static constexpr Section Cuts[]={
        {208,58.5,76.5,35,68, .65,.38,1.1,  .45,.24,0,     .9,.90}, // 2104
        {206,58.5,75.5,37,68, .83,.31, .8,  .15,  0,0,     .6,.70}, // 2106
        {200,50.8,61.6,30,61, .42,.56,1.3,  .72,.34,.2,   1.1,1.6}, // 2109
        {207,56.2,65.6,25,62, 1.3,.67,3.8, 3.7,3.1,2.2,   3.1,2.0}, // 2114
        {216,55.9,67.6,29,63, 2.1,.96,4.6, 6.8,7.8,3.8,   4.1,2.3}, // 2170
        {212,58.1,73.6,30,64, 2.5,.77,3.2, 4.6,5.1,5.2,   3.6,2.7}, // 2190
        {216,56.9,68.6,30,64, 2.1,.96,4.6, 6.8,7.8,3.8,   4.1,2.3}  // 2170
    };
    const auto& P=Cuts[Model];
    const bool Classic=Model<=1, Prior=Model==4 || Model==6, Tall=Model==5;
    const double A=std::abs(Y), Sign=Y<0 ? -1. : 1.;
    const double Hood=S(130.,P.End-14.,X)*(1.-S(P.End-21.,P.End+1.,X));
    const double Face=S(165.,P.End-5.,X);
    const double Top=S(P.High-2.,P.High+10.,Z);
    const double Corner=S(39.,84.,A);

    // На классике выштамповка почти параллельна крылу, на переднеприводных
    // она сходится к внутреннему краю оптики. Не меняем опоры петель и арку.
    const double Ridge=Classic ? 51. : Model==2 ? 57. :
        P.Start+9.+16.*(1.-S(130.,P.End-2.,X));
    const double Press=1.-S(0.,10.,std::abs(A-Ridge));
    DZ+=Hood*Top*(P.Crown*(1.-S(8.,69.,A))+P.Rib*Press);
    if (Face==0.) return;

    const double T=S(P.Low-1.,P.High+1.,Z);
    const double Upper=S(P.Low-8.,P.Low+1.,Z);
    const double Edge=S(P.Start+3.,P.Tip+4.,A);
    const double Outer=S(P.Tip-19.,P.Tip+6.,A);
    const double Grille=1.-S(P.Start-7.,P.Start+8.,A);
    // У 2109 оптика начинается почти сразу над номером. Отдельно защищаем
    // его верхнюю кромку, чтобы подъём решётки не выгибал текст и рамку.
    const double Border=S(27.,34.,A);
    const double Lamp=Upper*(1.-S(P.High+2.,P.High+26.,Z))*
        (Border+(1.-Border)*S(49.8,55.,Z));
    const double Wrap=1.-S(P.Tip+3.,85.,A);
    // Продольный профиль непрерывен между фарой и кромкой капота.
    // Четыре круглые фары 2106 остаются круглыми.
    double Back=P.Roll*Corner;
    double Rise=P.Lift*(Prior ? .25*Edge+.75*Outer : .67*Edge+.33*Outer);
    double Width=-.34*P.Roll*S(P.Tip+1.,87.,A);
    if (Classic)
    {
        Back+=P.Sweep*Edge*Upper;
        DZ+=Face*(Lamp*Rise-.54*Top*(1.-.5*Corner));
        // У 2104 светлая секция длиннее янтарной, прямой срез у решётки.
        if (!Model) Width+=Lamp*1.8*S(40.,64.,A)*(1.-S(65.,82.,A));
    }
    else
    {
        const double Throat=S(5.,P.Start-3.,A)*(1.-S(P.Start+1.,P.Tip-5.,A));
        const double Inboard=Throat*(Prior ? 1.6 : Tall ? 1.1 : Model==3 ? .68 : 0.);
        // У 2170 внешний верхний угол вытянут к крылу. У 2190 сильнее
        // выражен трапециевидный раскос по внутренним кромкам блока.
        const double Setback=P.Sweep*(.37+.63*T)*(.6*Edge+.4*Outer);
        Back+=Lamp*(Setback-(Tall ? 1.05 : .53)*Grille);
        Back+=Top*(Tall ? 2.25 : Prior ? 1.85 : Model==3 ? 1.45 : .42);
        // Разносим фары по ширине передней панели. Внешний торец блока
        // должен подходить к закруглению крыла, а не к центру шины.
        const double Span=Prior ? 7.6 : Tall ? 8.9 : Model==3 ? 8.3 : 7.3;
        const double Widen=S(3.7,P.Start+5.,A)*(1.-S(P.Tip-5.,86.,A));
        const double Slash=Tall ? -2.9 : Prior ? 6.1 : Model==3 ? 7.4 : P.Slash;
        const double Spread=Model==2 ? (1.-(1.-S(184.,192.,X))*(1.-S(51.,60.,Z)))*S(48.65,50.8,Z)*(1.-S(63.,83.,Z)) : Lamp;
        Width+=Spread*(Slash*Throat*(T-.5)+Span*Widen);
        Rise*=((Tall ? .78 : .36)+(Tall ? .22 : .64)*T);
        // Световая секция выпуклая в середине и сужается к поворотнику.
        // Силуэт меняется вместе с корпусом, обрамлением и вырезом крыла.
        const double Glass=S(P.Start-4.,P.Start+15.,A)*(1.-S(P.Tip-14.,P.Tip+6.,A));
        const double Aperture=Prior ? 2.10 : Tall ? 1.45 : Model==3 ? 1.05 : .22;
        double Brow=Rise*(.50+.50*Wrap)+(Aperture*Glass-Inboard)*(2.*T-1.);
        // У 2109 высокий прямоугольник. У 2114 капот нависает над
        // узкой щелью впуска, верхний угол фары скруглён к центру.
        if (Model==2) Brow+=3.2*T-.65*Border;
        if (Model==3)
            Brow+=T*(2.35*Edge-2.9*Grille)-.65*(1.-Grille)*(1.-T);
        // У Приоры край у крыла выше середины решётки. У Гранты
        // отдельный высокий блок, а линия хрома лежит ниже кромки капота.
        if (Prior)
            Brow+=T*(4.3*S(34.,52.,A)-8.7*S(54.,70.,A))-.95*Glass;
        if (Tall)
            Brow+=2.15*(2.*T-1.)*Glass-1.9*Grille*T;
        const double Mouth=Tall ? .80 : Prior ? 1.1 : Model==3 ? .70 : .25;
        DZ+=Face*(Lamp*(Brow-Mouth*Grille)-Top*Mouth*(1.-Corner));
    }

    // Оставляем площадку номера и рамку плоскими (|Y| до 26 см).
    // Притапливаем нижнюю кромку, выводим плечо под фарой над боковым воздуховодом.
    const double Side=S(27.,49.,A);
    const double Apron=1.-S(44.,55.,Z);
    const double Lip=1.-S(17.,35.,Z);
    const double Shoulder=S(24.,41.,Z)*(1.-S(41.,55.,Z));
    // Нижний заборник раздаётся кверху у 2170 и сужается у 2114.
    const double Duct=S(32.,42.,A)*(1.-S(43.,55.,A))*(1.-S(33.,42.,Z));
    if (Prior || Tall || Model==3)
    {
        Width+=Duct*((Prior ? 3.7 : Tall ? 2.9 : -1.9)*(S(22.,33.,Z)-.32));
        DZ+=Face*Duct*(Prior ? 2.4 : Tall ? 1.25 : -.9)*S(20.,33.,Z);
    }
    Back+=P.Chin*Lip*(1.-.34*Corner)+P.Overhang*(Apron*Corner-.34*Shoulder*Side);
    DX-=Face*Back;
    DY+=Sign*Face*(Width+.24*P.Overhang*Shoulder*Corner);
    DZ+=Face*Side*P.Chin*(.62*Lip+.25*Shoulder);
}
}
