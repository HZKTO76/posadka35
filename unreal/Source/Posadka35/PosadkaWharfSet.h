#pragma once
#include "PosadkaWharfProps.h"
#include "PosadkaWharfCraft.h"

namespace PosadkaWharf
{
inline PosadkaStory::Handset::Mesh SetPiece(int I)
{
    switch (I)
    {
    case Study: return Decor::Office();
    case Quay: return Decor::River();
    case Counter: return Decor::Desk();
    case Lamp: return Decor::Banker();
    case Archive: return Decor::Files();
    case Hatch: return Decor::Window();
    case Passage: return Decor::Hall();
    case Door: return Decor::Slide();
    case Host: return Decor::Visitor();
    case Shadow: return Decor::Silhouette();
    default: return {};
    }
}
}
