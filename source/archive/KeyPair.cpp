//----------------------------------------------------------
//
//   SA:MP Multiplayer Modification For GTA:SA
//   Copyright 2004-2006 SA:MP team
//
//----------------------------------------------------------

#include "KeyPair.h"

#include <stdio.h>

//------------------------------------

// legacy
DWORD CKeyPair::ms_dwRSAKeySize = 1024;

//------------------------------------

CKeyPair::CKeyPair(CCryptoContext* pContext)
{
    m_pContext = pContext;
    m_hCryptKey = NULL;
}

//------------------------------------

CKeyPair::~CKeyPair(void)
{
    if (m_hCryptKey != NULL)
        ReleaseKey();
}
//------------------------------------

void CKeyPair::ReleaseKey()
{
    // Destroy the key pair
    CryptDestroyKey(m_hCryptKey);
    m_hCryptKey = NULL;
}

//------------------------------------

#ifdef ARCTOOL
void CKeyPair::GenerateKey()
{
    // Generate a key pair
    HCRYPTPROV hCryptProv = m_pContext->GetProvider();
    if (!CryptGenKey(hCryptProv, AT_SIGNATURE, (ms_dwRSAKeySize << 16) | CRYPT_EXPORTABLE, &m_hCryptKey))
        throw "Failed to generate RSA key.";
}

//------------------------------------

void CKeyPair::LoadFromFile(PCHAR szFileName)
{
    DWORD dwKeySize;
    BYTE* pbKeyBlob;
    FILE* fiKey;

    // Load the private key from a file
    fopen_s(&fiKey, (CHAR*)szFileName, "rb");
    if (!fiKey)
        throw "Could not open private key file.";
    fread(&dwKeySize, sizeof(dwKeySize), 1, fiKey);
    pbKeyBlob = new BYTE[dwKeySize];
    fread(pbKeyBlob, 1, dwKeySize, fiKey);
    fclose(fiKey);

    // Load the key pair
    HCRYPTPROV hCryptProv = m_pContext->GetProvider();
    BOOL bImported = CryptImportKey(hCryptProv, pbKeyBlob, dwKeySize, NULL, CRYPT_EXPORTABLE, &m_hCryptKey);

    // Clean up memory
    delete[] pbKeyBlob;

    if (!bImported)
        throw "Failed to import private key.";
}

//------------------------------------

void CKeyPair::WriteToFile(PCHAR szFileName)
{
    DWORD dwKeySize;
    BYTE* pbKeyBlob;
    FILE* fiKey;

    // Export the private key
    CryptExportKey(m_hCryptKey, NULL, PRIVATEKEYBLOB, 0, NULL, &dwKeySize);
    pbKeyBlob = new BYTE[dwKeySize];
    CryptExportKey(m_hCryptKey, NULL, PRIVATEKEYBLOB, 0, pbKeyBlob, &dwKeySize);

    // Write the private key to a file
    fopen_s(&fiKey, (CHAR*)szFileName, "wb");
    if (!fiKey)
        throw "Could not write private key file.";
    fwrite(&dwKeySize, sizeof(dwKeySize), 1, fiKey);
    fwrite(pbKeyBlob, 1, dwKeySize, fiKey);
    fclose(fiKey);

    // Clean up memory
    delete[] pbKeyBlob;
}

//------------------------------------

void CKeyPair::WriteCHeaderFile(PSTR szFileName)
{
    const BYTE bytXORKey = 0xAA;
    DWORD dwKeySize;
    BYTE* pbKeyBlob;
    FILE* fiHeader;

    // Export the public key
    CryptExportKey(m_hCryptKey, NULL, PUBLICKEYBLOB, 0, NULL, &dwKeySize);
    pbKeyBlob = new BYTE[dwKeySize];
    CryptExportKey(m_hCryptKey, NULL, PUBLICKEYBLOB, 0, pbKeyBlob, &dwKeySize);

    // Generate the header file
    fopen_s(&fiHeader, szFileName, "wt");
    if (!fiHeader)
        throw "Could not write public key header.";
    fprintf(fiHeader, "//-----------------------------------------\n");
    fprintf(fiHeader, "// SAMP Archive 2 Tool - Public Keys\n");
    fprintf(fiHeader, "//\n");
    fprintf(fiHeader, "// This file was automatically generated.\n");
    fprintf(fiHeader, "// Do not modify this file!\n");
    fprintf(fiHeader, "//-----------------------------------------\n");
    fprintf(fiHeader, "\n");
    fprintf(fiHeader, "#pragma once\n");
    fprintf(fiHeader, "\n");
    fprintf(fiHeader, "#define RSA_XOR_KEY %d\n", bytXORKey);
    fprintf(fiHeader, "\n");
    fprintf(fiHeader, "#define RSA_PUB_KEY_SIZE %d\n", dwKeySize);
    fprintf(fiHeader, "const BYTE RSA_PUB_KEY[] = \n\t{");
    for (DWORD i = 0; i < dwKeySize; i++)
    {
        fprintf(fiHeader, "0x%x%s", (pbKeyBlob[i] ^ bytXORKey), (i == (dwKeySize - 1) ? "};" : ",\t"));
        if (((i + 1) % 8) == 0)
        {
            fprintf(fiHeader, "\n\t ");
        }
    }
    fclose(fiHeader);

    // Clean up
    delete[] pbKeyBlob;
}
#endif // ARCTOOL

//------------------------------------

void CKeyPair::LoadFromMemory(DWORD dwPubKeySize, BYTE* pbPubKeyBlob, BYTE bytXORKey)
{
    BYTE* pbKeyBlob;

    // Un-XOR keys from memory
    if (bytXORKey != 0)
    {
        pbKeyBlob = new BYTE[dwPubKeySize];
        for (DWORD i = 0; i < dwPubKeySize; i++)
            pbKeyBlob[i] = pbPubKeyBlob[i] ^ bytXORKey;
    }
    else
    {
        pbKeyBlob = pbPubKeyBlob;
    }

    // Import the key
    HCRYPTPROV hCryptProv = m_pContext->GetProvider();
    CryptImportKey(hCryptProv, pbKeyBlob, dwPubKeySize, NULL, NULL, &m_hCryptKey);

    // Clean up
    if (bytXORKey != 0)
    {
        delete[] pbKeyBlob;
    }
}

//------------------------------------

HCRYPTKEY CKeyPair::GetContainer()
{
    return m_hCryptKey;
}

//------------------------------------
