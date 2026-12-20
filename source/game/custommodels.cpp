#include "game/custommodels.h"

#include "config.h"
#include "filechecks.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/modelfile.h"
#include "game/util.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"
#include "net/netgame.h"
#include "net/netrpc.h"

#include <Alloc.h>
#include <BitStream.h>
#include <LzmaDec.h>
#include <RakClientInterface.h>
#if defined(DL_BUILD)
#define CURL_STATICLIB
#include <curl/curl.h>
#endif // DL_BUILD

#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include <static_assert.h>

// 0x00117cd8
const char g_customDeleteDffPattern[] = "%s\\0x%X.dff";
// 0x00117ce4
const char g_customDeleteTxdPattern[] = "%s\\0x%X.txd";
// 0x00117cf0
const char g_customDeleteTempPattern[] = "%s\\%s";
// 0x00117d24
const char g_customFindTempPattern[] = "%s/*.temp";
// 0x00117d18
const char g_customFindDffPattern[] = "%s/*.dff";
// 0x00117d0c
const char g_customFindTxdPattern[] = "%s/*.txd";

// 0x002aca28
CCustomModels* g_customModels;
// 0x001e0448
DWORD g_gameLoadingCustomModel;

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x00152ae8
const GameModelReferencePatch g_gameModelReferencePatchesUS[707] = {
    {0x0040122a, 0x8b}, {0x00403da4, 0x8b}, {0x00403ecc, 0x8b}, {0x00405cdf, 0x8b}, {0x00405e50, 0x8b}, {0x004063f1, 0x8b}, {0x00406b11, 0x8b}, {0x00407b21, 0x8b},
    {0x00407b72, 0x8b}, {0x00407b92, 0x8b}, {0x004080b4, 0x8b}, {0x004082f4, 0x8b}, {0x004083a4, 0x8b}, {0x00408894, 0x8b}, {0x004088a8, 0x8b}, {0x00408903, 0x8b},
    {0x004089cf, 0x8b}, {0x00408cd0, 0x8b}, {0x00408d1d, 0x8b}, {0x00408ec0, 0x8b}, {0x004093f4, 0x8b}, {0x004097b3, 0x8b}, {0x004098a6, 0x8b}, {0x004098fc, 0x8b},
    {0x0040999e, 0x8b}, {0x00409a4b, 0x8b}, {0x00409c74, 0x8b}, {0x00409cf5, 0x8b}, {0x00409d19, 0x8b}, {0x00409ffd, 0x8b}, {0x0040a2b8, 0x8b}, {0x0040a2e0, 0x8b},
    {0x0040a308, 0x8b}, {0x0040a330, 0x8b}, {0x0040a358, 0x8b}, {0x0040a380, 0x8b}, {0x0040a5b2, 0x8b}, {0x0040a6cc, 0x8b}, {0x0040a731, 0x8b}, {0x0040a8e5, 0x8b},
    {0x0040ac1c, 0x8b}, {0x0040ae8b, 0x8b}, {0x0040bb22, 0x8b}, {0x0040bedd, 0x8b}, {0x0040c04b, 0x8b}, {0x0040c0bc, 0x8b}, {0x0040c12a, 0x8b}, {0x0040c300, 0x8b},
    {0x0040c4c2, 0x8b}, {0x0040c6fe, 0x8b}, {0x0040cd64, 0x8b}, {0x0040ce6e, 0x8b}, {0x0040ce83, 0x8b}, {0x0040d05d, 0x8b}, {0x0040e207, 0x8b}, {0x0040e23b, 0x8b},
    {0x0041a8de, 0x8b}, {0x0041aa49, 0x8b}, {0x0041aa79, 0x8b}, {0x0041ab98, 0x8b}, {0x0041d77e, 0x8b}, {0x0042145a, 0x8b}, {0x0042187b, 0x8b}, {0x00424204, 0x8b},
    {0x00425467, 0x8b}, {0x00425506, 0x8b}, {0x00425b82, 0x8b}, {0x00425bad, 0x8b}, {0x00425fa9, 0x8b}, {0x00425fbe, 0x8b}, {0x004262be, 0x8b}, {0x004262cc, 0x8b},
    {0x00426498, 0x8b}, {0x004264f4, 0x8b}, {0x00426561, 0x8b}, {0x004265c7, 0x8b}, {0x00426662, 0x8b}, {0x004266ba, 0x8b}, {0x00426727, 0x8b}, {0x00426790, 0x8b},
    {0x004267f4, 0x8b}, {0x00426806, 0x8b}, {0x00426a2e, 0x8b}, {0x00426c50, 0x8b}, {0x00426d6d, 0x8b}, {0x0042c48d, 0x8b}, {0x0042c797, 0x8b}, {0x0042db81, 0x8b},
    {0x0042dc2a, 0x8b}, {0x0042dd34, 0x8b}, {0x0042dd97, 0x8b}, {0x0042dded, 0x8b}, {0x0042eca2, 0x8b}, {0x00430633, 0x8b}, {0x00430735, 0x8b}, {0x00430947, 0x8b},
    {0x00431b46, 0x8b}, {0x00431bd2, 0x8b}, {0x00431f0e, 0x8b}, {0x00436b31, 0x8b}, {0x00436b42, 0x8b}, {0x0043772c, 0x8b}, {0x0043773d, 0x8b}, {0x00437797, 0x8b},
    {0x004377a8, 0x8b}, {0x004377e7, 0x8b}, {0x004377f8, 0x8b}, {0x00437842, 0x8b}, {0x00437853, 0x8b}, {0x0043a162, 0x8b}, {0x0043a345, 0x8b}, {0x0043b3e3, 0x8b},
    {0x0043d546, 0x8b}, {0x0043d7d3, 0x8b}, {0x0043d883, 0x8b}, {0x0043d89e, 0x8b}, {0x00447eeb, 0x8b}, {0x00448af9, 0x8b}, {0x00448eee, 0x8b}, {0x00449c34, 0x8b},
    {0x0044a52a, 0x8b}, {0x0044b11e, 0x8b}, {0x00453173, 0x8b}, {0x004531ae, 0x8b}, {0x004531e4, 0x8b}, {0x00453220, 0x8b}, {0x00453490, 0x8b}, {0x004534cb, 0x8b},
    {0x00453501, 0x8b}, {0x0045353d, 0x8b}, {0x00454b1e, 0x8b}, {0x00455c0e, 0x8b}, {0x00456802, 0x8b}, {0x00456816, 0x8b}, {0x004613fd, 0x8b}, {0x00461c2d, 0x8b},
    {0x004624f5, 0x8b}, {0x004657a2, 0x8b}, {0x0046978d, 0x8b}, {0x0046a773, 0x8b}, {0x0046b5f7, 0x8b}, {0x00472950, 0x8b}, {0x00474806, 0x8b}, {0x00474aad, 0x8b},
    {0x00475d91, 0x8b}, {0x00478505, 0x8b}, {0x00478552, 0x8b}, {0x004788d7, 0x8b}, {0x004794df, 0x8b}, {0x0047aea3, 0x8b}, {0x0047f50f, 0x8b}, {0x0047fdc0, 0x8b},
    {0x0047fdfc, 0x8b}, {0x0047fe52, 0x8b}, {0x00481e29, 0x8b}, {0x0048229f, 0x8b}, {0x00482560, 0x8b}, {0x004829d6, 0x8b}, {0x00483365, 0x8b}, {0x0048337f, 0x8b},
    {0x00484d39, 0x8b}, {0x00486b1d, 0x8b}, {0x0048aca2, 0x8b}, {0x00494edc, 0x8b}, {0x0049835e, 0x8b}, {0x004983a6, 0x8b}, {0x004986fb, 0x8b}, {0x00499a10, 0x8b},
    {0x0049b0ec, 0x8b}, {0x0049b0f9, 0x8b}, {0x0049db82, 0x8b}, {0x004af46b, 0x8b}, {0x004b313c, 0x8b}, {0x004b49b3, 0x8b}, {0x004c0c13, 0x8b}, {0x004c4860, 0x8b},
    {0x004c4bed, 0x8b}, {0x004c5538, 0x89}, {0x004c5960, 0x8b}, {0x004c5980, 0x8b}, {0x004c59c0, 0x8b}, {0x004c5a40, 0x8b}, {0x004c5a75, 0x8b}, {0x004c5a89, 0x8b},
    {0x004c5aa5, 0x8b}, {0x004c5ab9, 0x8b}, {0x004c5ad5, 0x8b}, {0x004c5ae9, 0x8b}, {0x004c5b05, 0x8b}, {0x004c5b19, 0x8b}, {0x004c5b35, 0x8b}, {0x004c5b49, 0x8b},
    {0x004c5b65, 0x8b}, {0x004c5b79, 0x8b}, {0x004c5b95, 0x8b}, {0x004c5ba9, 0x8b}, {0x004c5bc5, 0x8b}, {0x004c5bd9, 0x8b}, {0x004c5bf5, 0x8b}, {0x004c5c09, 0x8b},
    {0x004c5c25, 0x8b}, {0x004c5c39, 0x8b}, {0x004c5c55, 0x8b}, {0x004c5c69, 0x8b}, {0x004c5c90, 0x8b}, {0x004c63bb, 0xbe}, {0x004c6642, 0x89}, {0x004c6671, 0x89},
    {0x004c66a1, 0x89}, {0x004c66d1, 0x89}, {0x004c6701, 0x89}, {0x004c6731, 0x89}, {0x004c6761, 0x89}, {0x004c6795, 0x89}, {0x004c67c2, 0x89}, {0x004c681a, 0xbf},
    {0x004c85d6, 0x39}, {0x004c89b8, 0x8b}, {0x004d3d52, 0x8b}, {0x004dacae, 0x8b}, {0x004e4204, 0x8b}, {0x004e58c4, 0x8b}, {0x004e693a, 0x8b}, {0x004e6970, 0x8b},
    {0x00509cae, 0x8b}, {0x0050d59f, 0x8b}, {0x005135a2, 0x8b}, {0x00513634, 0x8b}, {0x00514c80, 0x8b}, {0x00516e1a, 0x8b}, {0x005172f2, 0x8b}, {0x005180ef, 0x8b},
    {0x0051d233, 0x8b}, {0x0052034f, 0x8b}, {0x00532a58, 0x8b}, {0x00532b7b, 0x8b}, {0x00532d01, 0x8b}, {0x00532d44, 0x8b}, {0x00533162, 0x8b}, {0x00533247, 0x8b},
    {0x00533389, 0x8b}, {0x0053341d, 0x8b}, {0x00533706, 0x8b}, {0x005337aa, 0x8b}, {0x00533bfa, 0x8b}, {0x00533d46, 0x8b}, {0x00533f30, 0x8b}, {0x00533f86, 0x8b},
    {0x00533fbe, 0x8b}, {0x00533fdf, 0x8b}, {0x005340a5, 0x8b}, {0x005340d7, 0x8b}, {0x0053412a, 0x8b}, {0x00534254, 0x8b}, {0x00534294, 0x8b}, {0x005342bd, 0x8b},
    {0x005343fa, 0x8b}, {0x0053441d, 0x8b}, {0x0053443b, 0x8b}, {0x00534449, 0x8b}, {0x005344d8, 0x8b}, {0x0053454a, 0x8b}, {0x00534568, 0x8b}, {0x005345f2, 0x8b},
    {0x00534fb3, 0x8b}, {0x00535326, 0x8b}, {0x005354c8, 0x8b}, {0x00535fb0, 0x8b}, {0x00536c0b, 0x8b}, {0x00537155, 0x8b}, {0x005371f6, 0x8b}, {0x005372d7, 0x8b},
    {0x005373f4, 0x8b}, {0x00537457, 0x8b}, {0x0053748d, 0x8b}, {0x005380b2, 0x8b}, {0x00538124, 0x8b}, {0x005383bb, 0x8b}, {0x005384ff, 0x8b}, {0x0053a70d, 0x8b},
    {0x0053c449, 0x8b}, {0x005449c4, 0x8b}, {0x00546680, 0x8b}, {0x00546d28, 0x8b}, {0x00547fdb, 0x8b}, {0x005483e7, 0x8b}, {0x0054a998, 0x8b}, {0x0054ba95, 0x8b},
    {0x0054c6c2, 0x8b}, {0x0054c817, 0x8b}, {0x0054d030, 0x8b}, {0x005537f0, 0x8b}, {0x00553898, 0x8b}, {0x00553a64, 0x8b}, {0x00553b14, 0x8b}, {0x0055423d, 0x8b},
    {0x00554463, 0x8b}, {0x005544bd, 0x8b}, {0x00554663, 0x8b}, {0x005546b9, 0x8b}, {0x005546f5, 0x8b}, {0x005549f3, 0x8b}, {0x00554ed8, 0x8b}, {0x00554f39, 0x8b},
    {0x00556768, 0x8b}, {0x005569f7, 0x8b}, {0x00558164, 0x8b}, {0x00558406, 0x8b}, {0x005584ca, 0x8b}, {0x00558688, 0x8b}, {0x005588e0, 0x8b}, {0x00558961, 0x8b},
    {0x005589d6, 0x8b}, {0x00558a60, 0x8b}, {0x00558b4e, 0x8b}, {0x0055c011, 0x8b}, {0x0056508c, 0x8b}, {0x0056512c, 0x8b}, {0x00565266, 0x8b}, {0x0056537e, 0x8b},
    {0x005662d2, 0x8b}, {0x0056709e, 0x8b}, {0x005683cd, 0x8b}, {0x00569999, 0x8b}, {0x00569bb3, 0x8b}, {0x00569bde, 0x8b}, {0x00569cbb, 0x8b}, {0x00569dc6, 0x8b},
    {0x00571eaa, 0x8b}, {0x0057206f, 0x8b}, {0x00585ec7, 0x8b}, {0x0058d80b, 0x8b}, {0x0058e855, 0x8b}, {0x00593508, 0x8b}, {0x00594cce, 0x8b}, {0x00594fc0, 0x8b},
    {0x00595390, 0x8b}, {0x00596756, 0x8b}, {0x0059843c, 0x8b}, {0x005986a5, 0x8b}, {0x00598dfc, 0x8b}, {0x0059e7fe, 0x8b}, {0x0059e826, 0x8b}, {0x0059ef37, 0x8b},
    {0x0059efb1, 0x8b}, {0x0059f1b4, 0x8b}, {0x0059f33b, 0x8b}, {0x0059f6f2, 0x8b}, {0x0059f74d, 0x8b}, {0x0059f8aa, 0x8b}, {0x0059f8e0, 0x8b}, {0x0059f9b9, 0x8b},
    {0x0059fa3d, 0x8b}, {0x0059fa53, 0x8b}, {0x0059fb5a, 0x8b}, {0x005a04a2, 0x8b}, {0x005a06d4, 0x8b}, {0x005a1b84, 0x8b}, {0x005a1bb5, 0x8b}, {0x005a213d, 0x8b},
    {0x005a2d06, 0x8b}, {0x005a2dea, 0x8b}, {0x005a332f, 0x8b}, {0x005a3525, 0x8b}, {0x005a41c6, 0x8b}, {0x005a81eb, 0x8b}, {0x005b02d0, 0x8b}, {0x005b02ef, 0x8b},
    {0x005b0610, 0x8b}, {0x005b062b, 0x8b}, {0x005b1ae5, 0x8b}, {0x005b1b69, 0x8b}, {0x005b1b7c, 0x8b}, {0x005b2d09, 0x8b}, {0x005b2f7a, 0x8b}, {0x005b2f9f, 0x8b},
    {0x005b2fca, 0x8b}, {0x005b2fd1, 0x8b}, {0x005b3088, 0x8b}, {0x005b30d0, 0x8b}, {0x005b30d7, 0x8b}, {0x005b50a1, 0x8b}, {0x005b5270, 0x8b}, {0x005b529d, 0x8b},
    {0x005b52aa, 0x8b}, {0x005b76bd, 0x8b}, {0x005b8c18, 0xbf}, {0x005b9299, 0xbe}, {0x005bec46, 0x8b}, {0x005c010b, 0x8b}, {0x005c0157, 0x8b}, {0x005d2a8f, 0x8b},
    {0x005dc7f7, 0x8b}, {0x005df949, 0x8b}, {0x005dfd98, 0x8b}, {0x005e255f, 0x8b}, {0x005e39e3, 0x8b}, {0x005e3a9d, 0x8b}, {0x005e48b2, 0x8b}, {0x005e5f07, 0x8b},
    {0x005e72f2, 0x8b}, {0x005e8ef9, 0x8b}, {0x005e8f0a, 0x8b}, {0x005f201f, 0x8b}, {0x005f2f20, 0x8b}, {0x005f336b, 0x8b}, {0x005f38b2, 0x8b}, {0x005f39c1, 0x8b},
    {0x005f5720, 0x8b}, {0x005f5733, 0x8b}, {0x005fcade, 0x8b}, {0x005fcbb9, 0x8b}, {0x005fd093, 0x8b}, {0x005fd546, 0x8b}, {0x0060039a, 0x8b}, {0x00603509, 0x8b},
    {0x00605474, 0x8b}, {0x00606a5b, 0x8b}, {0x00609a2c, 0x8b}, {0x0060ffb5, 0x8b}, {0x006100ef, 0x8b}, {0x00610154, 0x8b}, {0x00610738, 0x8b}, {0x006110c4, 0x8b},
    {0x006110f3, 0x8b}, {0x00611206, 0x8b}, {0x00611454, 0x8b}, {0x00611474, 0x8b}, {0x00611494, 0x8b}, {0x00611764, 0x8b}, {0x00611794, 0x8b}, {0x006117b4, 0x8b},
    {0x00611cc7, 0x8b}, {0x00611d04, 0x8b}, {0x00611d65, 0x8b}, {0x00611d92, 0x8b}, {0x00611dd0, 0x8b}, {0x00611e49, 0x8b}, {0x00611e53, 0x8b}, {0x00611ed4, 0x8b},
    {0x00611eef, 0x8b}, {0x0061235c, 0x8b}, {0x006123af, 0x8b}, {0x0061259a, 0x8b}, {0x00612eea, 0x8b}, {0x0061300b, 0x8b}, {0x0061304c, 0x8b}, {0x00613065, 0x8b},
    {0x0061307e, 0x8b}, {0x00613093, 0x8b}, {0x006130ab, 0x8b}, {0x006130da, 0x8b}, {0x006130f3, 0x8b}, {0x006131f2, 0x8b}, {0x0061321d, 0x8b}, {0x00613227, 0x8b},
    {0x0061326d, 0x8b}, {0x006132b1, 0x8b}, {0x0061331d, 0x8b}, {0x0061333f, 0x8b}, {0x00613b43, 0x8b}, {0x00613b5a, 0x8b}, {0x00613cf7, 0x8b}, {0x00613e15, 0x8b},
    {0x00613e9b, 0x8b}, {0x00613eed, 0x8b}, {0x0061417e, 0x8b}, {0x006142e8, 0x8b}, {0x0061451b, 0x8b}, {0x0061454b, 0x8b}, {0x006145dd, 0x8b}, {0x006146ad, 0x8b},
    {0x006146d5, 0x8b}, {0x00614a90, 0x8b}, {0x00614c6d, 0x8b}, {0x00614cf4, 0x8b}, {0x00614d42, 0x8b}, {0x00614fe9, 0x8b}, {0x0061511b, 0x8b}, {0x006152c3, 0x8b},
    {0x00616a9d, 0x8b}, {0x00616aae, 0x8b}, {0x00616ae8, 0x8b}, {0x00616af9, 0x8b}, {0x0062428b, 0x8b}, {0x0062439a, 0x8b}, {0x00627d2b, 0x8b}, {0x00628a3b, 0x8b},
    {0x006291bb, 0x8b}, {0x0064087e, 0x8b}, {0x00640b3b, 0x8b}, {0x00642431, 0x8b}, {0x00642c41, 0x8b}, {0x006432bf, 0x8b}, {0x00643357, 0x8b}, {0x0064916d, 0x8b},
    {0x0064d04d, 0x8b}, {0x0064e74f, 0x8b}, {0x0064fc21, 0x8b}, {0x006504de, 0x8b}, {0x006509bc, 0x8b}, {0x00650e09, 0x8b}, {0x00656573, 0x8b}, {0x0065d35a, 0x8b},
    {0x006641b5, 0x8b}, {0x0066477a, 0x8b}, {0x00664bf2, 0x8b}, {0x0066f4d1, 0x8b}, {0x0066f92a, 0x8b}, {0x0066f99e, 0x8b}, {0x0066fa11, 0x8b}, {0x0066fa85, 0x8b},
    {0x0066faf9, 0x8b}, {0x0066fb6d, 0x8b}, {0x0066fbe1, 0x8b}, {0x0066fc55, 0x8b}, {0x0067c82f, 0x8b}, {0x0067c83d, 0x8b}, {0x0067d5c6, 0x8b}, {0x0067dfce, 0x8b},
    {0x0068d9f5, 0x8b}, {0x0069368a, 0x8b}, {0x0069598c, 0x8b}, {0x006969c5, 0x8b}, {0x00696af3, 0x8b}, {0x0069912e, 0x8b}, {0x00699268, 0x8b}, {0x006995ec, 0x8b},
    {0x00699701, 0x8b}, {0x0069a77e, 0x8b}, {0x0069b909, 0x8b}, {0x006a07ab, 0x8b}, {0x006a1577, 0x8b}, {0x006a26c2, 0x8b}, {0x006a2792, 0x8b}, {0x006a2871, 0x8b},
    {0x006a2936, 0x8b}, {0x006a2f88, 0x8b}, {0x006a307f, 0x8b}, {0x006a3bdb, 0x8b}, {0x006a452a, 0x8b}, {0x006a4805, 0x8b}, {0x006a609e, 0x8b}, {0x006a65dd, 0x8b},
    {0x006a7178, 0x8b}, {0x006a8b6e, 0x8b}, {0x006aa2e2, 0x8b}, {0x006abd16, 0x8b}, {0x006ae28b, 0x8b}, {0x006ae2ce, 0x8b}, {0x006ae302, 0x8b}, {0x006ae332, 0x8b},
    {0x006ae5d5, 0x8b}, {0x006ae60e, 0x8b}, {0x006af1ea, 0x8b}, {0x006af320, 0x8b}, {0x006af37e, 0x8b}, {0x006b0581, 0x8b}, {0x006b0b22, 0x8b}, {0x006b1386, 0x8b},
    {0x006b14b6, 0x8b}, {0x006b16a7, 0x8b}, {0x006b16ef, 0x8b}, {0x006b3f7d, 0x8b}, {0x006b4100, 0x8b}, {0x006b67ea, 0x8b}, {0x006b6965, 0x8b}, {0x006b804c, 0x8b},
    {0x006b89bc, 0x8b}, {0x006b927d, 0x8b}, {0x006bbc76, 0x8b}, {0x006bc93c, 0x8b}, {0x006bd683, 0x8b}, {0x006be009, 0x8b}, {0x006bf48a, 0x8b}, {0x006bf857, 0x8b},
    {0x006c0b3f, 0x8b}, {0x006c1483, 0x8b}, {0x006c440e, 0x8b}, {0x006c5446, 0x8b}, {0x006c7e83, 0x8b}, {0x006c7fbc, 0x8b}, {0x006c8e60, 0x8b}, {0x006c94d5, 0x8b},
    {0x006ce3b9, 0x8b}, {0x006ceaf5, 0x8b}, {0x006ceea4, 0x8b}, {0x006cf1aa, 0x8b}, {0x006cfae5, 0x8b}, {0x006cfd92, 0x8b}, {0x006d0b79, 0x8b}, {0x006d0c4c, 0x8b},
    {0x006d0e49, 0x8b}, {0x006d0e76, 0x8b}, {0x006d2315, 0x8b}, {0x006d2b02, 0x8b}, {0x006d31ec, 0x8b}, {0x006d32df, 0x8b}, {0x006d3875, 0x8b}, {0x006d3971, 0x8b},
    {0x006d3a21, 0x8b}, {0x006d429a, 0x8b}, {0x006d46e9, 0x8b}, {0x006d5431, 0x8b}, {0x006d63f4, 0x8b}, {0x006d649d, 0x8b}, {0x006d64d4, 0x8b}, {0x006d64fe, 0x8b},
    {0x006d6a4e, 0x8b}, {0x006d7ed5, 0x8b}, {0x006db171, 0x8b}, {0x006de2ea, 0x8b}, {0x006df455, 0x8b}, {0x006df936, 0x8b}, {0x006df9c7, 0x8b}, {0x006dfa2f, 0x8b},
    {0x006dfa3a, 0x8b}, {0x006dfb48, 0x8b}, {0x006dfb8a, 0x8b}, {0x006dfbfa, 0x8b}, {0x006e0a62, 0x8b}, {0x006e0e2d, 0x8b}, {0x006e144b, 0x8b}, {0x006e1607, 0x8b},
    {0x006e17b9, 0x8b}, {0x006e1f35, 0x8b}, {0x006e22c6, 0x8b}, {0x006e3296, 0x8b}, {0x006e3312, 0x8b}, {0x006e3396, 0x8b}, {0x006f0d46, 0x8b}, {0x006f2987, 0x8b},
    {0x006f2ff1, 0x8b}, {0x006f32ea, 0x8b}, {0x006f3398, 0x8b}, {0x006f33b2, 0x8b}, {0x006f3596, 0x8b}, {0x006f3753, 0x8b}, {0x006f376b, 0x8b}, {0x006f3990, 0x8b},
    {0x006f6073, 0x8b}, {0x006f6fbb, 0x8b}, {0x006f7735, 0x8b}, {0x006f7761, 0x8b}, {0x006f9132, 0x8b}, {0x006f9380, 0x8b}, {0x006f9953, 0x8b}, {0x006fc805, 0x8b},
    {0x007086e9, 0x8b}, {0x0070a068, 0x8b}, {0x0070a586, 0x8b}, {0x0070a73c, 0x8b}, {0x0070a8c5, 0x8b}, {0x00711bda, 0x8b}, {0x00711cf6, 0x8b}, {0x007179e3, 0x8b},
    {0x0071aff4, 0x8b}, {0x0071bc64, 0x8b}, {0x0071c0e9, 0x8b}, {0x0071cff8, 0x8b}, {0x0071d032, 0x8b}, {0x0071fb44, 0x8b}, {0x0071fb88, 0x8b}, {0x0071fc9a, 0x8b},
    {0x0071fd47, 0x8b}, {0x0071fe09, 0x8b}, {0x0071feda, 0x8b}, {0x0071ffc2, 0x8b}, {0x0073227a, 0x8b}, {0x00732b55, 0x8b}, {0x00736f18, 0x8b}, {0x00738409, 0x8b},
    {0x0073a398, 0x8b}, {0x0073a3b9, 0x8b}, {0x0073b525, 0x8b}, {0x0073b537, 0x8b}, {0x0073d5d0, 0x8b}, {0x0073ec5d, 0x8b}, {0x0074103b, 0x8b}, {0x01562a35, 0x8b},
    {0x01562b94, 0x8b}, {0x01564612, 0x8b}, {0x01564ec2, 0x8b}, {0x0156526c, 0x8b}, {0x015662f5, 0x8b}, {0x0156650d, 0x8b}, {0x0156658a, 0x8b}, {0x015665c9, 0x8b},
    {0x01566f25, 0x8b}, {0x015691de, 0x8b}, {0x015691e5, 0x8b}, {0x0156c247, 0x8b}, {0x0156c275, 0x8b}, {0x0156c5b5, 0x8b}, {0x0156ca5d, 0x8b}, {0x0156caa2, 0x8b},
    {0x0156d089, 0x8b}, {0x0156d0b6, 0x8b}, {0x0156d0e6, 0x8b}, {0x01570248, 0x8b}, {0x01570270, 0x8b}, {0x01570298, 0x8b}, {0x015702c0, 0x8b}, {0x015702e8, 0x8b},
    {0x01570310, 0x8b}, {0x01570404, 0x8b}, {0x0157045d, 0x8b},
};
// 0x001538b8
const GameModelReferencePatch g_gameModelReferencePatchesEU[707] = {
    {0x0040121f, 0x8b}, {0x00403da4, 0x8b}, {0x00403ecc, 0x8b}, {0x00405cdf, 0x8b}, {0x00405e50, 0x8b}, {0x004063f1, 0x8b}, {0x00406b0d, 0x8b}, {0x00407b21, 0x8b},
    {0x00407b72, 0x8b}, {0x00407b92, 0x8b}, {0x004080b4, 0x8b}, {0x004082f4, 0x8b}, {0x004083a4, 0x8b}, {0x00408894, 0x8b}, {0x004088a8, 0x8b}, {0x00408903, 0x8b},
    {0x004089cf, 0x8b}, {0x00408cd0, 0x8b}, {0x00408d1d, 0x8b}, {0x00408ec0, 0x8b}, {0x004093f4, 0x8b}, {0x004097b3, 0x8b}, {0x004098a6, 0x8b}, {0x004098fc, 0x8b},
    {0x0040999e, 0x8b}, {0x00409a4b, 0x8b}, {0x00409c74, 0x8b}, {0x00409cf5, 0x8b}, {0x00409d19, 0x8b}, {0x00409ffd, 0x8b}, {0x0040a2b8, 0x8b}, {0x0040a2e0, 0x8b},
    {0x0040a308, 0x8b}, {0x0040a330, 0x8b}, {0x0040a358, 0x8b}, {0x0040a380, 0x8b}, {0x0040a5b2, 0x8b}, {0x0040a6cc, 0x8b}, {0x0040a731, 0x8b}, {0x0040a8e5, 0x8b},
    {0x0040ac1c, 0x8b}, {0x0040ae8b, 0x8b}, {0x0040bb22, 0x8b}, {0x0040bedd, 0x8b}, {0x0040c04b, 0x8b}, {0x0040c0bc, 0x8b}, {0x0040c12a, 0x8b}, {0x0040c300, 0x8b},
    {0x0040c4c2, 0x8b}, {0x0040c6fe, 0x8b}, {0x0040cd64, 0x8b}, {0x0040ce6e, 0x8b}, {0x0040ce83, 0x8b}, {0x0040d05d, 0x8b}, {0x0040e207, 0x8b}, {0x0040e23b, 0x8b},
    {0x0041a8de, 0x8b}, {0x0041aa49, 0x8b}, {0x0041aa79, 0x8b}, {0x0041ab98, 0x8b}, {0x0041d77e, 0x8b}, {0x0042145a, 0x8b}, {0x0042187b, 0x8b}, {0x00424204, 0x8b},
    {0x00425467, 0x8b}, {0x00425506, 0x8b}, {0x00425b82, 0x8b}, {0x00425bad, 0x8b}, {0x00425fa9, 0x8b}, {0x00425fbe, 0x8b}, {0x004262be, 0x8b}, {0x004262cc, 0x8b},
    {0x00426498, 0x8b}, {0x004264f4, 0x8b}, {0x00426561, 0x8b}, {0x004265c7, 0x8b}, {0x00426662, 0x8b}, {0x004266ba, 0x8b}, {0x00426727, 0x8b}, {0x00426790, 0x8b},
    {0x004267f4, 0x8b}, {0x00426806, 0x8b}, {0x00426a2e, 0x8b}, {0x00426c50, 0x8b}, {0x00426d6d, 0x8b}, {0x0042c48d, 0x8b}, {0x0042c797, 0x8b}, {0x0042db81, 0x8b},
    {0x0042dc2a, 0x8b}, {0x0042dd34, 0x8b}, {0x0042dd97, 0x8b}, {0x0042dded, 0x8b}, {0x0042eca2, 0x8b}, {0x00430633, 0x8b}, {0x00430735, 0x8b}, {0x00430947, 0x8b},
    {0x00431b46, 0x8b}, {0x00431bd2, 0x8b}, {0x00431f0e, 0x8b}, {0x00436b31, 0x8b}, {0x00436b42, 0x8b}, {0x0043772c, 0x8b}, {0x0043773d, 0x8b}, {0x00437797, 0x8b},
    {0x004377a8, 0x8b}, {0x004377e7, 0x8b}, {0x004377f8, 0x8b}, {0x00437842, 0x8b}, {0x00437853, 0x8b}, {0x0043a162, 0x8b}, {0x0043a345, 0x8b}, {0x0043b3e3, 0x8b},
    {0x0043d546, 0x8b}, {0x0043d7d3, 0x8b}, {0x0043d883, 0x8b}, {0x0043d89e, 0x8b}, {0x00447eeb, 0x8b}, {0x00448af9, 0x8b}, {0x00448eee, 0x8b}, {0x00449c34, 0x8b},
    {0x0044a52a, 0x8b}, {0x0044b11e, 0x8b}, {0x00453173, 0x8b}, {0x004531ae, 0x8b}, {0x004531e4, 0x8b}, {0x00453220, 0x8b}, {0x00453490, 0x8b}, {0x004534cb, 0x8b},
    {0x00453501, 0x8b}, {0x0045353d, 0x8b}, {0x00454b1e, 0x8b}, {0x00455c0e, 0x8b}, {0x00456802, 0x8b}, {0x00456816, 0x8b}, {0x004613fd, 0x8b}, {0x00461c2d, 0x8b},
    {0x004624f5, 0x8b}, {0x004657a2, 0x8b}, {0x0046978d, 0x8b}, {0x0046a773, 0x8b}, {0x0046b5f7, 0x8b}, {0x00472950, 0x8b}, {0x00474806, 0x8b}, {0x00474aad, 0x8b},
    {0x00475d91, 0x8b}, {0x00478505, 0x8b}, {0x00478552, 0x8b}, {0x004788d7, 0x8b}, {0x004794df, 0x8b}, {0x0047aea3, 0x8b}, {0x0047f50f, 0x8b}, {0x0047fdc0, 0x8b},
    {0x0047fdfc, 0x8b}, {0x0047fe52, 0x8b}, {0x00481e29, 0x8b}, {0x0048229f, 0x8b}, {0x00482560, 0x8b}, {0x004829d6, 0x8b}, {0x00483365, 0x8b}, {0x0048337f, 0x8b},
    {0x00484d39, 0x8b}, {0x00486b1d, 0x8b}, {0x0048aca2, 0x8b}, {0x00494edc, 0x8b}, {0x0049835e, 0x8b}, {0x004983a6, 0x8b}, {0x004986fb, 0x8b}, {0x00499a10, 0x8b},
    {0x0049b0ec, 0x8b}, {0x0049b0f9, 0x8b}, {0x0049db82, 0x8b}, {0x004af46b, 0x8b}, {0x004b313c, 0x8b}, {0x004b49b3, 0x8b}, {0x004c0c13, 0x8b}, {0x004c4860, 0x8b},
    {0x004c4bed, 0x8b}, {0x004c5538, 0x89}, {0x004c5960, 0x8b}, {0x004c5980, 0x8b}, {0x004c59c0, 0x8b}, {0x004c5a40, 0x8b}, {0x004c5a75, 0x8b}, {0x004c5a89, 0x8b},
    {0x004c5aa5, 0x8b}, {0x004c5ab9, 0x8b}, {0x004c5ad5, 0x8b}, {0x004c5ae9, 0x8b}, {0x004c5b05, 0x8b}, {0x004c5b19, 0x8b}, {0x004c5b35, 0x8b}, {0x004c5b49, 0x8b},
    {0x004c5b65, 0x8b}, {0x004c5b79, 0x8b}, {0x004c5b95, 0x8b}, {0x004c5ba9, 0x8b}, {0x004c5bc5, 0x8b}, {0x004c5bd9, 0x8b}, {0x004c5bf5, 0x8b}, {0x004c5c09, 0x8b},
    {0x004c5c25, 0x8b}, {0x004c5c39, 0x8b}, {0x004c5c55, 0x8b}, {0x004c5c69, 0x8b}, {0x004c5c90, 0x8b}, {0x004c63bb, 0xbe}, {0x004c6642, 0x89}, {0x004c6671, 0x89},
    {0x004c66a1, 0x89}, {0x004c66d1, 0x89}, {0x004c6701, 0x89}, {0x004c6731, 0x89}, {0x004c6761, 0x89}, {0x004c6795, 0x89}, {0x004c67c2, 0x89}, {0x004c681a, 0xbf},
    {0x004c85d6, 0x39}, {0x004c89b8, 0x8b}, {0x004d3d52, 0x8b}, {0x004dacae, 0x8b}, {0x004e4204, 0x8b}, {0x004e58c4, 0x8b}, {0x004e693a, 0x8b}, {0x004e6970, 0x8b},
    {0x00509cae, 0x8b}, {0x0050d59f, 0x8b}, {0x005135a2, 0x8b}, {0x00513634, 0x8b}, {0x00514c80, 0x8b}, {0x00516e1a, 0x8b}, {0x005172f2, 0x8b}, {0x005180ef, 0x8b},
    {0x0051d233, 0x8b}, {0x0052034f, 0x8b}, {0x00532a58, 0x8b}, {0x00532b7b, 0x8b}, {0x00532d01, 0x8b}, {0x00532d44, 0x8b}, {0x00533162, 0x8b}, {0x00533247, 0x8b},
    {0x00533389, 0x8b}, {0x0053341d, 0x8b}, {0x00533706, 0x8b}, {0x005337aa, 0x8b}, {0x00533bfa, 0x8b}, {0x00533d46, 0x8b}, {0x00533f30, 0x8b}, {0x00533f86, 0x8b},
    {0x00533fbe, 0x8b}, {0x00533fdf, 0x8b}, {0x005340a5, 0x8b}, {0x005340d7, 0x8b}, {0x0053412a, 0x8b}, {0x00534254, 0x8b}, {0x00534294, 0x8b}, {0x005342bd, 0x8b},
    {0x005343fa, 0x8b}, {0x0053441d, 0x8b}, {0x0053443b, 0x8b}, {0x00534449, 0x8b}, {0x005344d8, 0x8b}, {0x0053454a, 0x8b}, {0x00534568, 0x8b}, {0x005345f2, 0x8b},
    {0x00534fb3, 0x8b}, {0x00535326, 0x8b}, {0x005354c8, 0x8b}, {0x00535fb0, 0x8b}, {0x00536c0b, 0x8b}, {0x00537155, 0x8b}, {0x005371f6, 0x8b}, {0x005372d7, 0x8b},
    {0x005373f4, 0x8b}, {0x00537457, 0x8b}, {0x0053748d, 0x8b}, {0x005380b2, 0x8b}, {0x00538124, 0x8b}, {0x005383bb, 0x8b}, {0x005384ff, 0x8b}, {0x0053a70d, 0x8b},
    {0x0053c449, 0x8b}, {0x005449c4, 0x8b}, {0x00546680, 0x8b}, {0x00546d28, 0x8b}, {0x00547fdb, 0x8b}, {0x005483e7, 0x8b}, {0x0054a998, 0x8b}, {0x0054ba95, 0x8b},
    {0x0054c6c2, 0x8b}, {0x0054c817, 0x8b}, {0x0054d030, 0x8b}, {0x005537f0, 0x8b}, {0x00553898, 0x8b}, {0x00553a64, 0x8b}, {0x00553b14, 0x8b}, {0x0055423d, 0x8b},
    {0x00554463, 0x8b}, {0x005544bd, 0x8b}, {0x00554663, 0x8b}, {0x005546b9, 0x8b}, {0x005546f5, 0x8b}, {0x005549f3, 0x8b}, {0x00554ed8, 0x8b}, {0x00554f39, 0x8b},
    {0x00556768, 0x8b}, {0x005569f7, 0x8b}, {0x00558164, 0x8b}, {0x00558406, 0x8b}, {0x005584ca, 0x8b}, {0x00558688, 0x8b}, {0x005588e0, 0x8b}, {0x00558961, 0x8b},
    {0x005589d6, 0x8b}, {0x00558a60, 0x8b}, {0x00558b4e, 0x8b}, {0x0055c011, 0x8b}, {0x0056508c, 0x8b}, {0x0056512c, 0x8b}, {0x00565266, 0x8b}, {0x0056537e, 0x8b},
    {0x005662d2, 0x8b}, {0x0056709e, 0x8b}, {0x005683cd, 0x8b}, {0x00569999, 0x8b}, {0x00569bb3, 0x8b}, {0x00569bde, 0x8b}, {0x00569cbb, 0x8b}, {0x00569dc6, 0x8b},
    {0x00571eaa, 0x8b}, {0x0057206f, 0x8b}, {0x00585ec7, 0x8b}, {0x0058d80b, 0x8b}, {0x0058e855, 0x8b}, {0x00593508, 0x8b}, {0x00594cce, 0x8b}, {0x00594fc0, 0x8b},
    {0x00595390, 0x8b}, {0x00596756, 0x8b}, {0x0059843c, 0x8b}, {0x005986a5, 0x8b}, {0x00598dfc, 0x8b}, {0x0059e7fe, 0x8b}, {0x0059e826, 0x8b}, {0x0059ef37, 0x8b},
    {0x0059efb1, 0x8b}, {0x0059f1b4, 0x8b}, {0x0059f33b, 0x8b}, {0x0059f6f2, 0x8b}, {0x0059f74d, 0x8b}, {0x0059f8aa, 0x8b}, {0x0059f8e0, 0x8b}, {0x0059f9b9, 0x8b},
    {0x0059fa3d, 0x8b}, {0x0059fa53, 0x8b}, {0x0059fb5a, 0x8b}, {0x005a04a2, 0x8b}, {0x005a06d4, 0x8b}, {0x005a1b84, 0x8b}, {0x005a1bb5, 0x8b}, {0x005a213d, 0x8b},
    {0x005a2d06, 0x8b}, {0x005a2dea, 0x8b}, {0x005a332f, 0x8b}, {0x005a3525, 0x8b}, {0x005a41c6, 0x8b}, {0x005a81eb, 0x8b}, {0x005b02d0, 0x8b}, {0x005b02ef, 0x8b},
    {0x005b0610, 0x8b}, {0x005b062b, 0x8b}, {0x005b1ae5, 0x8b}, {0x005b1b69, 0x8b}, {0x005b1b7c, 0x8b}, {0x005b2d09, 0x8b}, {0x005b2f7a, 0x8b}, {0x005b2f9f, 0x8b},
    {0x005b2fca, 0x8b}, {0x005b2fd1, 0x8b}, {0x005b3088, 0x8b}, {0x005b30d0, 0x8b}, {0x005b30d7, 0x8b}, {0x005b50a1, 0x8b}, {0x005b5270, 0x8b}, {0x005b529d, 0x8b},
    {0x005b52aa, 0x8b}, {0x005b76bd, 0x8b}, {0x005b8c18, 0xbf}, {0x005b9299, 0xbe}, {0x005bec46, 0x8b}, {0x005c010b, 0x8b}, {0x005c0157, 0x8b}, {0x005d2a8f, 0x8b},
    {0x005dc7f7, 0x8b}, {0x005df949, 0x8b}, {0x005dfd98, 0x8b}, {0x005e255f, 0x8b}, {0x005e39e3, 0x8b}, {0x005e3a9d, 0x8b}, {0x005e48b2, 0x8b}, {0x005e5f07, 0x8b},
    {0x005e72f2, 0x8b}, {0x005e8ef9, 0x8b}, {0x005e8f0a, 0x8b}, {0x005f201f, 0x8b}, {0x005f2f20, 0x8b}, {0x005f336b, 0x8b}, {0x005f38b2, 0x8b}, {0x005f39c1, 0x8b},
    {0x005f5720, 0x8b}, {0x005f5733, 0x8b}, {0x005fcade, 0x8b}, {0x005fcbb9, 0x8b}, {0x005fd093, 0x8b}, {0x005fd546, 0x8b}, {0x0060039a, 0x8b}, {0x00603509, 0x8b},
    {0x00605474, 0x8b}, {0x00606a5b, 0x8b}, {0x00609a2c, 0x8b}, {0x0060ffb5, 0x8b}, {0x006100ef, 0x8b}, {0x00610154, 0x8b}, {0x00610738, 0x8b}, {0x006110c4, 0x8b},
    {0x006110f3, 0x8b}, {0x00611206, 0x8b}, {0x00611454, 0x8b}, {0x00611474, 0x8b}, {0x00611494, 0x8b}, {0x00611764, 0x8b}, {0x00611794, 0x8b}, {0x006117b4, 0x8b},
    {0x00611cc7, 0x8b}, {0x00611d04, 0x8b}, {0x00611d65, 0x8b}, {0x00611d92, 0x8b}, {0x00611dd0, 0x8b}, {0x00611e49, 0x8b}, {0x00611e53, 0x8b}, {0x00611ed4, 0x8b},
    {0x00611eef, 0x8b}, {0x0061235c, 0x8b}, {0x006123af, 0x8b}, {0x0061259a, 0x8b}, {0x00612eea, 0x8b}, {0x0061300b, 0x8b}, {0x0061304c, 0x8b}, {0x00613065, 0x8b},
    {0x0061307e, 0x8b}, {0x00613093, 0x8b}, {0x006130ab, 0x8b}, {0x006130da, 0x8b}, {0x006130f3, 0x8b}, {0x006131f2, 0x8b}, {0x0061321d, 0x8b}, {0x00613227, 0x8b},
    {0x0061326d, 0x8b}, {0x006132b1, 0x8b}, {0x0061331d, 0x8b}, {0x0061333f, 0x8b}, {0x00613b43, 0x8b}, {0x00613b5a, 0x8b}, {0x00613cf7, 0x8b}, {0x00613e15, 0x8b},
    {0x00613e9b, 0x8b}, {0x00613eed, 0x8b}, {0x0061417e, 0x8b}, {0x006142e8, 0x8b}, {0x0061451b, 0x8b}, {0x0061454b, 0x8b}, {0x006145dd, 0x8b}, {0x006146ad, 0x8b},
    {0x006146d5, 0x8b}, {0x00614a90, 0x8b}, {0x00614c6d, 0x8b}, {0x00614cf4, 0x8b}, {0x00614d42, 0x8b}, {0x00614fe9, 0x8b}, {0x0061511b, 0x8b}, {0x006152c3, 0x8b},
    {0x00616a9d, 0x8b}, {0x00616aae, 0x8b}, {0x00616ae8, 0x8b}, {0x00616af9, 0x8b}, {0x0062428b, 0x8b}, {0x0062439a, 0x8b}, {0x00627d2b, 0x8b}, {0x00628a3b, 0x8b},
    {0x006291bb, 0x8b}, {0x0064087e, 0x8b}, {0x00640b3b, 0x8b}, {0x00642431, 0x8b}, {0x00642c41, 0x8b}, {0x006432bf, 0x8b}, {0x00643357, 0x8b}, {0x0064916d, 0x8b},
    {0x0064d04d, 0x8b}, {0x0064e74f, 0x8b}, {0x0064fc21, 0x8b}, {0x006504de, 0x8b}, {0x006509bc, 0x8b}, {0x00650e09, 0x8b}, {0x00656573, 0x8b}, {0x0065d35a, 0x8b},
    {0x006641b5, 0x8b}, {0x0066477a, 0x8b}, {0x00664bf2, 0x8b}, {0x0066f4d1, 0x8b}, {0x0066f92a, 0x8b}, {0x0066f99e, 0x8b}, {0x0066fa11, 0x8b}, {0x0066fa85, 0x8b},
    {0x0066faf9, 0x8b}, {0x0066fb6d, 0x8b}, {0x0066fbe1, 0x8b}, {0x0066fc55, 0x8b}, {0x0067c82f, 0x8b}, {0x0067c83d, 0x8b}, {0x0067d5c6, 0x8b}, {0x0067dfce, 0x8b},
    {0x0068d9f5, 0x8b}, {0x0069368a, 0x8b}, {0x0069598c, 0x8b}, {0x006969c5, 0x8b}, {0x00696af3, 0x8b}, {0x0069912e, 0x8b}, {0x00699268, 0x8b}, {0x006995ec, 0x8b},
    {0x00699701, 0x8b}, {0x0069a77e, 0x8b}, {0x0069b909, 0x8b}, {0x006a07ab, 0x8b}, {0x006a1577, 0x8b}, {0x006a26c2, 0x8b}, {0x006a2792, 0x8b}, {0x006a2871, 0x8b},
    {0x006a2936, 0x8b}, {0x006a2f88, 0x8b}, {0x006a307f, 0x8b}, {0x006a3bdb, 0x8b}, {0x006a452a, 0x8b}, {0x006a4805, 0x8b}, {0x006a609e, 0x8b}, {0x006a65dd, 0x8b},
    {0x006a7178, 0x8b}, {0x006a8b6e, 0x8b}, {0x006aa2e2, 0x8b}, {0x006abd16, 0x8b}, {0x006ae28b, 0x8b}, {0x006ae2ce, 0x8b}, {0x006ae302, 0x8b}, {0x006ae332, 0x8b},
    {0x006ae5d5, 0x8b}, {0x006ae60e, 0x8b}, {0x006af1ea, 0x8b}, {0x006af320, 0x8b}, {0x006af37e, 0x8b}, {0x006b0581, 0x8b}, {0x006b0b22, 0x8b}, {0x006b1386, 0x8b},
    {0x006b14b6, 0x8b}, {0x006b16a7, 0x8b}, {0x006b16ef, 0x8b}, {0x006b3f7d, 0x8b}, {0x006b4100, 0x8b}, {0x006b67ea, 0x8b}, {0x006b6965, 0x8b}, {0x006b804c, 0x8b},
    {0x006b89bc, 0x8b}, {0x006b927d, 0x8b}, {0x006bbc76, 0x8b}, {0x006bc93c, 0x8b}, {0x006bd683, 0x8b}, {0x006be009, 0x8b}, {0x006bf48a, 0x8b}, {0x006bf857, 0x8b},
    {0x006c0b3f, 0x8b}, {0x006c1483, 0x8b}, {0x006c440e, 0x8b}, {0x006c5446, 0x8b}, {0x006c7e83, 0x8b}, {0x006c7fbc, 0x8b}, {0x006c8e60, 0x8b}, {0x006c94d5, 0x8b},
    {0x006ce3b9, 0x8b}, {0x006ceaf5, 0x8b}, {0x006ceea4, 0x8b}, {0x006cf1aa, 0x8b}, {0x006cfae5, 0x8b}, {0x006cfd92, 0x8b}, {0x006d0b79, 0x8b}, {0x006d0c4c, 0x8b},
    {0x006d0e49, 0x8b}, {0x006d0e76, 0x8b}, {0x006d2315, 0x8b}, {0x006d2b02, 0x8b}, {0x006d31ec, 0x8b}, {0x006d32df, 0x8b}, {0x006d3875, 0x8b}, {0x006d3971, 0x8b},
    {0x006d3a21, 0x8b}, {0x006d429a, 0x8b}, {0x006d46e9, 0x8b}, {0x006d5431, 0x8b}, {0x006d63f4, 0x8b}, {0x006d649d, 0x8b}, {0x006d64d4, 0x8b}, {0x006d64fe, 0x8b},
    {0x006d6a4e, 0x8b}, {0x006d7ed5, 0x8b}, {0x006db171, 0x8b}, {0x006de2ea, 0x8b}, {0x006df455, 0x8b}, {0x006df936, 0x8b}, {0x006df9c7, 0x8b}, {0x006dfa2f, 0x8b},
    {0x006dfa3a, 0x8b}, {0x006dfb48, 0x8b}, {0x006dfb8a, 0x8b}, {0x006dfbfa, 0x8b}, {0x006e0a62, 0x8b}, {0x006e0e2d, 0x8b}, {0x006e144b, 0x8b}, {0x006e1607, 0x8b},
    {0x006e17b9, 0x8b}, {0x006e1f35, 0x8b}, {0x006e22c6, 0x8b}, {0x006e3296, 0x8b}, {0x006e3312, 0x8b}, {0x006e3396, 0x8b}, {0x006f0d46, 0x8b}, {0x006f2987, 0x8b},
    {0x006f2ff1, 0x8b}, {0x006f32ea, 0x8b}, {0x006f3398, 0x8b}, {0x006f33b2, 0x8b}, {0x006f3596, 0x8b}, {0x006f3753, 0x8b}, {0x006f376b, 0x8b}, {0x006f3990, 0x8b},
    {0x006f6073, 0x8b}, {0x006f6fbb, 0x8b}, {0x006f7735, 0x8b}, {0x006f7761, 0x8b}, {0x006f9132, 0x8b}, {0x006f9380, 0x8b}, {0x006f9953, 0x8b}, {0x006fc805, 0x8b},
    {0x007086e9, 0x8b}, {0x0070a068, 0x8b}, {0x0070a586, 0x8b}, {0x0070a73c, 0x8b}, {0x0070a8c5, 0x8b}, {0x00711bda, 0x8b}, {0x00711cf6, 0x8b}, {0x007179e3, 0x8b},
    {0x0071aff4, 0x8b}, {0x0071bc64, 0x8b}, {0x0071c0e9, 0x8b}, {0x0071cff8, 0x8b}, {0x0071d032, 0x8b}, {0x0071fb44, 0x8b}, {0x0071fb88, 0x8b}, {0x0071fc9a, 0x8b},
    {0x0071fd47, 0x8b}, {0x0071fe09, 0x8b}, {0x0071feda, 0x8b}, {0x0071ffc2, 0x8b}, {0x0073227a, 0x8b}, {0x00732b55, 0x8b}, {0x00736f18, 0x8b}, {0x00738409, 0x8b},
    {0x0073a398, 0x8b}, {0x0073a3b9, 0x8b}, {0x0073b525, 0x8b}, {0x0073b537, 0x8b}, {0x0073d5d0, 0x8b}, {0x0073ec5d, 0x8b}, {0x0074103b, 0x8b}, {0x01562a25, 0x8b},
    {0x01562b84, 0x8b}, {0x01564572, 0x8b}, {0x01564e82, 0x8b}, {0x0156524c, 0x8b}, {0x015662d5, 0x8b}, {0x015664fd, 0x8b}, {0x0156657a, 0x8b}, {0x015665b9, 0x8b},
    {0x01566f05, 0x8b}, {0x015691be, 0x8b}, {0x015691c5, 0x8b}, {0x0156c22a, 0x8b}, {0x0156c258, 0x8b}, {0x0156c5c5, 0x8b}, {0x0156ca6d, 0x8b}, {0x0156cab2, 0x8b},
    {0x0156d0c9, 0x8b}, {0x0156d0f6, 0x8b}, {0x0156d126, 0x8b}, {0x015702d8, 0x8b}, {0x01570300, 0x8b}, {0x01570328, 0x8b}, {0x01570350, 0x8b}, {0x01570378, 0x8b},
    {0x015703a0, 0x8b}, {0x01570494, 0x8b}, {0x015704ed, 0x8b},
};
// 0x00117c30
const char g_customServerCachePattern[] = "%s\\%s.%d";
// 0x00117c3c
const char g_customLocalCachePattern[] = "%s\\local";
// 0x0011edc8
const char g_customCollisionWrongType[] = "[Error] not a COL3 collision";
// 0x0011ed9c
const char g_customCollisionLoadFailed[] = "[Error] model loader failed to load col.";
// 0x0011ed68
const char g_customCollisionAllocationFailed[] = "[Error] model loader failed to allocated a new col.";
// 0x00117e1c
const char g_customDownloadSizeError[] = "[error] file 0x%X bad length got:%u expected:%u. Deleting..";
// 0x00117de8
const char g_customDownloadCrcError[] = "[error] file 0x%X bad checksum (0x%X). Deleting..";
// 0x002ac390
char g_customProxy[261];
// 0x0011f9c0
const char g_customRegistryKey[] = "Software\\SAMP";
// 0x0011f9dc
const char g_customProxyValue[] = "artwork_proxy";
#if defined(DL_BUILD)
// 0x00117e58
const char g_customUserAgent[] = "SAMP/0.3";
#endif // DL_BUILD
// 0x00117e9c
const char g_customLogUrlsOption[] = "logurls";
// 0x00117e8c
const char g_customUrlLogFormat[] = "[url 0x%X]: %s";
// 0x00117e64
const char g_customNoFreeWorkerError[] = "[error] AddURLRequest: No free slots!";
// 0x00117ed8
const char g_customUrlInfoError[] = "DownloadRedirect: Can't fill download info!";
// 0x00117ea4
const char g_customUrlOpenError[] = "DownloadRedirect: Can't open temp file for writing!";
// 0x00156b44
CCustomModels* g_customDownloadManager;
// 0x00117cfc
const char g_customTemporaryPathPattern[] = "%s/%05d_%X.temp";
// 0x00117d30
const char g_customDownloadWriteMode[] = "wb";
// 0x00118e1c
const char g_customDownloadReadMode[] = "rb";
// 0x00117d34
const char g_customFillDownloadError[] = "Can't fill download info for CRC: 0x%X";
// 0x00117c48
const char g_customDffCachePattern[] = "%s/0x%X.dff";
// 0x00117c54
const char g_customTxdCachePattern[] = "%s/0x%X.txd";
// 0x00117d60
int g_customRequestDffRpc = 181;
// 0x00117d5c
int g_customRequestTxdRpc = 182;
// 0x00117d64
int g_customRequestsCompleteRpc = 184;

