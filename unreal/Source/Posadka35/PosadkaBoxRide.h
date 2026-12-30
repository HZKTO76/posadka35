// №10. Местная ось S идёт от въезда вдоль боксов, B направлена вправо.
// Метры, кроме просвета и высот заплаток (мм). Общая поверхность для
// геометрии, контакта колёс в UE и проверки порога/подрамника между кадрами.
#pragma once
#include <algorithm>
#include <cmath>


namespace PosadkaBox
{
inline constexpr double EntryX=63.,EntryY=-1467.5,GuideS=21.8,GuideB=3.2;
inline constexpr double Crest(int I) {return I ? 17.:8.;}
inline constexpr double Lane(int I) {return I ? .68:-.68;}
inline double Smooth(double X) { X=std::clamp(X,0.,1.); return X*X*(3.-2.*X); }
inline double Patch(int I,double S,double B)
{
    // Мостки через разрытую канаву. Колёса идут по низкому участку.
    const double X=S-Crest(I),Y=std::abs(B-Lane(I));
    const double Apron=Smooth((1.65-std::abs(X)) / 1.16)*Smooth((2.85-std::abs(B))/.67);
    const double Edge=Smooth((Y-.93)/.48);
    const double Grain=1.8*std::sin(12.*S+3.*B)*std::sin(15.*B-5.*S);
    return Apron*(14.+220.*Edge+Grain);
}

struct Field
{
    // Сантиметры Z мира при шаге 50 см, только под двумя насыпями.
    double Z[2][9][13]{};
    double Level(int I,double S,double B) const
    {
        const double X=std::clamp(4.+2.*(S-Crest(I)),0.,8.);
        const double Y=std::clamp(6.+2.*B,0.,12.);
        const int A=std::min(int(X),7),C=std::min(int(Y),11);
        const auto H=[&](int J){return Z[I][J][C]*(1.-Y+C)+Z[I][J][C+1]*(Y-C);};
        return H(A)*(1.-X+A)+H(A+1)*(X-A);
    }
};

struct Pose
{
    double S=0.,B=0.,Ahead=1.,Side=0.,Kmh=0.;
    double Under=170.,Pitch=0.,Roll=0.; // абсолютная отметка днища и её производные, мм/м
    bool Valid() const
    {
        return std::isfinite(S+B+Ahead+Side+Kmh+Under+Pitch+Roll) &&
               std::abs(Ahead*Ahead+Side*Side-1.)<.03 && Kmh>=0.;
    }
    bool Aligned() const {return std::abs(S)<=2. && std::abs(B)<=1.6 && Ahead>=.94;}
    double StartDistance() const {return std::hypot(S,B);}
    double Gap(double X,double Y,const Field& Land={}) const
    {
        const double U=S+Ahead*X-Side*Y,V=B+Side*X+Ahead*Y;
        const int I=U>12.5;
        if (std::abs(U-Crest(I))>=1.65) return 1000.;
        return Under+X*Pitch+Y*Roll-10.*Land.Level(I,U,V)-Patch(I,U,V);
    }
};

enum class Signal {Easy,Left,Right,Brake,Clear,Stuck};
enum class Phase {Approach,Drive,Miss,Scrape,Finish};
struct Run
{
    Phase Now=Phase::Approach;
    Field Land;
    Pose Here;
    int Passed=0;
    double Lowest=1000.,ContactB=0.;
    bool Ready=false;
    bool Running() const {return Now!=Phase::Approach;}
    // Время увидеть жест и заложить поворот до подхода переднего свеса.
    double Target() const {return Here.S>=19.5 ? 0.:Lane(Here.S>=8.7 ? 1:0);}
    Signal Tell() const
    {
        if (Now==Phase::Scrape) return Signal::Stuck;
        if (Now==Phase::Miss) return Signal::Brake;
        if (Now==Phase::Finish) return Here.Kmh>=1. ? Signal::Brake:Signal::Clear;
        if (Here.Kmh>8. || Here.Ahead<.75) return Signal::Brake;
        // Смотрим на метр вперёд, иначе на выравнивании водитель перекрутит руль.
        const double Error=Here.B+1.15*Here.Side-Target();
        return Error>.19 ? Signal::Left:Error<-.19 ? Signal::Right:Signal::Easy;
    }
    void Start()
    {
        Now=Phase::Drive;
        Passed=0;
        Lowest=1000.;
    }
    void Sample(const Pose& P)
    {
        if (Now!=Phase::Drive) return;
        if (std::abs(P.B)>1.8 || P.S< -3. || P.S>30. || P.Ahead<.74)
        {
            Now=Phase::Miss;
            return;
        }
        // Допускаем откат. Повторный въезд обязательно пройти полностью.
        if (Passed && P.S<Crest(Passed-1)-1.65) --Passed;
        for (double X:{1.86,1.24,.58,0.,-.68,-1.23,-1.82})
        for (double Y:{-.69,0.,.69})
        {
            if (std::abs(P.S+X-12.5)>9.) continue;
            const double Gap=P.Gap(X,Y,Land);
            Lowest=std::min(Lowest,Gap);
            if (Gap<=0.) { ContactB=Y; Now=Phase::Scrape; return; }
        }
        if (Passed<2 && std::abs(P.S-Crest(Passed))<=1.65 && P.Kmh>12.)
            Now=Phase::Miss;
        else if (Passed<2 && P.S>=Crest(Passed)+3.65) ++Passed;
        if (Passed==2 && P.S>=23. && std::abs(P.B)<=1.7) Now=Phase::Finish;
    }
    void Move(Pose P,double Dt)
    {
        const auto Old=Here;
        Here=P;
        if (!Running()) return;
        if (!P.Valid() || !Old.Valid() || !(Dt>0.) || !std::isfinite(Dt))
        {
            Now=Phase::Miss;
            return;
        }
        // Запрещаем зачёт после respawn, скачка позиции или объезда снаружи.
        const double D=std::hypot(P.S-Old.S,P.B-Old.B);
        if (D>std::min(3.,.18+std::max(P.Kmh,Old.Kmh)*Dt/3.6*1.5))
        {
            Now=Phase::Miss;
            return;
        }
        if (Now==Phase::Finish && (P.S<23. || P.S>30. || std::abs(P.B)>1.7 || P.Ahead<.74))
            Now=Phase::Drive;
        const int N=std::max(1,int(std::ceil(D/.04)));
        for (int I=1;I<=N && Now==Phase::Drive;++I)
        {
            const auto Mix=[&](double A,double B){return A+(B-A)*I/N;};
            Sample({Mix(Old.S,P.S),Mix(Old.B,P.B),Mix(Old.Ahead,P.Ahead),Mix(Old.Side,P.Side),
                    Mix(Old.Kmh,P.Kmh),Mix(Old.Under,P.Under),Mix(Old.Pitch,P.Pitch),Mix(Old.Roll,P.Roll)});
        }
    }
    bool ParkedAtEnd() const
    {
        return Now==Phase::Finish && Here.S>=23. && Here.S<=30. &&
               std::abs(Here.B)<=1.7 && Here.Ahead>.74 && Here.Kmh<1.;
    }
};
}
