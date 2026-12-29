// Пересечение ограниченной по высоте грани с боковиной. Метры, оси
// ступицы до вращения покрышки. Обод и внешнее плечо ограничивают кольцо XZ.
#pragma once
#include "PosadkaBodyField.h"

namespace PosadkaDamage
{
struct StrikeAxes
{
    Point Across{},Rise{0.,0.,1.};

    // Для заданного вручную контакта берём горизонтальную касательную.
    void DefaultTangent(Point Normal)
    {
        if (Across.Dot(Across)!=0.) return;
        const double L=std::hypot(Normal.X,Normal.Y);
        if (L>0.) Across={-Normal.Y/L,Normal.X/L,0.};
    }
};

// Нормаль опоры направлена к центру колеса. Расстояние от плоскости
// до ступицы в метрах. Нулевая нормаль означает отсутствие замера.
struct StrikeSupport
{
    Point Up{};
    double Height=0.;
    bool Known() const
    {
        return Height>0. && std::isfinite(Height) && std::abs(Up.Dot(Up)-1.)<.001;
    }
    double Clearance(Point P) const { return Height+Up.Dot(P); }
};

namespace SidewallBand
{
struct Contact
{
    double Overlap=0.,Angle=0.;
};

inline Contact Intersect(Point Centre,StrikeAxes Axes,double Span,double HalfHeight,
                         double Side,double HalfWidth,double Rim,double Radius,StrikeSupport Floor={})
{
    // Не выпрямляем грань при вывороте, крене или развале. После отсечения
    // по вылету колеса и опоре остаётся выпуклая грань с 3–7 вершинами.
    const Point A=Axes.Across*Span,B=Axes.Rise*HalfHeight;
    const double Det=A.X*B.Z-A.Z*B.X;
    if (!(Span>0. && HalfHeight>0. && HalfWidth>0. && Rim>0. && Radius>Rim &&
          std::isfinite(Det) && std::abs(Det)>1.e-12 && std::isfinite(Centre.Dot(Centre)+A.Dot(A)+B.Dot(B))))
        return {};
    constexpr double Back=-.025;
    const double Front=HalfWidth+.105;
    Point Face[6]{Centre-A-B,Centre+A-B,Centre+A+B,Centre-A+B},Tmp[7]{};
    const auto Clip=[](const Point* In,int Count,Point* Out,const auto& Outside)
    {
        int N=0;
        if (!Count) return N;
        Point Last=In[Count-1];
        for (int I=0;I<Count;++I)
        {
            const Point P=In[I];
            const double D=Outside(P),E=Outside(Last);
            if ((D>0.)!=(E>0.)) Out[N++]=Last+(P-Last)*(E/(E-D));
            if (D<=0.) Out[N++]=P;
            Last=P;
        }
        return N;
    };
    const int First=Clip(Face,4,Tmp,[&](Point P){return Back-Side*P.Y;});
    const int Both=Clip(Tmp,First,Face,[&](Point P){return Side*P.Y-Front;});
    if (Both<3) return {};
    // При осадке под нагрузкой уходит нижний сегмент. Верх и бока
    // сохраняют полный радиус. Угол разрыва ищем только над опорой.
    const bool Supported=Floor.Known();
    const Point* V=Supported ? Tmp : Face;
    const int Count=Supported ? Clip(Face,Both,Tmp,[&](Point P){return -Floor.Clearance(P);}) : Both;
    if (Count<3) return {};
    const auto Contains=[&](double X,double Z)
    {
        const double U=((X-Centre.X)*B.Z-(Z-Centre.Z)*B.X)/Det;
        const double W=(A.X*(Z-Centre.Z)-A.Z*(X-Centre.X))/Det;
        const double Y=Centre.Y+U*A.Y+W*B.Y;
        return std::abs(U)<=1. && std::abs(W)<=1. && Side*Y>=Back && Side*Y<=Front &&
            (!Supported || Floor.Clearance({X,Y,Z})>=0.);
    };
    // Минимум радиуса может лежать внутри грани либо посередине ребра.
    // Максимум всегда на одной из вершин. По одной угловой точке нельзя
    // судить о попадании ни в резину, ни в металл.
    const auto Dot=[](Point P,Point Q){return P.X*Q.X+P.Z*Q.Z;};
    double Near2=Contains(0.,0.) ? 0. : Dot(V[0],V[0]),Far2=0.,Area=0.;
    for (int I=0;I<Count;++I)
    {
        const Point P=V[I],D=V[(I+1)%Count]-P;
        Area+=P.X*D.Z-P.Z*D.X;
        Far2=std::max(Far2,Dot(P,P));
        if (Dot(D,D)<=0.) continue;
        const Point Q=P+D*std::clamp(-Dot(P,D)/Dot(D,D),0.,1.);
        Near2=std::min(Near2,Dot(Q,Q));
    }
    if (std::abs(Area)<1.e-12 || Near2>=Radius*Radius || Far2<=Rim*Rim) return {};
    const double Low=std::sqrt(Near2),High=std::sqrt(Far2);
    const auto OnRing=[&](double R,const auto& Visit)
    {
        for (int I=0;I<Count;++I)
        {
            const Point P=V[I],D=V[(I+1)%Count]-P;
            const double Len2=Dot(D,D);
            if (Len2<=0.) continue;
            const double T=-Dot(P,D)/Len2;
            const Point Foot=P+D*T;
            const double Gap=R*R-Dot(Foot,Foot);
            if (Gap<0.) continue;
            const double Offset=std::sqrt(Gap/Len2);
            for (double U:{T-Offset,T+Offset})
                if (U>=0. && U<=1.) Visit(P+D*U);
        }
    };
    // У наклонной поперечины дальний конец может быть высоко над
    // дорогой, но далеко за колесом. Ищем максимум высоты только на
    // резине — в углах, на пересечениях с окружностями и на дуге.
    double Exposure=Supported ? 0. : .010;
    if (Supported)
    {
        const auto Sample=[&](Point P){Exposure=std::max(Exposure,Floor.Clearance(P));};
        for (int I=0;I<Count && Exposure<.010;++I)
            if (Dot(V[I],V[I])>=Rim*Rim && Dot(V[I],V[I])<=Radius*Radius) Sample(V[I]);
        if (Exposure<.010) OnRing(Radius,Sample);
        if (Exposure<.010) OnRing(Rim,Sample);
        if (Exposure<.010)
        {
            // Градиент высоты на грани в координатах XZ.
            const double Dx=(A.Y*B.Z-B.Y*A.Z)/Det,Dz=(B.Y*A.X-A.Y*B.X)/Det;
            const double X=Floor.Up.X+Floor.Up.Y*Dx,Z=Floor.Up.Z+Floor.Up.Y*Dz;
            const double Length=std::hypot(X,Z);
            if (Length>0.)
            {
                const double Px=Radius*X/Length,Pz=Radius*Z/Length;
                if (Contains(Px,Pz))
                    Sample({Px,Centre.Y+Dx*(Px-Centre.X)+Dz*(Pz-Centre.Z),Pz});
            }
        }
    }
    // Те же длины нарастания нагрузки, что у удара по горизонтальной хорде.
    // У опоры в первые 10 мм растут и высота захвата, и ширина
    // контакта округлого плеча (приближённо как корень из высоты).
    const double Fraction=std::min(Exposure/.010,1.);
    const double Limit=Fraction<1. ? Fraction*std::sqrt(Fraction) : 1.;
    const double Load=std::clamp(std::min((Radius-Low)/.075,(High-Rim)/.010),0.,Limit);
    const double Distance=std::hypot(Centre.X,Centre.Z);
    if (Distance>Rim && Distance<Radius && Contains(Centre.X,Centre.Z))
        return {Load,std::atan2(Centre.Z,Centre.X)};

    // Для контакта краем выбираем один участок резины в середине
    // перекрытого радиального диапазона. Если луч к центру грани вне
    // пятна, берём ближайшее по углу пересечение окружности с ребром.
    const double R=.5*(std::max(Rim,Low)+std::min(Radius,High));
    const Point Aim=Distance>1.e-12 ? Point{Centre.X/Distance,0.,Centre.Z/Distance} : Point{1.,0.,0.};
    if (Contains(Aim.X*R,Aim.Z*R)) return {Load,std::atan2(Aim.Z,Aim.X)};
    double Best=-2.*R;
    Point Site{};
    OnRing(R,[&](Point Q)
    {
        const double Score=Dot(Q,Aim);
        if (Score>Best) { Best=Score; Site=Q; }
    });
    return Best>=-R-1.e-12 ? Contact{Load,std::atan2(Site.Z,Site.X)} : Contact{};
}
}
}