// 0x0000c440
DWORD NativeModelArrayPrefix::Read0000c440(DWORD index)
{
    if (index >= count)
        return 0;
    return slots[index];
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x0000c460
DWORD NativeModelArrayPrefix::Count0000c460()
{
    return count;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x0000c470
DWORD NativeModelArrayPrefix::Read0000c470(DWORD index)
{
    if (index >= count)
        return 0;
    return slots[index];
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x0000c490
DWORD NativeModelArrayPrefix::Count0000c490()
{
    return count;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x0000c4a0
NativeModelArrayPrefix* NativeModelArrayPrefix::Initialize0000c4a0()
{
    slots = 0;
    count = 0;
    return this;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x0000c4b0
DWORD NativeModelArrayPrefix::Read0000c4b0(DWORD index)
{
    if (index >= count)
        return 0;
    return slots[index];
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x0000c4d0
DWORD NativeModelArrayPrefix::Count0000c4d0()
{
    return count;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x000bbc60
NativeModelArrayPrefix* NativeModelArrayPrefix::Initialize000bbc60()
{
    slots = 0;
    count = 0;
    return this;
}

// Original owning type/name unconfirmed; preserve this distinct native entry.
// 0x000bbc70
NativeModelArrayPrefix* NativeModelArrayPrefix::Initialize000bbc70()
{
    slots = 0;
    count = 0;
    return this;
}

// 0x0000c0b0
DWORD CCustomModels::ParseCacheHash(const char* filename)
{
    if (filename[0] != '0' || filename[1] != 'x')
        return 0;
    char digits[12];
    strncpy(digits, filename + 2, 8);
    return strtoul(digits, 0, 16);
}

// 0x0000b990
void CCustomModels::ClearTransferStorage()
{
    memset(nativeState + 0x222, 0, 0x11e);
    for (int i = 0; i < 0xd20; ++i)
        nativeState[0x1345 + i] = 0;
}

// 0x0000d890
CCustomModels::CCustomModels()
{
    *(DWORD*)nativeState = 0;
    *(DWORD*)(nativeState + 4) = 0;
    nativeState[8] = 0;
    memset(nativeState + 9, 0, 261);
    *(DWORD*)(nativeState + 0x213) = 0;
    nativeState[0x21f] = 0;
    nativeState[0x221] = 0;
    nativeState[0x220] = 0;
    *(DWORD*)(nativeState + 0x21b) = 0;
    *(DWORD*)(nativeState + 0x217) = 0;
    ClearTransferStorage();
    *(DWORD*)(nativeState + 0x2065) = 0;
    *(DWORD*)(nativeState + 0x2069) = 0;
    nativeState[0x1344] = 0;
}

// 0x0000c4e0
bool CCustomModels::ResizeRecords(DWORD count)
{
    BYTE**& records = *(BYTE***)nativeState;
    DWORD& previous = *(DWORD*)(nativeState + 4);
    if (!count)
    {
        if (records)
        {
            free(records);
            records = 0;
        }
        previous = 0;
        return true;
    }
    BYTE** replacement = (BYTE**)realloc(records, count * 4);
    if (!replacement)
        return false;
    records = replacement;
    DWORD i = previous;
    if (i < count)
    {
        do
        {
            records[i] = 0;
        }
        while (++i != count);
    }
    previous = count;
    return true;
}

// 0x0000c6a0
void CCustomModels::TrimRecords()
{
    DWORD count = *(DWORD*)(nativeState + 4);
    DWORD i = 0;
    DWORD last = 0xffffffff;
    if (count)
    {
        BYTE** record = *(BYTE***)nativeState;
        do
        {
            if (*record)
                last = i;
            ++i;
            ++record;
        }
        while (i != count);
    }
    if (last == 0xffffffff)
        ResizeRecords(0);
    else
        ResizeRecords(last + 1);
}

// 0x0000cfc0
bool CCustomModels::EraseRecord(DWORD index)
{
    if (index >= *(DWORD*)(nativeState + 4))
        return false;
    (*(BYTE***)nativeState)[index] = 0;
    TrimRecords();
    return true;
}

// 0x0000cff0
bool CCustomModels::SetRecord(DWORD index, void* record)
{
    if (index >= *(DWORD*)(nativeState + 4) && !ResizeRecords(index + 1))
        return false;
    (*(void***)nativeState)[index] = record;
    return true;
}

// 0x0000d550
DWORD CCustomModels::AddRecord(DWORD index, const void* record)
{
    void* copy = calloc(1, 94);
    int base = *(const int*)((const BYTE*)record + 0xc);
    if (base < 0 || base > 20000)
        return 0xffffffff;
    memcpy(copy, record, 94);
    SetRecord(index, copy);
    return index;
}

// 0x0000d5a0
DWORD CCustomModels::DeleteRecord(DWORD index)
{
    void* record = GetRecord(index);
    if (record)
    {
        free(record);
        EraseRecord(index);
        return index;
    }
    return 0xffffffff;
}

// 0x0000d5e0
void CCustomModels::ClearRecords()
{
    ResizeRecords(0);
}

// 0x0000bd10
void CCustomModels::StopWorkers()
{
    for (int i = 0; i < 6; ++i)
        nativeState[0x134c + i * 0x230] = 1;
    nativeState[0x1344] = 0;
}

// 0x0000bd90
void CCustomModels::ResumeReadyWorker()
{
    if (!nativeState[0x1344])
        return;
    int i = 0;
    BYTE* worker = nativeState + 0x1349;
    for (; i < 6; ++i, worker += 0x230)
    {
        BYTE active = worker[2];
        if (active && !worker[0])
        {
            BYTE paused = worker[1];
            if (paused)
            {
                nativeState[0x134a + i * 0x230] = 0;
                return;
            }
        }
    }
}

// 0x0000c950
bool CCustomModels::HasEarlierResourceRequest(int endIndex, DWORD hash)
{
    if (!nativeState[0x21f])
        return false;
    for (int i = 0; i < endIndex; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (!entry)
            continue;
        if ((*(DWORD*)(entry + 0x46) == hash && entry[2]) || (*(DWORD*)(entry + 0x4a) == hash && entry[3]))
            return true;
    }
    return false;
}

// 0x0000c9b0
int CCustomModels::MarkResourceRequests()
{
    BYTE* state = (BYTE*)this;
    if (!state[0x21f])
        return -1;
    DWORD index = 0, pending = 0, count = *(DWORD*)(state + 4);
    if (count)
    {
        do
        {
            BYTE* entry = (BYTE*)GetRecord(index);
            if ((entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(state + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff))) && !entry[6])
            {
                if (!entry[0])
                {
                    entry[2] = 1;
                    if (!HasEarlierResourceRequest((int)index, *(DWORD*)(entry + 0x46)))
                        ++pending;
                }
                if (!entry[1])
                {
                    entry[3] = 1;
                    if (!HasEarlierResourceRequest((int)index, *(DWORD*)(entry + 0x4a)))
                        ++pending;
                }
            }
            count = *(DWORD*)(state + 4);
        }
        while (++index != count);
    }
    return (int)pending;
}

// 0x0000cc80
bool CCustomModels::IsPedEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 1)
            return true;
    }
    return false;
}

// 0x0000ccc0
bool CCustomModels::IsObjectEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 2)
            return true;
    }
    return false;
}

