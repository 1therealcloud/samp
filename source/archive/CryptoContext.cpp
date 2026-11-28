//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//----------------------------------------------------------

#include "CryptoContext.h"

//------------------------------------

DWORD CCryptoContext::ms_dwRefCount = 0;
DWORD CCryptoContext::ms_dwProviderType = PROV_RSA_FULL;
LPSTR CCryptoContext::ms_szProviderName = NULL;
LPSTR CCryptoContext::ms_szContainerName = (LPSTR) "SAMP";

//------------------------------------

CCryptoContext::CCryptoContext(void)
{
    // Open existing context, if not found, create one!
    if (!CryptAcquireContextA(&m_hCryptProv, ms_szContainerName, ms_szProviderName, ms_dwProviderType, 0))
    {
        if (!CryptAcquireContextA(&m_hCryptProv, ms_szContainerName, ms_szProviderName, ms_dwProviderType, CRYPT_NEWKEYSET))
        {
            throw(1);
        }
    }

    ms_dwRefCount++;
}

//------------------------------------

CCryptoContext::~CCryptoContext(void)
{
    // Release the context
    CryptReleaseContext(m_hCryptProv, 0);
    ms_dwRefCount--;

    if (ms_dwRefCount == 0)
    {
        // Delete the context
        CryptAcquireContextA(&m_hCryptProv, ms_szContainerName, ms_szProviderName, ms_dwProviderType, CRYPT_DELETEKEYSET);
    }
}

//------------------------------------

HCRYPTPROV CCryptoContext::GetProvider()
{
    return m_hCryptProv;
}

//------------------------------------

#ifdef ARCTOOL
void CCryptoContext::GenerateRandom(DWORD dwLength, BYTE* pbBuffer)
{
    // garbage in the table would silently break the archive
    if (!CryptGenRandom(m_hCryptProv, dwLength, pbBuffer))
        throw "CryptGenRandom failed.";
}
#endif
