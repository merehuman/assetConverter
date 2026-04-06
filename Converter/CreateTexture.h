//----------------------------------------------------------------------------
// copyright 2025, jessa gillespie, all rights reserved.
//----------------------------------------------------------------------------

#ifndef CREATE_TEXTURE_H
#define CREATE_TEXTURE_H

namespace Azul
{
	bool CreateTextureTGA(const char *const pName, const char *const pTargetName);
	bool CreateTexturePNG(const char *const pName, const char *const pTargetName);
	bool CreateTextureGLB(const char *const pName, const char *const pTargetName);
}

#endif

// --- End of File ---