// 0x0000cd00
BYTE CCustomModels::GetLoadedFlag(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model)
            return entry[0x58];
    }
    return 0;
}

// 0x0000ce30
BOOL CCustomModels::DoesExist(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (*(int*)(entry + 0x10) == model && entry[7] == 1)
        {
            if (!LoadPedModel(*(DWORD*)(entry + 0xc), *(DWORD*)(entry + 0x10), *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4a)))
                return FALSE;
            entry[0x59] = 0;
            entry[0x58] = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// 0x0000ce90
BOOL CCustomModels::LoadObjectEntry(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; i++)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        // This method alone has the observed null-record guard.
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
        {
            if (!entry[0] || !entry[1])
                return FALSE;
            if (!LoadObjectModel(*(DWORD*)(entry + 0xc), *(DWORD*)(entry + 0x10), *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4a)))
                return FALSE;
            entry[0x59] = 0;
            entry[0x58] = 1;
            return TRUE;
        }
    }
    return FALSE;
}

// The reference entry is exactly RET4; this empty behavior is native.
// 0x0000cd40
void CCustomModels::ReleaseObjectEntry(int model)
{
    (void)model;
}

// 0x000a7630
void* __stdcall GameGetModelInfo(int model)
{
    if (g_gameUseCustomModelInfo)
        return g_gameModelInfoTable[model];
    if (model >= 0 && model <= 20000)
        return ((void**)0xa9b0c8)[model];
    return 0;
}

