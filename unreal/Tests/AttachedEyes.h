#pragma once
#include "../Source/Posadka35/PosadkaFirstPose.h"
#include <stdexcept>

inline void AttachEyes(float* Bones,const PosadkaRig::Model& Rig)
{
    using PosadkaRig::Vec;
    // Head is a separate attached component in UE. The offline stream has
    // one world matrix, so concatenate it with the two eye rotations here.
    const auto Head=PosadkaFirst::Get(Bones,4);
    for (int Eye:{25,26})
    {
        float* M=Bones+12*Eye;
        for (int J=0;J<4;++J)
        {
            const Vec Local{M[J],M[J+4],M[J+8]};
            const Vec V=J<3 ? Head.Rotate(Local):Head.Point(Local);
            M[J]=V.X; M[J+4]=V.Y; M[J+8]=V.Z;
        }
        const auto Centre=Rig.Centers[Eye-25];
        const auto Error=PosadkaFirst::Get(Bones,Eye).Point(Centre)+Head.Point(Centre)*(-1);
        if (!(Error.Size2()<1.e-10f)) throw std::runtime_error("Detached eye in actor export");
    }
}
