#include "DawnReview.h"
#include "StarletCast.h"

int main(int argc,char** argv)
{
    using namespace DawnReview;
    using namespace StarletReview;
    if (argc!=3 && argc!=6) return 2;
    Cast Actors(argv[1],argv[2]);
    if (argc==6)
    {
        const int Route=std::atoi(argv[4]);
        if (Route<1 || Route>4) return 2;
        const auto N=At(Route,int(std::lround(std::atof(argv[5])*120.)));
        Actors.Place(N,false,argv[3]);
        Actors.Place(N,true,argv[3]);
        Frame(N);
        return 0;
    }
    std::puts("route,outcome,hz,time,phase,cut,notes,tsarev_jaw,utug_jaw,tsarev_squint,utug_pitch");
    int Poses=0;
    for (int Route:{1,2,3,4}) for (int Outcome:{0,1,2})
    {
        std::array<S::Night,Ticks/4> Base{};
        for (int Rate:{30,60,120})
        {
            auto N=Start(Route);
            unsigned Seen=0;
            for (int I=0;I<Ticks;I+=120/Rate)
            {
                const auto A=S::Face(N,false),B=S::Face(N,true);
                assert(!(A.Jaw>.001f && B.Jaw>.001f));
                Actors.Place(N,false,{});Actors.Place(N,true,{});
                Poses+=2;
                const auto C=S::Camera(N);
                Seen|=1u<<(C.Cut-20);
                if (I%4==0)
                {
                    auto& P=Base[I/4];
                    if (Rate==30) P=N;
                    assert(P.Trip.Now==N.Trip.Now && P.Trip.Notes==N.Trip.Notes &&
                        S::Face(P,false)==A && S::Face(P,true)==B && S::Camera(P).Cut==C.Cut);
                }
                if (I%30==0 && Rate==30)
                    std::printf("%d,%d,%d,%.2f,%d,%d,%d,%.4f,%.4f,%.4f,%.4f\n",
                        Route,Outcome,Rate,I/120.,int(N.Trip.Now),C.Cut,N.Trip.Notes,A.Jaw,B.Jaw,A.Squint,B.Pitch);
                Next(N,I,Rate,Outcome);
            }
            assert(N.Trip.Ready() && N.Trip.Duet()==(Outcome==0) && N.Trip.Silent==(Outcome==2));
            assert(Seen==(Outcome==2 ? 0xf7fu:Outcome==0 ? 0x1fffu:0xfffu));
        }
    }
    std::fprintf(stderr,"DawnCast: %d poses, 4 routes, 3 replies, two actors\n",Poses);
}