// 0x000a7670
void* GameClonePedModelInfo(int base, int model)
{
    void* copy = calloc(0x44, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsPedModel(base))
    {
        memcpy(copy, source, 0x44);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    // Native validation failure leaks the allocation.
    return 0;
}

// 0x000a76c0
void* GameCloneObjectModelInfo(int base, int model)
{
    void* existing = g_gameModelInfoTable[model];
    if (existing)
        return existing;
    void* copy = calloc(0x20, 1);
    void* source = GameGetModelInfo(base);
    if (source && GameIsObjectModelInfo(source))
    {
        memcpy(copy, source, 0x20);
        g_gameModelInfoTable[model] = copy;
        return copy;
    }
    return 0;
}

// 0x000a7750
bool GameAttachModelTxd(int model, const char* name, const char* path)
{
    int index = GameTxdFind(name);
    if (index != -1)
        GameSetModelTxd(model, index);
    else
    {
        index = GameTxdAdd(name);
        if (GameFileExists(path))
        {
            GameTxdLoad(index, path);
            GameSetModelTxd(model, index);
        }
        else
            return false;
    }
    GameTxdPush();
    GameTxdSetCurrent(index);
    return true;
}

// 0x000a77c0
BOOL GameRegisterCustomPed(int base, int model, const char* name, const char* dff, const char* txd)
{
    if (GameClonePedModelInfo(base, model) && GameAttachModelTxd(model, name, txd))
    {
        void* clump = GameLoadPedDff(dff);
        if (clump)
        {
            GamePublishPedClump(model, clump);
            return TRUE;
        }
    }
    return FALSE;
}

// 0x000a7820
BOOL GameRegisterCustomObject(int base, int model, const char* name, const char* dff, const char* txd)
{
    g_gameLoadingCustomModel = model;
    if (GameCloneObjectModelInfo(base, model))
    {
        if (GameAttachModelTxd(model, name, txd))
        {
            if (GameLoadObjectDff(dff, model))
                return TRUE;
            if (g_pChat)
                g_pChat->AddDebugMessage("[error] Failed to load model ID: %d", model);
        }
        else
        {
            if (g_pChat)
                g_pChat->AddDebugMessage("[error] Failed to load texture for model ID: %d", model);
        }
    }
    return FALSE;
}

// 0x000b41d0
void __stdcall GamePublishPedClump(int model, void* clump)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov ecx, info
        mov edx, clump
        mov [ecx+0x1c], edx
        push clump
        mov edx, [ecx]
        call dword ptr [edx+0x40]
    }
    // clang-format on
}

