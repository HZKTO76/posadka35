// Из unreal, C++20 -ISource/Posadka35. Оси улиц © OpenStreetMap contributors, ODbL 1.0.
#include "PosadkaNorthLanes.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <stdexcept>
using namespace PosadkaNorthLanes;
using namespace PosadkaTraffic;
namespace
{
void Check(bool Ok,const char* What) { if(!Ok) throw std::runtime_error(What); }
double Dist(Point P,Point Q) { return std::hypot(P.X-Q.X,P.Y-Q.Y); }
double Hump(const Route& R,int I,double Before)
{
    const XY X{-1510.4127547897526,-1139.2670496095627};
    double Best=1.e5,S=0.;
    for(double U=I==6 ? 0. : Before;U<=(I==6 ? R.Length-Before : R.Length);U+=.01)
    {
        const double D=(Position(R.At(U))-X).Size();
        if(D<Best) { S=U; Best=D; }
    }
    Check(std::abs(Best-1.30)<.001,"Hump on lane");
    for(double Delta:{-2.,0.,2.}) Check(std::abs(R.At(S+Delta).Limit-4.5)<1.e-7,"Hump cap");
    return S;
}
void RouteCheck(const Flow& F,const Flow& Old,int I,std::ostream& Trace)
{
    const auto& R=F.Roads[I];
    const auto& Base=Old.Roads[I];
    const double Extra=R.Length-Base.Length;
    const double Shift=I==6 ? Extra : 0.;
    const auto Skip=I==6 ? R.Path.size()-Base.Path.size() : 0;
    Check(Extra>280. && Extra<295. && R.Lights.size()==Base.Lights.size(),"length or lights");
    double Error=0.;
    for(std::size_t K=0;K<Base.Path.size();++K)
    {
        const auto A=Base.Path[K],B=R.Path[K+Skip];
        Check(!Dist(A,B) && A.Limit==B.Limit && std::abs(B.S-A.S-Shift)<1.e-8,"old point");
    }
    for(std::size_t K=0;K<Base.Lights.size();++K)
    {
        const auto A=Base.Lights[K],B=R.Lights[K];
        Check(A.Id==B.Id && A.Axis==B.Axis && std::abs(B.Gap-A.Gap-Shift)<1.e-8,"old light");
        Error=std::max(Error,Dist(R.At(B.Gap),Base.At(A.Gap)));
    }
    for(std::size_t K=1;K<R.Path.size();++K)
    {
        const auto A=R.Path[K-1],B=R.Path[K];
        Check(B.S>A.S+.001 && std::abs(B.S-A.S-Dist(A,B))<1.e-8,"bad stitch");
    }
    const double Origin=I==6 ? 0. : Base.Length;
    const double Angle=std::abs(std::remainder(R.Bearing(Origin+Shift)-Base.Bearing(Origin),6.283185307179586));
    Check(Angle<1.e-9 && Error<1.e-8,"old bearing");
    const double Bump=Hump(R,I,Base.Length);
    std::cerr<<"Lane "<<I<<" +"<<Extra<<" m, +"<<R.Path.size()-Base.Path.size()<<" pts, "<<R.Lights.size()
        <<" lights, max light error "<<Error<<" m; join "<<Angle<<" rad, hump S="<<Bump<<" m\n";
    {
        const double Start=I==6 ? 0. : Base.Length-3.;
        const double End=I==6 ? Extra+3. : R.Length;
        const int N=int(std::ceil((End-Start)/.2));
        double S=Start;
        for(;;)
        {
            const auto P=R.Sample(S,2);
            Trace<<I<<','<<S<<','<<P.X<<','<<P.Y<<','<<P.Heading<<','<<R.At(S).Limit<<'\n';
            if(S>=End-1.e-7) break;
            S=std::min(End,S+(I==7 && std::abs(End-S-60.4)<12. ? .025 : (End-Start)/N));
        }
    }
}
void Run(Flow F,int Hz,int Wet,double Old6,double Old7,std::ostream& Motion)
{
    F.Sites.clear();
    const double Start[]={6.,Old7-3.};
    const double Finish[]={F.Roads[6].Length-Old6+3.,F.Roads[7].Length-6.};
    const double Humps[]={Hump(F.Roads[6],6,Old6),Hump(F.Roads[7],7,Old7)};
    double MaxHump[2]={},MaxSpeed[2]={},Cross[2]={},Brake[2]={};
    for(int I=0;I<2;++I)
    {
        auto& A=F.Slots[I];
        A.Path=6+I;
        A.S=Start[I];
        A.Car=F.Roads[A.Path].Sample(A.S,2);
        A.Car.Speed=7.;
    }
    const Occupant Player{-1540.,-1195.,0.,0.,0.};
    int Touching=0;
    int K=0;
    for(;K<90*Hz;++K)
    {
        const auto Prev=F.Slots;
        const auto Old=F.Seconds;
        F.Advance(1./Hz,Player,nullptr,Wet);
        const double Dt=F.Seconds-Old;
        if(!Dt) continue;
        for(int I=0;I<2;++I)
        {
            const auto& A=F.Slots[I];
            const auto P=A.Car;
            Check(A.Active(),"removed");
            if(A.S>Finish[I]+.1) continue;
            if(Hz==60 && K%6==0)
                Motion<<Wet<<','<<6+I<<','<<F.Seconds<<','<<A.S<<','<<P.X<<','<<P.Y<<','<<P.Speed<<'\n';
            MaxSpeed[I]=std::max(MaxSpeed[I],P.Speed);
            if(std::abs(A.S-Humps[I])<1.) MaxHump[I]=std::max(MaxHump[I],P.Speed);
            Brake[I]=std::max(Brake[I],(Prev[I].Car.Speed-P.Speed)/Dt);
            Cross[I]=std::max(Cross[I],std::abs(std::remainder(P.Heading-Prev[I].Car.Heading,6.283185307179586))*P.Speed/Dt);
        }
        Touching+=Touch(F.Slots[0].Car,Body(F.Slots[1].Car));
        if(F.Slots[0].S>=Finish[0] && F.Slots[1].S>=Finish[1]-.001) break;
    }
    for(int I=0;I<2;++I)
        std::cout<<Hz<<','<<Wet<<','<<6+I<<','<<(K+1)/double(Hz)<<','<<MaxSpeed[I]<<','<<MaxHump[I]<<','<<Cross[I]
                 <<','<<Brake[I]<<','<<Touching<<','<<F.Slots[I].S-Finish[I]<<'\n';
    Check(Touching==0 && K<90*Hz && MaxHump[0]>0. && MaxHump[1]>0. && MaxHump[0]<=4.501 && MaxHump[1]<=4.501,"run");
}
}
int main(int Argc,char** Argv)
{
    Check(Argc==4,"args");
    std::ifstream File(Argv[1],std::ios::binary);
    const std::vector<std::uint8_t> Buf{std::istreambuf_iterator<char>(File),{}};
    Flow F;
    Check(F.Load(Buf.data(),Buf.size()),"load");
    const auto Old=F;
    F.Slots[0].Path=7;
    Check(!Extend(F),"active");
    F=Old; F.Roads[7].Path.back().X+=.05;
    Check(!Extend(F) && F.Roads[6].Length==Old.Roads[6].Length,"mismatch");
    F=Old; Check(Extend(F) && !Extend(F),"repeat");
    std::size_t Added=0;
    for(int I:{6,7}) Added+=(F.Roads[I].Path.capacity()-Old.Roads[I].Path.capacity())*sizeof(Point);
    std::cerr<<"Path capacity delta "<<Added<<" bytes, site payload "<<7*sizeof(Flow::Site)
             <<" bytes, narrow profiles "<<F.Roads.size()*sizeof(Route::NarrowSection)<<" bytes\n";
    std::ofstream Trace;
    Trace.open(Argv[2]);
    Trace<<std::setprecision(12)<<"lane,s,x,y,heading,limit\n";
    std::ofstream Motion(Argv[3]);
    Motion<<std::setprecision(12)<<"wet,lane,time,s,x,y,speed\n";
    std::cerr<<std::setprecision(10);
    for(int I:{6,7}) RouteCheck(F,Old,I,Trace);
    Check(F.Sites.size()==Old.Sites.size()+7,"site count");
    const auto End=(Position(F.Roads[6].Path.front())+Position(F.Roads[7].Path.back()))*.5;
    Check((End-Line229.back()).Size()<1.e-8,"end midpoint");
    int Rebases=0;
    double Error=0.;
    for(std::size_t J=0;J<Old.Sites.size();++J)
    {
        const auto A=Old.Sites[J],B=F.Sites[J];
        Check(A.Path==B.Path && A.X==B.X && A.Y==B.Y && (A.Path==6 || A.S==B.S),"site");
        Rebases+=A.S!=B.S;
        const auto P=F.Roads[B.Path].At(B.S);
        Error=std::max(Error,std::hypot(P.X-B.X,P.Y-B.Y));
    }
    Check(Error<1.e-8 && Rebases==566,"site shift");
    for(std::size_t K=Old.Sites.size();K<F.Sites.size();++K)
    {
        const auto& Site=F.Sites[K];
        const auto& R=F.Roads[Site.Path];
        const auto P=R.At(Site.S);
        Check((Site.Path==6 || Site.Path==7) && std::hypot(P.X-Site.X,P.Y-Site.Y)<1.e-8 &&
            !R.Near(Site.S).Id && P.Limit>7.5 && (Site.S>=55. || (Site.Path==6 && Site.S==17.)) && R.Length-Site.S>=55., "extension site");
    }
    std::cerr<<"Sites "<<Rebases<<" / "<<Old.Sites.size()<<", max "<<Error<<" m, endpoint ("<<End.X<<", "<<End.Y<<")\n";
    std::cout<<std::setprecision(9)<<"hz,wet,path,finish_s,peak_mps,hump_mps,max_lat_mps2,brake_mps2,contacts,extra_m\n";
    for(int Hz:{30,60,120}) for(int Wet:{0,1}) Run(F,Hz,Wet,Old.Roads[6].Length,Old.Roads[7].Length,Motion);
    Check(Trace.good() && Motion.good(),"write");
}
