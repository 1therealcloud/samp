//----------------------------------------------------------
//
//   SHA-256, public domain implementation by Brad Conte
//
//----------------------------------------------------------

#ifndef SAMPSRV_SHA256_H
#define SAMPSRV_SHA256_H

typedef struct {
	unsigned char data[64];
	unsigned int datalen;
	unsigned int bitlen[2];
	unsigned int state[8];
} SHA256_CTX;

void sha256_transform(SHA256_CTX *ctx, unsigned char data[]);
void sha256_init(SHA256_CTX *ctx);
void sha256_update(SHA256_CTX *ctx, unsigned char data[], unsigned int len);
void sha256_final(SHA256_CTX *ctx, unsigned char hash[]);

void GetSHA256Hash(char *szText, char *szSalt, char *szOutput, unsigned int uiOutputSize);

#endif