// 0x000b34a0
int GameTxdAdd(const char* name)
{
    int result;
    // clang-format off
    __asm {
        push name
        mov edx,0x731c80
        call edx
        pop edx
        mov result,eax
    }
    // clang-format on
    return result;
}

// 0x000b34c0
DWORD GameTxdLoad(int index, const char* path)
{
    BYTE result = 0;
    // Native supplies EAX=0 and takes only the backend AL result.
    // clang-format off
    __asm {
        xor eax,eax
        push path
        push index
        mov edx,0x7320b0
        call edx
        mov result,al
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b4260
void __stdcall GameSetModelTxd(int model, int index)
{
    void* info = GameGetModelInfo(model);
    // clang-format off
    __asm {
        mov edx, info
        mov eax, index
        mov word ptr [edx+0xa], ax
    }
    // clang-format on
}

// 0x000b4330
void __stdcall GameSetModelField8(int model, WORD value)
{
    void* info = GameGetModelInfo(model);
    if (info)
    {
        // clang-format off
        __asm {
            mov edx, info
            mov bx, value
            mov word ptr [edx+8], bx
        }
        // clang-format on
    }
}

// 0x000a7560
BOOL GamePatchModelInfoReferences()
{
    for (int i = 0; i != 707; i++)
    {
        BYTE* address;
        BYTE opcode;
        if (g_gameVersion == 1)
        {
            address = (BYTE*)g_gameModelReferencePatchesUS[i].address;
            opcode = g_gameModelReferencePatchesUS[i].opcode;
        }
        else
        {
            address = (BYTE*)g_gameModelReferencePatchesEU[i].address;
            opcode = g_gameModelReferencePatchesEU[i].opcode;
        }
        if (opcode == *address)
        {
            if (opcode == 0x8b || opcode == 0x89 || opcode == 0x39)
            {
                UnFuck(address + 3, 4);
                *(void***)(address + 3) = g_gameModelInfoTable;
            }
            else if (opcode == 0xbe || opcode == 0xbf)
            {
                UnFuck(address + 1, 4);
                *(void***)(address + 1) = g_gameModelInfoTable;
            }
        }
    }
    g_gameUseCustomModelInfo = 1;
    return TRUE;
}

// 0x000a75f0
BOOL GameInitializeCustomModelInfo()
{
#if defined(MATCHING)
    // native clears both banks with one memset over the adjacent arrays
    memset(g_gameCustomModelPrefix, 0, 0xffff * 4);
#else
    memset(g_gameCustomModelPrefix, 0, sizeof(g_gameCustomModelPrefix));
    memset(g_gameCustomModelInfo, 0, sizeof(g_gameCustomModelInfo));
#endif
    // GTA SA virtual address: original model-info array 0x00a9b0c8, exactly 20000 entries
    memcpy(g_gameModelInfoTable, (const void*)0xa9b0c8, 20000 * 4);
    GamePatchModelInfoReferences();
    GameInstallModelInfoHook();
    return TRUE;
}

// 0x000b6390
void* __cdecl GameCreateCollisionModel()
{
    void* collision = 0;
    // GTA SA virtual addresses: allocator 0x0040fc30 and thiscall constructor 0x0040fb60
    // clang-format off
    __asm {
        push 0x30
        mov edx, 0x40fc30
        call edx
        mov collision, eax
        pop edx
        mov ecx, eax
        mov edx, 0x40fb60
        call edx
    }
    // clang-format on
    return collision;
}

#if defined(MATCHING)
// 0x000b63c0
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) BOOL __cdecl GameLoadCollisionData(const void* data, DWORD dataLength, void* collision)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp, esp
        mov eax, dword ptr [ebp + 8]
        mov eax, dword ptr [eax + 4]
        cmp eax, dword ptr [ebp + 0xc]
        jbe Lb63d2
        xor eax, eax
        pop ebp
        ret
    Lb63d2:
        sub eax, 0x18
        mov dword ptr [ebp + 0xc], eax
        add dword ptr [ebp + 8], 0x20
        push 0
        push dword ptr [ebp + 0x10]
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 8]
        mov edx, 0x537ce0
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
        mov eax, 1
        pop ebp
        ret
    }
    // clang-format on
}
#else
// 0x000b63c0
BOOL __cdecl GameLoadCollisionData(const void* data, DWORD dataLength, void* collision)
{
    DWORD encoded = *((const DWORD*)data + 1);
    if (encoded > dataLength)
        return FALSE;
    // native subtraction may underflow
    dataLength = encoded - 0x18;
    data = (const BYTE*)data + 0x20;
    // clang-format off
    __asm {
        push 0
        push collision
        push dataLength
        push data
        mov edx, 0x537ce0
        call edx
        pop edx
        pop edx
        pop edx
        pop edx
    }
    // clang-format on
    return TRUE;
}
#endif

