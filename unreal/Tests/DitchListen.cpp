// №5 «Минус один». Вход — готовый стереодубль из Tests/DitchSound.cpp.
// c++ -std=c++20 -O2 -Wall -Wextra -Wshadow -Werror -pedantic -UNDEBUG Tests/DitchListen.cpp -o /tmp/DitchListen
// /tmp/DitchListen beacon.raw approach.raw > listen.csv    (PCM16 LE, 48 кГц, LR)
// Проба вне UE. Метры в осях UE. Координаты из Tests/DitchRoute.py.
// © Участники OpenStreetMap, ODbL 1.0.
#include "../Source/Posadka35/PosadkaDitch.h"
#include <cassert>
#include <cstdio>
#include <fstream>

namespace
{
using PosadkaDitch::Listener;
using PosadkaDitch::NearClub;
using PosadkaDitch::Radio;
using PosadkaDitch::Site;
using Pcm=std::vector<int16_t>;
constexpr int Ms=48,Span=2*Radio::Block;
static_assert(Radio::Block==10*Ms);
constexpr double Pi=3.141592653589793;
struct Point { double X,Y; };

Point DriverDoor(bool Main)
{
    // Левый выход из Читырки, PosadkaWalk::FindExit. Обе остановки
    // параллельны кромке дороги у ДК. Начинаем слушать уже снаружи.
    constexpr double Yaw=-1.550043;
    const double X=Main ? 48.799250:49.939046;
    const double Y=Main ? -690.916062:-745.829760;
    return {X+.08*std::cos(Yaw)+1.51*std::sin(Yaw),
            Y+.08*std::sin(Yaw)-1.51*std::cos(Yaw)};
}

double Rms(const Pcm& A,int Start,int End,int Channel)
{
    double Energy=0.;
    for (int I=2*Start*Ms+Channel;I<2*End*Ms;I+=2)
        Energy+=double(A[I])*A[I];
    return std::sqrt(Energy/((End-Start)*Ms));
}

void Check(Site S,Radio& Player)
{
    Listener Ear;
    Ear.Locate(S,S.DoorX(),S.DoorY(),S.Yaw);
    assert(!Ear.AtDoor() && Ear.Gain()==0.);
    Ear.Ready=true;
    assert(!Ear.AtDoor() && Ear.Gain()>.95);
    Ear.Standing=true;
    assert(Ear.AtDoor());
    for (double M:{.799,.801})
    {
        Ear.Locate(S,S.DoorX()+M,S.DoorY(),0.);
        assert(Ear.AtDoor()==(M<.8));
    }

    // Отъезд с поворотом вокруг источника. Усиление монотонно падает
    // до нуля в 125 м, финальный блок гасит остаток звука.
    double Previous=2.;
    Pcm Scratch(Span);
    for (int I=0;I<=130;++I)
    {
        Ear.Locate(S,S.X+I,S.Y,-Pi*.5);
        assert(Ear.Gain()<=Previous && (Ear.Gain()>0.)==(I<125));
        Previous=Ear.Gain();
        Player.Mix(Ear,Scratch.data());
        if (I>125) assert(std::all_of(Scratch.begin(),Scratch.end(),[](int16_t X){return X==0;}));
    }
    for (int I=0;I<2;++I)
    {
        const double Yaw=(I ? 1.:-1.)*Pi*.5;
        Ear.Locate(S,S.X+5.,S.Y,Yaw);
        assert(std::abs(Ear.Pan-(I ? 1.:-1.))<1.e-9);
        const double OldL=Player.L,OldR=Player.R;
        const auto First=Player.Index;
        Player.Mix(Ear,Scratch.data());
        // Мгновенный поворот камеры. Проверяем именно интерполяцию
        // от предыдущего блока и фазу первичной дорожки на каждом сэмпле.
        for (int J=0;J<Radio::Block;++J)
        {
            const double U=double(J+1)/Radio::Block;
            const auto K=First+2*J;
            const double Mid=.5*(Player.Samples[K]+Player.Samples[K+1]);
            assert(std::abs(Scratch[2*J]-Mid*std::lerp(OldL,Player.L,U))<1.01);
            assert(std::abs(Scratch[2*J+1]-Mid*std::lerp(OldR,Player.R,U))<1.01);
        }
    }
    Player.Index=Player.Samples.size()-Span;
    Player.Mix(Ear,Scratch.data());
    assert(Player.Index==Player.Samples.size());
    Player.Mix(Ear,Scratch.data());
    assert(Player.Index==Span);
    Player.L=Player.R=0.;
    Player.Index=0;
}

double Ramp(int T,int Start,int Finish)
{
    const double U=std::clamp(double(T-Start)/(Finish-Start),0.,1.);
    return U*U*(3.-2.*U);
}

void Approach(Radio& Player,Pcm& Out)
{
    const Site S=NearClub(true);
    const auto From=DriverDoor(true);
    const double DX=S.DoorX()-From.X,DY=S.DoorY()-From.Y;
    // Конец шага за полметра от ручки, а не внутри коллизии автомобиля.
    const double Fraction=1.-.55/std::hypot(DX,DY);
    Listener Ear;
    Ear.Standing=true;
    std::puts("ms,x_m,y_m,yaw_rad,source_m,door_m,at_door,gain,pan,left_rms,right_rms,cue");
    for (int T=0;T<8000;T+=10)
    {
        const double Walk=Fraction*(.19*Ramp(T,0,1840)+.81*Ramp(T,4010,7130));
        const double X=From.X+Walk*DX,Y=From.Y+Walk*DY;
        const double Aim=std::atan2(S.Y-Y,S.X-X);
        // От дороги разворачиваемся в сторону леса. Источник переходит
        // из левого уха в правое. Перед дверью смотрим на машину.
        const double Yaw=Aim+Pi*(.5-Ramp(T,2540,3970)+.5*Ramp(T,6520,7650));
        Ear.Ready=true;
        Ear.Locate(S,X,Y,Yaw);
        if (T<2540) assert(Ear.Pan<-.999);
        if (T>=3970 && T<6520) assert(Ear.Pan>.999);
        if (T>=7650) assert(std::abs(Ear.Pan)<1.e-8 && Ear.AtDoor());
        if (T==7990) Ear.Ready=false;
        Player.Mix(Ear,Out.data()+2*T*Ms);
        const int Age=T%4000;
        const char* Cue=Age>=2120 && Age<2300 ? "drop":Age>=2300 && Age<2380 ? "bass":"";
        std::printf("%d,%.4f,%.4f,%.5f,%.4f,%.4f,%d,%.5f,%.5f,%.2f,%.2f,%s\n",
            T,X,Y,Yaw,Ear.M,Ear.Door,int(Ear.AtDoor()),Ear.Gain(),Ear.Pan,
            Rms(Out,T,T+10,0),Rms(Out,T,T+10,1),Cue);
    }
    assert(Player.Index==Out.size() && Out.back()==0 && Out[Out.size()-2]==0);
    for (int At:{2300,6300})
    {
        const int Near=At==2300 ? 0:1;
        const double Pulse=Rms(Out,At,At+80,Near);
        assert(Pulse>4.*Rms(Out,At-110,At-20,Near));
        assert(Pulse>3.*Rms(Out,At,At+80,1-Near));
    }
    assert(Rms(Out,7700,7950,0)==Rms(Out,7700,7950,1));
    for (auto V:Out) assert(std::abs(int(V))<32000);
}
}

int main(int argc,char** argv)
{
    if (argc!=3) return 2;
    Radio Player;
    Player.Samples.resize(2*8000*Ms);
    const auto Bytes=std::streamsize(Player.Samples.size()*sizeof(int16_t));
    std::ifstream Source(argv[1],std::ios::binary);
    if (!Source.read(reinterpret_cast<char*>(Player.Samples.data()),Bytes) ||
        Source.peek()!=std::char_traits<char>::eof()) return 1;
    Check(NearClub(false),Player);
    Check(NearClub(true),Player);
    Pcm Out(Player.Samples.size());
    Approach(Player,Out);
    std::ofstream File(argv[2],std::ios::binary);
    File.write(reinterpret_cast<const char*>(Out.data()),Bytes);
    File.close();
    return File ? 0:1;
}
