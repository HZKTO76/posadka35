#include "DelightsReview.h"
#include "StarletCast.h"
#include "../Source/Posadka35/PosadkaDelightsRoom.h"
#include "../Source/Posadka35/PosadkaDelightsProps.h"
#include "../Source/Posadka35/PosadkaDelightsDesk.h"

int main(int argc,char** argv)
{
    using namespace DelightsReview;
    using namespace StarletReview;
    if (argc==4)
    {
        const auto Store=[&](const char* Name,const auto& M)
        {
            for (const auto& V:M.Vertices)
            {
                for (float P:V.Position) assert(std::isfinite(P));
                assert(std::abs(std::hypot(V.Normal[0],V.Normal[1],V.Normal[2])-1.)<1.e-5);
            }
            for (auto I:M.Indices) assert(I<M.Vertices.size());
            assert(!M.Indices.empty() && M.Indices.size()%3==0);
            std::printf("%s,%zu,%zu\n",Name,M.Vertices.size(),M.Indices.size()/3);
            if (*argv[3]) Prop(M,fs::path(argv[3])/(std::string(Name)+".p35"));
        };
        std::puts("part,vertices,triangles");
        Store("hall",PosadkaDelights::Set::Room());
        Store("desk",PosadkaDelights::Set::Desk());
        Store("packet",PosadkaDelights::Set::Packet());
        Store("lera",PosadkaDelights::Set::Lera());
        Store("left",PosadkaDelights::Set::Fan(false));
        Store("right",PosadkaDelights::Set::Fan(true));
        return 0;
    }
    if (argc!=3 && argc!=6) return 2;
    Cast Actors(argv[1],argv[2]);
    if (argc==6)
    {
        const int Mix=std::atoi(argv[4]);
        if (Mix<1 || Mix>3) return 2;
        const auto N=At(Mix,int(std::lround(std::atof(argv[5])*120.)));
        Actors.Place(N,true,argv[3]);
        Frame(N);
        return 0;
    }
    std::puts("mix,time_s,phase,cut,hits,utug_jaw,utug_glance,envelope_x_cm,envelope_y_cm,dress_yaw_deg,fan_pitch_deg");
    int Poses=0;
    for (int Mix:{1,2,3})
    {
        std::array<S::Night,Ticks/4> Base{};
        for (int Rate:{30,60,120})
        {
            auto N=Start(Mix);
            for (int I=0;I<Ticks;I+=120/Rate)
            {
                const auto B=S::Face(N,true);
                assert(N.Lobby() && S::Partner(N).X==0.f);
                Actors.Place(N,true,{});
                ++Poses;
                const auto C=S::Camera(N);
                const auto G=PosadkaDelights::Hand(N.Show);
                const auto Body=S::Position(N,PosadkaDelights::Dress);
                const auto Arm=S::Position(N,PosadkaDelights::Left);
                assert(Body.P.Z==60. && Arm.P.Z==201.);
                assert(std::abs(std::hypot(Body.P.X-Arm.P.X,Body.P.Y-Arm.P.Y)-16.)<.00001);
                if (I%4==0)
                {
                    auto& P=Base[I/4];
                    if (Rate==30) P=N;
                    assert(P.Show.Now==N.Show.Now && P.Show.Hits==N.Show.Hits &&
                        S::Face(P,true)==B && S::Camera(P).Cut==C.Cut &&
                        S::Position(P,PosadkaDelights::Left).Pitch==Arm.Pitch);
                }
                if (I%30==0 && Rate==30)
                    std::printf("%d,%.2f,%d,%d,%u,%.4f,%.4f,%.3f,%.3f,%.3f,%.3f\n",
                        Mix,I/120.,int(N.Show.Now),C.Cut,N.Show.Hits,B.Jaw,B.Glance,G.X,G.Y,Body.Yaw,Arm.Pitch);
                Next(N,I,Rate,Mix);
            }
            assert(N.Show.Review() && N.Show.Choice==Mix && N.Show.Hits==63 && N.Show.Ticket()==(Mix!=2));
        }
    }
    std::fprintf(stderr,"DelightsCast: %d poses, 3 mixes, three endings\n",Poses);
}