// 0x000a78b0
DWORD __cdecl GameReadCustomCollision(void* stream, DWORD length)
{
    if (length > 0x40000)
        return 0;
    BYTE* data = (BYTE*)calloc(1, length);
    GameReadStream(stream, data, length);
    if (*(DWORD*)data != 0x334c4f43)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customCollisionWrongType);
        free(data);
        return 0;
    }
    void* collision = GameCreateCollisionModel();
    if (collision)
    {
        if (GameLoadCollisionData(data, length, collision))
        {
            GameSetModelCollision(g_gameLoadingCustomModel, collision);
            free(data);
            return 1;
        }
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customCollisionLoadFailed);
    }
    else if (g_pChat)
        g_pChat->AddDebugMessage(g_customCollisionAllocationFailed);
    free(data);
    return 0;
}

// 0x000a7980
void GameRegisterCustomCollisionPlugin()
{
    GameRwRegisterClumpPlugin(0x253f2ff);
    GameRwRegisterClumpPluginStream(0x253f2ff, (DWORD)GameReadCustomCollision);
}

// 0x0000b9c0
DWORD CCustomModels::SanitizeCacheHost(char* output, DWORD capacity, const char* host)
{
    DWORD length = strlen(host);
    DWORD i = 0, written = 0;
    for (; i != length; i++)
    {
        if (!capacity)
            break;
        char c = host[i];
        if (c == '.' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
        {
            output[written] = c;
            capacity--;
            written++;
        }
    }
    output[written] = 0;
    return written;
}

// 0x0000ba40
void CCustomModels::Initialize()
{
    if (nativeState[8])
        return;
    GameInitializeCustomModelInfo();
    GameRegisterCustomCollisionPlugin();
    _snprintf((char*)nativeState + 0x10e, 260, g_customLocalCachePattern, ClientGetCacheDirectory());
    char host[26];
    memset(host, 0, sizeof(host));
    SanitizeCacheHost(host, 25, (const char*)((CNetGame*)g_pNetGame)->nativeState + 0x30);
    _snprintf((char*)nativeState + 9, 260, g_customServerCachePattern, ClientGetCacheDirectory(), host, *(int*)(((CNetGame*)g_pNetGame)->nativeState + 0x235));
    if (!GameFileExists((char*)nativeState + 9))
        CreateDirectoryA((char*)nativeState + 9, 0);
    nativeState[8] = 1;
    *(DWORD*)(nativeState + 0x213) = 2;
}
STATIC_ASSERT(sizeof(SizeT) == 4);
// 0x000c52d0
const char* CustomModelGetProxy()
{
    memset(g_customProxy, 0, 261);
    HKEY key;
    DWORD length = 260, type;
    if (RegOpenKeyExA(HKEY_CURRENT_USER, g_customRegistryKey, 0, 0x20019, &key) == ERROR_SUCCESS)
    {
        // native never closes the opened key
        return RegQueryValueExA(key, g_customProxyValue, 0, &type, (BYTE*)g_customProxy, &length) == ERROR_SUCCESS ? g_customProxy : 0;
    }
    return 0;
}

#if defined(DL_BUILD)
// 0x0000de60
BOOL __cdecl CustomModelFetchUrl(CustomModelWorker* worker, const char* proxy)
{
    CURL* curl = curl_easy_init();
    if (!curl)
        return FALSE;
    worker->failed = 0;
    worker->result = 0;
    curl_easy_setopt(curl, (CURLoption)10002, worker->url);
    curl_easy_setopt(curl, (CURLoption)10102, g_netEmptyShoppingSubsection);
    curl_easy_setopt(curl, (CURLoption)10018, g_customUserAgent);
    curl_easy_setopt(curl, (CURLoption)43, 1L);
    curl_easy_setopt(curl, (CURLoption)20011, CustomModelDownloadWrite);
    curl_easy_setopt(curl, (CURLoption)10001, &worker->download);
    curl_easy_setopt(curl, (CURLoption)45, 1L);
    if (proxy && strlen(proxy))
        curl_easy_setopt(curl, (CURLoption)10004, proxy);
    CURLcode result = curl_easy_perform(curl);
    if (result)
    {
        worker->failed = 1;
        worker->result = result;
    }
    curl_easy_cleanup(curl);
    if (worker->failed)
    {
        const char* detail = curl_easy_strerror(result);
        g_customDownloadManager->AbortDownload(&worker->download, (int)worker->result, detail);
    }
    else
        g_customDownloadManager->FinishDownload(&worker->download);
    return TRUE;
}
#endif // DL_BUILD

// 0x0000df90
void __cdecl CustomModelDownloadThread(void* argument)
{
#if defined(DL_BUILD)
    const char* proxy = CustomModelGetProxy();
    curl_global_init(3);
    CustomModelWorker* worker = (CustomModelWorker*)argument;
    while (!worker->stop)
    {
        if (worker->active)
        {
            CustomModelFetchUrl(worker, proxy);
            worker->active = 0;
        }
        Sleep(1);
    }
    curl_global_cleanup();
    worker->enabled = 0;
#else  // DL_BUILD
    (void)argument;
#endif // DL_BUILD
}

// 0x0000dff0
bool CCustomModels::StartWorkers()
{
    for (int i = 0; i < 6; ++i)
    {
        if (((CustomModelWorker*)(nativeState + 0x1345))[i].enabled)
            continue;
        ((CustomModelWorker*)(nativeState + 0x1345))[i].thread = (DWORD)_beginthread(CustomModelDownloadThread, 0, &((CustomModelWorker*)(nativeState + 0x1345))[i]);
        if (((CustomModelWorker*)(nativeState + 0x1345))[i].thread == 0xffffffff)
        {
            ((CustomModelWorker*)(nativeState + 0x1345))[i].enabled = 0;
            ((CustomModelWorker*)(nativeState + 0x1345))[i].failed = 1;
            ((CustomModelWorker*)(nativeState + 0x1345))[i].result = 0xffffffff;
            return false;
        }
        ((CustomModelWorker*)(nativeState + 0x1345))[i].id = i + 1;
        ((CustomModelWorker*)(nativeState + 0x1345))[i].enabled = 1;
        ((CustomModelWorker*)(nativeState + 0x1345))[i].stop = 0;
        ((CustomModelWorker*)(nativeState + 0x1345))[i].active = 0;
        ((CustomModelWorker*)(nativeState + 0x1345))[i].failed = 0;
        ((CustomModelWorker*)(nativeState + 0x1345))[i].result = 0xffffffff;
        memset(((CustomModelWorker*)(nativeState + 0x1345))[i].url, 0, 257);
        memset(&((CustomModelWorker*)(nativeState + 0x1345))[i].download, 0, 0x11e);
    }
    nativeState[0x1344] = 1;
    return true;
}

// 0x0000e0a0
void CCustomModels::QueueUrl(CustomModelDownload* download, const char* url)
{
    if (g_pChat && g_pConfig && g_pConfig->GetIntValue(g_customLogUrlsOption))
        g_pChat->AddInfoMessage(g_customUrlLogFormat, download->hash, url);
    g_customDownloadManager = this;
    if (!nativeState[0x1344])
        StartWorkers();
    for (int i = 0; i < 6; ++i)
    {
        if (((CustomModelWorker*)(nativeState + 0x1345))[i].enabled && !((CustomModelWorker*)(nativeState + 0x1345))[i].active)
        {
            ((CustomModelWorker*)(nativeState + 0x1345))[i].download = *download;
            strncpy(((CustomModelWorker*)(nativeState + 0x1345))[i].url, url, 256);
            ((CustomModelWorker*)(nativeState + 0x1345))[i].active = 1;
            ((CustomModelWorker*)(nativeState + 0x1345))[i].paused = 0;
            return;
        }
    }
    if (g_pChat)
        g_pChat->AddDebugMessage(g_customNoFreeWorkerError);
}

// 0x0000e180
void CCustomModels::BeginUrlDownload(BYTE type, DWORD hash, const char* url)
{
    CustomModelDownload download;
    if (!FillDownloadInfo(type, hash, &download))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customUrlInfoError);
        return;
    }
    *(DWORD*)(nativeState + 0x1340) = 0;
    download.file = fopen(download.temporaryPath, g_customDownloadWriteMode);
    if (!download.file)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customUrlOpenError);
        return;
    }
    QueueUrl(&download, url);
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download.type, download.hash, 0, 0, download.total, -1, 0);
    *(DWORD*)(nativeState + 0x213) = 1;
    if (CountReadyWorkers() > 0)
        *(DWORD*)(nativeState + 0x213) = 2;
}

