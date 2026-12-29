// Снимок обоих жёстких узлов в координатах UE, м. Входом служат
// действующие панели, поле смещений и поза кузова из шага RoofSlide.
#pragma once
#include "PosadkaMirror.h"
static std::ofstream MirrorTrack;
static void TrackMirrors(const PosadkaMirror::Pair& Rig,const PosadkaPanels::Pose& Body,
    const PosadkaPanels::Rack& Rack,const PosadkaDamage::Field& Grid,
    std::string_view Trial,int Side,int Hz,int Tick,int Rays)
{
    const auto Axis=[](PosadkaSoft::Vec V) { MirrorTrack<<','<<V.Z<<','<<-V.X<<','<<V.Y; };
    for (int I=0;I<2;++I)
    {
        const int S=I ? 1 : -1;
        const auto& M=Rig.Side[I];
        auto P=M.Render(S,M.Deflection(S,Rack,Grid));
        if (!M.Free && M.Sampled) P=M.Previous;
        else if (!M.Free)
        {
            PosadkaLampPose::Compose(P,Rack.Get(8+I,{}));
            PosadkaLampPose::Compose(P,Body);
        }
        const int Mode=M.Free ? (M.Free->Moving ? 2 : 3) : (M.Fold!=0.);
        MirrorTrack<<Trial<<','<<Side<<','<<Hz<<','<<Tick<<','<<10+I<<','<<Mode<<','<<M.Fold;
        Axis(P.Origin);
        Axis(P.Right*(-1.));
        Axis(P.Up);
        Axis(P.Forward);
        MirrorTrack<<','<<Rays<<'\n';
    }
}
