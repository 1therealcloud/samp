//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//----------------------------------------------------------

#include "Signer.h"

//------------------------------------

CSigner::CSigner(void)
{
    m_dwLength = 0;
    m_pbSignature = NULL;
}

//------------------------------------

CSigner::~CSigner(void)
{
    if (m_pbSignature != NULL)
        delete[] m_pbSignature;
}

//------------------------------------

#ifdef ARCTOOL
void CSigner::SignHash(CHasher* pHasher)
{
    if (m_pbSignature != NULL)
        delete[] m_pbSignature;

    HCRYPTHASH hCryptHash = pHasher->GetContainer();
    if (!CryptSignHash(hCryptHash, AT_SIGNATURE, NULL, CRYPT_NOHASHOID, NULL, &m_dwLength))
        throw "Failed to sign archive hash.";
    m_pbSignature = new BYTE[m_dwLength];
    if (!CryptSignHash(hCryptHash, AT_SIGNATURE, NULL, CRYPT_NOHASHOID, m_pbSignature, &m_dwLength))
        throw "Failed to sign archive hash.";
}

//------------------------------------

BYTE* CSigner::GetSignature()
{
    return m_pbSignature;
}

//------------------------------------

DWORD CSigner::GetSignatureLength()
{
    return m_dwLength;
}
#endif

//------------------------------------

void CSigner::SetSignature(DWORD dwLength, BYTE* pbSignature)
{
    if (m_pbSignature != NULL)
        delete[] m_pbSignature;

    m_dwLength = dwLength;
    m_pbSignature = new BYTE[dwLength];
    memcpy(m_pbSignature, pbSignature, m_dwLength);
}

//------------------------------------

BOOL CSigner::VerifySignature(CHasher* pHasher, CKeyPair* pKeyPair)
{
    HCRYPTHASH hCryptHash = pHasher->GetContainer();
    HCRYPTKEY hCryptKey = pKeyPair->GetContainer();
    BOOL bVerify;

    bVerify = CryptVerifySignatureA(hCryptHash, m_pbSignature, m_dwLength, hCryptKey, NULL, CRYPT_NOHASHOID);

    return bVerify;
}

//------------------------------------