// 0x000c50d0
int __stdcall CustomModelLzmaDecode(BYTE* destination, DWORD* destinationLength, const BYTE* source, DWORD* sourceLength, const BYTE* properties, DWORD propertySize)
{
    ELzmaStatus status;
    return LzmaDecode(destination, (SizeT*)destinationLength, source, (SizeT*)sourceLength, properties, propertySize, LZMA_FINISH_ANY, &status, &g_Alloc);
}

#if defined(MATCHING)
extern "C" void _chkstk();
// 0x0000d070
// asm stub: compiler output of the c version below does not match yet
__declspec(naked) void CCustomModels::ProcessCompressedChunk(BYTE stage, DWORD unpackedLength, const void* data, DWORD length)
{
    // clang-format off
    __asm {
        mov eax, 0x100c
        call _chkstk
        mov eax, dword ptr [esp + 0x1014]
        push ebp
        mov ebp, ecx
        mov ecx, 0x1000
        cmp eax, ecx
        mov byte ptr [esp + 4], 0x5d
        mov byte ptr [esp + 5], 0
        mov byte ptr [esp + 6], 0
        mov byte ptr [esp + 7], 1
        mov byte ptr [esp + 8], 0
        mov dword ptr [esp + 0xc], ecx
        ja Ld1a8
        mov eax, dword ptr [ebp + 0x1340]
        mov edx, dword ptr [esp + 0x1020]
        push ebx
        lea ebx, [ebp + 0x1340]
        push esi
        lea esi, [eax + edx]
        cmp esi, ecx
        ja Ld1a6
        mov esi, dword ptr [esp + 0x1024]
        push edi
        lea edi, [eax + ebp + 0x340]
        mov ecx, edx
        mov eax, ecx
        shr ecx, 2
        rep movsd
        mov ecx, eax
        mov al, byte ptr [esp + 0x1020]
        and ecx, 3
        rep movsb
        mov esi, dword ptr [ebx]
        add esi, edx
        cmp al, 2
        mov dword ptr [ebx], esi
        pop edi
        jne Ld192
        push 5
        lea ecx, [esp + 0x10]
        push ecx
        push ebx
        lea edx, [ebp + 0x340]
        push edx
        lea eax, [esp + 0x24]
        push eax
        lea ecx, [esp + 0x2c]
        push ecx
        call CustomModelLzmaDecode
        test eax, eax
        je Ld14c
        cmp eax, 6
        je Ld14c
        push 0
        push 0x1389
        push 0
        mov ecx, ebp
        call CCustomModels::AbortDownload
        pop esi
        mov dword ptr [ebx], 0
        pop ebx
        pop ebp
        add esp, 0x100c
        ret 0x10
    Ld14c:
        mov esi, dword ptr [esp + 0x1020]
        push esi
        lea edx, [esp + 0x1c]
        push edx
        push 0
        mov ecx, ebp
        call CCustomModels::WriteDownload
        mov edx, dword ptr [ebp + 0x2065]
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [ebp + 0x2069]
        add edx, esi
        pop esi
        add ecx, eax
        mov dword ptr [ebx], 0
        pop ebx
        mov dword ptr [ebp + 0x2065], edx
        mov dword ptr [ebp + 0x2069], ecx
        pop ebp
        add esp, 0x100c
        ret 0x10
    Ld192:
        cmp al, 1
        je Ld1a6
        push 0
        push 0x138a
        push 0
        mov ecx, ebp
        call CCustomModels::AbortDownload
    Ld1a6:
        pop esi
        pop ebx
    Ld1a8:
        pop ebp
        add esp, 0x100c
        ret 0x10
    }
    // clang-format on
}
#else
// 0x0000d070
void CCustomModels::ProcessCompressedChunk(BYTE stage, DWORD unpackedLength, const void* data, DWORD length)
{
    BYTE properties[5] = {0x5d, 0, 0, 1, 0}, output[4096];
    DWORD outputLength = 4096;
    if (unpackedLength > 4096)
        return;
    DWORD& compressed = *(DWORD*)(nativeState + 0x1340);
    if (compressed + length > 4096)
        return;
    memcpy(nativeState + 0x340 + compressed, data, length);
    compressed += length;
    if (stage == 2)
    {
        int result = CustomModelLzmaDecode(output, &outputLength, nativeState + 0x340, &compressed, properties, 5);
        if (result != 0 && result != 6)
        {
            AbortDownload(0, 5001, 0);
            compressed = 0;
            return;
        }
        WriteDownload(0, output, unpackedLength);
        DWORD packed = compressed;
        compressed = 0;
        *(DWORD*)(nativeState + 0x2065) += unpackedLength;
        *(DWORD*)(nativeState + 0x2069) += packed;
    }
    else if (stage != 1)
        AbortDownload(0, 5002, 0);
}
#endif

// 0x0000da80
bool CCustomModels::VerifyDff(const char* filename, DWORD hash)
{
    CDffFile file;
    if (!file.LoadFile(filename))
    {
        g_pChat->AddInfoMessage(g_customDffVerifyError, hash, file.error);
        return false;
    }
    if (!file.ReadFrames())
    {
        g_pChat->AddInfoMessage(g_customDffParseError, hash, file.error, file.detail);
        return false;
    }
    if (!file.ReadGeometries())
    {
        g_pChat->AddInfoMessage(g_customDffParseError, hash, file.error, file.detail);
        return false;
    }
    return true;
}

// 0x0000bfd0
bool CCustomModels::VerifyTxd(const char* filename, DWORD hash)
{
    CTxdFile file;
    if (!file.LoadFile(filename))
    {
        g_pChat->AddInfoMessage(g_customTxdVerifyError, hash, file.error);
        return false;
    }
    if (file.textureCount > 1024)
    {
        g_pChat->AddInfoMessage(g_customTxdCountError, hash, (DWORD)file.textureCount);
        return false;
    }
    return true;
}

// 0x0000dbd0
void CCustomModels::FinishDownload(CustomModelDownload* download)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x222);
    BYTE* record = download->index >= *(DWORD*)(nativeState + 4) ? 0 : (*(BYTE***)nativeState)[download->index];
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
    }
    if (download->downloaded != download->total)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customDownloadSizeError, download->hash, download->downloaded, download->total);
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 100, 0);
        *(DWORD*)(nativeState + 0x213) = 2;
        return;
    }
    if (download->crc != download->hash)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customDownloadCrcError, download->hash, download->crc);
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 101, 0);
        *(DWORD*)(nativeState + 0x213) = 2;
        return;
    }
    char destination[264];
    if (download->type == 1)
    {
        if (!VerifyDff(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record[6] = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 102, 0);
            *(DWORD*)(nativeState + 0x213) = 2;
            return;
        }
    }
    else if (download->type == 2)
    {
        if (!VerifyTxd(download->temporaryPath, download->hash))
        {
            DeleteFileA(download->temporaryPath);
            record[6] = 1;
            if (g_renderDownloadWindow)
                g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 103, 0);
            *(DWORD*)(nativeState + 0x213) = 2;
            return;
        }
    }
    else
    {
        DeleteFileA(download->temporaryPath);
        record[6] = 1;
        if (g_renderDownloadWindow)
            g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, 104, 0);
        *(DWORD*)(nativeState + 0x213) = 2;
        return;
    }
    if (download->type == 1)
        _snprintf(destination, 260, g_customDffCachePattern, (char*)this + 9, download->hash);
    else if (download->type == 2)
        _snprintf(destination, 260, g_customTxdCachePattern, (char*)this + 9, download->hash);
    MoveFileA(download->temporaryPath, destination);
    if (download->type == 1)
        record[0] = 1;
    else if (download->type == 2)
        record[1] = 1;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 4, download->downloaded, 0, -1, 0);
    *(DWORD*)(nativeState + 0x213) = 2;
}
// 0x0000c7e0
int CCustomModels::FindResourceIndex(BYTE type, DWORD hash)
{
    DWORD count = *(DWORD*)(nativeState + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* record = (BYTE*)GetRecord(i);
        if (!record)
            continue;
        if ((type == 1 && *(DWORD*)(record + 0x46) == hash) || (type == 2 && *(DWORD*)(record + 0x4a) == hash))
            return (int)i;
    }
    return -1;
}

// 0x0000c830
bool CCustomModels::FillDownloadInfo(BYTE type, DWORD hash, CustomModelDownload* download)
{
    int index = FindResourceIndex(type, hash);
    if (index < 0)
        return false;
    BYTE* record = (BYTE*)GetRecord(index);
    memset(download, 0, 0x11e);
    download->index = index;
    download->type = type;
    download->downloaded = 0;
    download->crc = 0;
    if (type == 1)
    {
        download->hash = *(DWORD*)(record + 0x46);
        download->total = *(DWORD*)(record + 0x4e);
    }
    else if (type == 2)
    {
        download->hash = *(DWORD*)(record + 0x4a);
        download->total = *(DWORD*)(record + 0x52);
    }
    _snprintf(download->temporaryPath, 260, g_customTemporaryPathPattern, (char*)this + 9, index, download->hash);
    return true;
}

// 0x0000bc30
void CCustomModels::WriteDownload(CustomModelDownload* download, const void* data, DWORD length)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x222);
    if (!download->file)
        return;
    download->crc = CustomModelCrc(download->crc, data, length);
    fwrite(data, 1, length, (FILE*)download->file);
    download->downloaded += length;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 1, download->downloaded, 0, -1, 0);
}

// 0x0000c760
void CCustomModels::AbortDownload(CustomModelDownload* download, int error, const char* detail)
{
    if (!download)
        download = (CustomModelDownload*)(nativeState + 0x222);
    if (download->file)
    {
        fclose((FILE*)download->file);
        download->file = 0;
        DeleteFileA(download->temporaryPath);
    }
    DWORD index = download->index;
    if (index < *(DWORD*)(nativeState + 4))
    {
        BYTE* record = (*(BYTE***)nativeState)[index];
        if (record)
            record[6] = 1;
    }
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(download->type, download->hash, 3, download->downloaded, 0, error, detail);
    *(DWORD*)(nativeState + 0x213) = 2;
}

// 0x0000d1c0
BOOL CCustomModels::BeginDirectDownload(BYTE type, DWORD hash)
{
    if (!FillDownloadInfo(type, hash, (CustomModelDownload*)(nativeState + 0x222)))
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_customFillDownloadError, hash);
        return FALSE;
    }
    *(DWORD*)(nativeState + 0x1340) = 0;
    ((CustomModelDownload*)(nativeState + 0x222))->file = fopen(((CustomModelDownload*)(nativeState + 0x222))->temporaryPath, g_customDownloadWriteMode);
    if (!((CustomModelDownload*)(nativeState + 0x222))->file)
        return FALSE;
    if (g_renderDownloadWindow)
        g_renderDownloadWindow->UpdateRecord(((CustomModelDownload*)(nativeState + 0x222))->type, ((CustomModelDownload*)(nativeState + 0x222))->hash, 0, 0, ((CustomModelDownload*)(nativeState + 0x222))->total, -1, 0);
    *(DWORD*)(nativeState + 0x213) = 1;
    return TRUE;
}

// 0x0000bca0
int CCustomModels::FindWorkerByFile(void* file)
{
    for (int i = 0; i != 6; ++i)
        if (*(void**)(nativeState + 0x1457 + i * 0x230) == file)
            return i;
    return -1;
}

// 0x0000bcd0
DWORD __cdecl CustomModelDownloadWrite(void* data, DWORD size, DWORD count, void* download)
{
    CCustomModels* manager = g_customDownloadManager;
    if (manager && download)
        manager->WriteDownload((CustomModelDownload*)download, data, size * count);
    return size * count;
}

// 0x0000c8e0
int CCustomModels::CountMissingResources()
{
    if (!nativeState[0x21f])
        return -1;
    DWORD count = *(DWORD*)(nativeState + 4);
    DWORD i = 0, missing = 0;
    for (; i != count; ++i)
    {
        BYTE* record = (BYTE*)GetRecord(i);
        if (!record || record[6])
            continue;
        if (record[7] == 1 || (record[7] == 2 && (*(DWORD*)(record + 8) == *(DWORD*)(nativeState + 0x217) || *(DWORD*)(record + 8) == 0xffffffff)))
            if (!record[0] || !record[1])
                ++missing;
    }
    return (int)missing;
}
// Cache mutation and manifest completion stay with the same manager class.
// 0x0000c100
BOOL CCustomModels::DeleteCachedDff(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, g_customDeleteDffPattern, (char*)this + 9, hash);
    return DeleteFileA(path);
}

// 0x0000c140
BOOL CCustomModels::DeleteCachedTxd(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, g_customDeleteTxdPattern, (char*)this + 9, hash);
    return DeleteFileA(path);
}

// 0x0000c180
BOOL CCustomModels::DeleteTemporaryFile(const char* filename)
{
    char path[264];
    _snprintf(path, 260, g_customDeleteTempPattern, (char*)this + 9, filename);
    return DeleteFileA(path);
}

// 0x0000ca40
bool CCustomModels::HasResourceHash(DWORD hash)
{
    if (!nativeState[0x21f])
        return true;
    int count = *(int*)(nativeState + 4);
    for (int i = 0; i < count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && (*(DWORD*)(entry + 0x46) == hash || *(DWORD*)(entry + 0x4a) == hash))
            return true;
    }
    return false;
}

