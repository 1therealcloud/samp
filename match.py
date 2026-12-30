# makes the built files identical to the released ones: puts the original
# link time, guid and checksum into them and compares the sha256.
# the linux files have none of these, only the sha256 is compared
import hashlib, os, re, struct, time

# file: sha256, link time, pdb guid + age, checksum, delphi resource time
FILES = {
    # 0.3.DL-R1
    'main/saco/Release/samp.dll': ('bccdb297464bd382625635be25585df07a8fa6668bc0015650708e3eb4ffcd4b',
        0x5a6a3130, '3e541b0ae18bff449a653704a9ae82b401000000', 0x16981b),
    'main/server/Release/samp-server.exe': ('96e3a6a41c8e84adfd633a5292ca2a8c3fd474ded022d85e79796f86caab6a4a',
        0x5a6a4f79),
    'main/bot/Release/samp-npc.exe': ('08f272219f73cb1884d3ac58fd3ff1cd1b0f66f4376ecf0a47edc55ec2fdb326',
        0x5a6a3969),
    'main/server/samp03svr': ('4dbdf92a7648f12d98084e665ef4c1a4b39c5dda1c81ea4674e4679ea3c50331',),
    'main/bot/samp-npc': ('50f43aa78e92478ef211fa6bee87c01e94769354b28b0d9729301307109a4ea7',),
    # kdff 0.25b
    'main/dff/Release/kdff.exe': ('21e45c73b1fe44ec60065ff9317162f6646bee6b0bc159c23ced62e6c662fe33',
        0x5c61a149, '6cf6cff8fe5e3846bd48c965e826ce9101000000'),
    'main/dff/DffFormatDll/Release/kdff.dll': ('737063985ff00bc0d22ff3beaf090481b588b035758aed1b9a4f59a742933b66',
        0x5c05fe77, '7b9f07c411bbcf49a44931870203874805000000'),
    'main/dff/Project1/Project1.exe': ('8cdac3730d491fbca5d82a18934fb029838cc9f8078a4f4b228a924ea8b7588c',
        0x2a425e19, '', 0, 0x4d846d3a),
    # 0.3.7-R5 client, R3 server and npc
    'main037/saco/Release/samp.dll': ('b72b5dbe725f81864ca3f78bc7063bda56cc05fc7188af822fa7a754432553a2',
        0x6372c39e, '2eb2d20d44e6cd40affe4829ed551a1001000000', 0x12ba34),
    'main037/server/Release/samp-server.exe': ('d58a6ba9d0fd6939fec50353468ac5612c345c1be0247752a77a39f988ef41d4',
        0x5c9eca39),
    'main037/bot/Release/samp-npc.exe': ('a6d912e93d0b3569bd228106e678c46227c90faf360b6fee24b9027b021605e7',
        0x559b26e5),
    'main037/server/samp03svr': ('32f434088782dcfea20a2535bddf39cdb55aae5a94254ae876798dd0d0235279',),
    'main037/bot/samp-npc': ('c4826bc9cf2d469cd8aace81609e9fa0e9abe0a02edcb272306206f82ab911d0',),
}


def match(path, sha, link=0, guid='', checksum=0, res=0):
    d = open(path, 'rb').read()
    if not link:
        return 'OK' if hashlib.sha256(d).hexdigest() == sha else 'DIFFERENT'
    pe = struct.unpack_from('<I', d, 60)[0]
    old = b''
    if guid:
        guid = bytes.fromhex(guid)
        i = d.index(b'RSDS') + 4
        old = d[i:i + 16]
        d = d.replace(d[i:i + 20], guid)
    if res:     # delphi writes it into every resource directory
        i = struct.unpack_from('<I', d, d.index(b'.rsrc\0') + 20)[0]
        d = d.replace(d[i + 4:i + 8], struct.pack('<I', res))
    if checksum:
        d = d[:pe + 88] + struct.pack('<I', checksum) + d[pe + 92:]
    d = d.replace(d[pe + 8:pe + 12], struct.pack('<I', link))
    if hashlib.sha256(d).hexdigest() != sha:
        return 'DIFFERENT'

    folder = os.path.dirname(path)
    for f in os.listdir(folder):
        f = os.path.join(folder, f)
        s = new = open(f, 'rb').read() if f.lower().endswith(('.pdb', '.map')) else b''
        if f.lower().endswith('.map'):
            text = 'Timestamp is %08x (%s)' % (link, time.ctime(link))
            new = re.sub(rb'Timestamp is \w+ \(.*?\)', text.encode(), s, count=1)
        elif old and old in s:
            # the header (time, age, guid) and the age in the dbi stream, old pages may keep a copy
            new = re.sub(rb'(?s).{8}' + re.escape(old), lambda m: struct.pack('<I', link) + guid[16:] + guid[:16], s)
            new = re.sub(rb'(?s)(\xff{4}\x77\x09\x31\x01).{4}', lambda m: m[1] + guid[16:], new)
        if new != s:
            open(f, 'wb').write(new)
    open(path, 'wb').write(d)
    return 'OK'


for name, data in FILES.items():
    path = os.path.join(os.path.dirname(os.path.abspath(__file__)), name)
    print('%-10s' % (match(path, *data) if os.path.isfile(path) else 'not built'), name)
