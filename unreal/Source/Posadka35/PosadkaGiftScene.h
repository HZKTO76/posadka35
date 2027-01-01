// №82. В руках у Утюга тот же аппарат, что и в «Двух ключах».
#pragma once
#include "PosadkaGiftCraft.h"
#include "PosadkaHandset.h"
namespace PosadkaGift
{
inline PosadkaStory::Handset::Mesh Part(int I)
{
    return I==Phone ? PosadkaStory::Handset::Build():SetPiece(I);
}
}