// 0x0000ca90
void CCustomModels::PurgeUnusedCache()
{
    char temp[264], dff[264], txd[264];
    const char* directory = (char*)this + 9;
    _snprintf(temp, 260, g_customFindTempPattern, directory);
    _snprintf(dff, 260, g_customFindDffPattern, directory);
    _snprintf(txd, 260, g_customFindTxdPattern, directory);
    WIN32_FIND_DATAA file;
    HANDLE search = FindFirstFileA(temp, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                DeleteTemporaryFile(file.cFileName);
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
    search = FindFirstFileA(dff, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                DWORD hash = ParseCacheHash(file.cFileName);
                if (hash && !HasResourceHash(hash))
                    DeleteCachedDff(hash);
            }
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
    search = FindFirstFileA(txd, &file);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(file.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                DWORD hash = ParseCacheHash(file.cFileName);
                if (hash && !HasResourceHash(hash))
                    DeleteCachedTxd(hash);
            }
        }
        while (FindNextFileA(search, &file));
        FindClose(search);
    }
}

// 0x0000cbf0
void CCustomModels::RefreshCachedResources()
{
    if (!nativeState[0x21f])
        return;
    DWORD count = *(DWORD*)(nativeState + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)GetRecord(index);
            if (entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(nativeState + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff)))
            {
                if (!entry[0] && IsDffCached(*(DWORD*)(entry + 0x46)))
                    entry[0] = 1;
                if (!entry[1] && IsTxdCached(*(DWORD*)(entry + 0x4a)))
                    entry[1] = 1;
            }
            count = *(DWORD*)(nativeState + 4);
        }
        while (++index != count);
    PurgeUnusedCache();
}

// 0x0000d030
void CCustomModels::SetExpectedRecordCount(DWORD count)
{
    *(DWORD*)(nativeState + 0x21b) = count;
    if (*(DWORD*)(nativeState + 4) == count)
    {
        nativeState[0x21f] = 1;
        RefreshCachedResources();
        if (!*(DWORD*)(nativeState + 0x213))
            *(DWORD*)(nativeState + 0x213) = 2;
    }
}

// 0x0000bb10
bool CCustomModels::IsDffCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, g_customDffCachePattern, (char*)this + 9, hash);
    if (GameFileExists(path))
        return true;
    _snprintf(path, 260, g_customDffCachePattern, (char*)this + 0x10e, hash);
    return GameFileExists(path) ? true : false;
}

// 0x0000bba0
bool CCustomModels::IsTxdCached(DWORD hash)
{
    char path[264];
    _snprintf(path, 260, g_customTxdCachePattern, (char*)this + 9, hash);
    if (GameFileExists(path))
        return true;
    _snprintf(path, 260, g_customTxdCachePattern, (char*)this + 0x10e, hash);
    return GameFileExists(path) ? true : false;
}

// 0x0000bd40
bool CCustomModels::PauseReadyWorker()
{
    BYTE* state = (BYTE*)this;
    if (!state[0x1344])
        return false;
    int i = 0;
    BYTE* worker = nativeState + 0x1349;
    for (; i < 6; ++i, worker += 0x230)
    {
        BYTE active = worker[2];
        if (active && !worker[0])
        {
            BYTE paused = worker[1];
            if (!paused)
            {
                nativeState[0x134a + i * 0x230] = 1;
                return true;
            }
        }
    }
    return false;
}

// 0x0000bde0
int CCustomModels::CountReadyWorkers()
{
    BYTE* state = (BYTE*)this;
    int count = 0;
    for (int i = 0; i < 6; ++i)
    {
        BYTE* worker = state + 0x1349 + i * 0x230;
        if (worker[2] && !worker[0] && !worker[1])
            ++count;
    }
    return count;
}

// 0x0000c6e0
bool CCustomModels::IsDffRequested(DWORD hash)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(DWORD*)(entry + 0x46) == hash && entry[4])
            return true;
    }
    return false;
}

// 0x0000c720
bool CCustomModels::IsTxdRequested(DWORD hash)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(DWORD*)(entry + 0x4a) == hash && entry[5])
            return true;
    }
    return false;
}

// 0x0000d270
BOOL CCustomModels::RequestResource(DWORD index, BYTE type, DWORD hash, DWORD size)
{
    (void)index;
    (void)size;
    if (!g_pNetGame)
        return FALSE;
    if (!*(DWORD*)(g_renderDownloadWindow->nativeState + 0x30))
        g_renderDownloadWindow->Show(MarkResourceRequests());
    RakNet::BitStream stream;
    stream.Write(hash);
    if (type == 1)
        ((CNetGame*)g_pNetGame)->GetRakClient()->RPC(&g_customRequestDffRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    else if (type == 2)
        ((CNetGame*)g_pNetGame)->GetRakClient()->RPC(&g_customRequestTxdRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    *(DWORD*)((BYTE*)this + 0x213) = 1;
    PauseReadyWorker();
    return TRUE;
}

// 0x0000d390
void CCustomModels::Process()
{
    BYTE* state = (BYTE*)this;
    if (*(DWORD*)(state + 0x213) != 2 || state[0x220] || !state[0x21f])
        return;
    if (state[0x1344] && !CountReadyWorkers())
        return;
    DWORD count = *(DWORD*)(state + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = index < count ? (*(BYTE***)state)[index] : 0;
            if (entry && entry[6] != 1 && (entry[7] == 1 || (entry[7] == 2 && (*(DWORD*)(entry + 8) == *(DWORD*)(state + 0x217) || *(DWORD*)(entry + 8) == 0xffffffff))))
            {
                if (!entry[0])
                {
                    if (IsDffCached(*(DWORD*)(entry + 0x46)))
                        entry[0] = 1;
                    else if (!IsDffRequested(*(DWORD*)(entry + 0x46)))
                    {
                        RequestResource(index, 1, *(DWORD*)(entry + 0x46), *(DWORD*)(entry + 0x4e));
                        entry[4] = 1;
                        return;
                    }
                }
                if (!entry[1])
                {
                    if (IsTxdCached(*(DWORD*)(entry + 0x4a)))
                        entry[1] = 1;
                    else if (!IsTxdRequested(*(DWORD*)(entry + 0x4a)))
                    {
                        RequestResource(index, 2, *(DWORD*)(entry + 0x4a), *(DWORD*)(entry + 0x52));
                        entry[5] = 1;
                        return;
                    }
                }
            }
            count = *(DWORD*)(state + 4);
        }
        while (++index != count);
    if (state[0x21f] && MarkResourceRequests() <= 0)
    {
        state[0x220] = 1;
        RakNet::BitStream stream;
        stream.Write(true);
        if (g_pNetGame)
            (*(RakClientInterface**)(((CNetGame*)g_pNetGame)->nativeState + 0x2c))->RPC(&g_customRequestsCompleteRpc, &stream, (PacketPriority)1, (PacketReliability)9, 0, false);
    }
}

// 0x000b5900
BOOL GameFileExists(const char* path)
{
    struct _stat state;
    return _stat(path, &state) == 0;
}

// 0x0000c1c0
BOOL CCustomModels::LoadPedModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 9, dffHash);
    if (!GameFileExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 0x10e, dffHash);
        if (!GameFileExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 9, txdHash);
    if (!GameFileExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 0x10e, txdHash);
        if (!GameFileExists(txd))
            return FALSE;
    }
    if (!GameRegisterCustomPed(base, model, name, dff, txd))
        return FALSE;
    return TRUE;
}

// 0x0000c2e0
BOOL CCustomModels::LoadObjectModel(DWORD base, DWORD model, DWORD dffHash, DWORD txdHash)
{
    char name[28], txd[264], dff[264];
    sprintf(name, "%X", txdHash);
    sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 9, dffHash);
    if (!GameFileExists(dff))
    {
        sprintf(dff, "%s\\0x%X.dff", (char*)nativeState + 0x10e, dffHash);
        if (!GameFileExists(dff))
            return FALSE;
    }
    sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 9, txdHash);
    if (!GameFileExists(txd))
    {
        sprintf(txd, "%s\\0x%X.txd", (char*)nativeState + 0x10e, txdHash);
        if (!GameFileExists(txd))
            return FALSE;
    }
    if (!GameRegisterCustomObject(base, model, name, dff, txd))
        return FALSE;
    return TRUE;
}

// 0x000b19c0
void* GameRwStreamOpen(int streamType, int access, const void* data)
{
    void* result = 0;
    // GTA SA virtual addresses; every version other than 1 uses the EU path.
    DWORD target = g_gameVersion == 1 ? 0x7ecef0 : 0x7ecf30;
    // clang-format off
    __asm {
        push data
        push access
        push streamType
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1a00
BOOL GameRwStreamClose(void* stream, void* data)
{
    BOOL result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ece20 : 0x7ece60;
    // clang-format off
    __asm {
        push data
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1a80
BOOL GameRwFindChunk(void* stream, DWORD chunkType, DWORD* chunkLength, DWORD* version)
{
    BOOL result = 0;
    DWORD target = g_gameVersion == 1 ? 0x7ed2d0 : 0x7ed310;
    // clang-format off
    __asm {
        push version
        push chunkLength
        push chunkType
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
        pop eax
        pop eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1ad0
void* GameRwReadClump(void* stream)
{
    void* result = 0;
    DWORD target = g_gameVersion == 1 ? 0x74b420 : 0x74b470;
    // clang-format off
    __asm {
        push stream
        mov eax, target
        call eax
        mov result, eax
        pop eax
    }
    // clang-format on
    return result;
}

// 0x000b1ba0
DWORD GameLoadAtomicStream(void* stream, int model)
{
    DWORD result;
    // clang-format off
    __asm {
        push model
        push stream
        mov edx, 0x5371f0
        call edx
        movzx edx, al
        mov result, edx
        pop edx
        pop edx
    }
    // clang-format on
    return result;
}

// 0x000b1b10
void* GameLoadPedDff(const char* path)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return 0;
    // GTA SA virtual address, restored to the native fixed byte, not a snapshot
    UnFuck((BYTE*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    if (GameRwFindChunk(stream, 0x10, 0, 0))
    {
        void* clump = GameRwReadClump(stream);
        GameRwStreamClose(stream, 0);
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
        return clump;
    }
    GameRwStreamClose(stream, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return 0;
}

// 0x000b1bc0
BOOL GameLoadObjectDff(const char* path, int model)
{
    void* stream = GameRwStreamOpen(2, 1, path);
    if (!stream)
        return FALSE;
    UnFuck((BYTE*)0x41b1d0, 1);
    *(BYTE*)0x41b1d0 = 0xc3;
    g_gameCustomStreamRead = true;
    if (!GameLoadAtomicStream(stream, model))
    {
        // Native failure leaves the stream open.
        *(BYTE*)0x41b1d0 = 0x64;
        g_gameCustomStreamRead = false;
        return FALSE;
    }
    GameRwStreamClose(stream, 0);
    GameSetModelField8(model, 0);
    *(BYTE*)0x41b1d0 = 0x64;
    g_gameCustomStreamRead = false;
    return TRUE;
}

// 0x0000cdf0
DWORD CCustomModels::GetObjectTextureHash(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return *(DWORD*)(entry + 0x4a);
    }
    return 0;
}

// 0x0000cf00
BYTE CCustomModels::GetObjectFirstHour(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return entry[0x56];
    }
    return 0;
}

// 0x0000cf40
BYTE CCustomModels::GetObjectLastHour(int model)
{
    BYTE* state = (BYTE*)this;
    DWORD count = *(DWORD*)(state + 4);
    for (DWORD i = 0; i != count; ++i)
    {
        BYTE* entry = (BYTE*)GetRecord(i);
        if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
            return entry[0x57];
    }
    return 0;
}

// 0x0000c430
DWORD CCustomModels::GetCount()
{
    return *(DWORD*)(nativeState + 4);
}

// 0x0000c410
__forceinline void* CCustomModels::GetRecord(DWORD index)
{
    if (index >= *(DWORD*)(nativeState + 4))
        return 0;
    return (*(void***)nativeState)[index];
}

// 0x0000c400
CCustomModels* CCustomModels::InitializeRecordStorage()
{
    *(void***)nativeState = 0;
    *(DWORD*)(nativeState + 4) = 0;
    return this;
}

// 0x0000cdb0
DWORD CCustomModels::GetObjectDffHash(int model)
{
    DWORD count = *(DWORD*)(nativeState + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = index < count ? (*(BYTE***)nativeState)[index] : 0;
            if (entry && *(int*)(entry + 0x10) == model && entry[7] == 2)
                return *(DWORD*)(entry + 0x46);
        }
        while (++index != count);
    return 0;
}

// 0x0000cd50
void CCustomModels::ProcessDelayedReleases()
{
    DWORD count = *(DWORD*)(nativeState + 4), index = 0;
    if (count)
        do
        {
            BYTE* entry = (BYTE*)GetRecord(index);
            if (entry[0x58] && entry[0x59])
            {
                DWORD delay = *(DWORD*)(entry + 0x5a);
                if (!delay)
                {
                    GameCleanupModelAndTxd(*(int*)(entry + 0x10));
                    entry[0x59] = 0;
                    entry[0x58] = 0;
                }
                else
                    *(DWORD*)(entry + 0x5a) = delay - 1;
            }
            count = *(DWORD*)(nativeState + 4);
        }
        while (++index != count);
}

// 0x0000cf90
void CCustomModels::ClearRecordStorage()
{
    ResizeRecords(0);
}

// 0x0000beb0
DWORD CCustomModels::CountEnabledActiveWorkers()
{
    CustomModelWorker* workers = (CustomModelWorker*)(nativeState + 0x1345);
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].active)
            ++count;
    return count;
}

// 0x0000bf40
DWORD CCustomModels::CountEnabledPausedWorkers()
{
    CustomModelWorker* workers = (CustomModelWorker*)(nativeState + 0x1345);
    DWORD count = 0;
    for (int i = 0; i < 6; ++i)
        if (workers[i].enabled && workers[i].paused)
            ++count;
    return count;
}
