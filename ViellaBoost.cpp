// VIELLA FPS BOOST + CROSSHAIR - by viella aka dhamar from yk
// GTA SA 1.0 US + SA-MP 0.3.7 R1. Build sebagai DLL x86, ekstensi .asi
#include <windows.h>
#include <d3d9.h>
#include <stdio.h>
#include <ctype.h>

// ---------- daftar setting ----------
enum { BOOST_ALL, SHADOW, CLOUD, CORONA, REFLECT, BIRD, GRASS, POSTFX, LOD, STREAM,
       NOLIMIT, FPSHUD, CH_ON, CH_SIZE, CH_GAP, CH_THICK, CH_DOT, CH_OUT, CH_COLOR, COUNT };

struct Item { const char* name; const char* key; int val, lo, hi, step; };
static Item it[COUNT] = {
 {"BOOST SEMUA","boost",0,0,1,1},       {"MATIKAN BAYANGAN","shadow",0,0,1,1},
 {"MATIKAN AWAN","cloud",0,0,1,1},      {"MATIKAN CORONA","corona",0,0,1,1},
 {"MATIKAN REFLEKSI","reflect",0,0,1,1},{"MATIKAN BURUNG","bird",0,0,1,1},
 {"MATIKAN RUMPUT","grass",0,0,1,1},    {"MATIKAN POSTFX","postfx",0,0,1,1},
 {"JARAK LOD PERSEN","lod",100,50,150,10},
 {"MEMORI STREAM MB","stream",256,128,512,64},
 {"LEPAS FRAME LIMITER","nolimit",0,0,1,1},
 {"TAMPILKAN FPS","fpshud",1,0,1,1},
 {"CROSSHAIR VIELLA","ch",1,0,1,1},
 {"UKURAN","size",6,1,30,1},            {"JARAK TENGAH","gap",3,0,20,1},
 {"KETEBALAN","thick",2,1,6,1},         {"TITIK TENGAH","dot",1,0,1,1},
 {"GARIS TEPI","outline",1,0,1,1},      {"WARNA","color",0,0,4,1},
};
static const DWORD colors[5] = {0xFF00FFC8,0xFF39FF14,0xFFFFFFFF,0xFFFFEA00,0xFFFF2BD6};
static const char* colorName[5] = {"CYAN","HIJAU","PUTIH","KUNING","MAGENTA"};

// ---------- patch memori ----------
static void Write(DWORD addr, const void* data, size_t n) {
    DWORD old;
    VirtualProtect((void*)addr, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void*)addr, data, n);
    VirtualProtect((void*)addr, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void*)addr, n);
}
struct Patch { DWORD addr; BYTE orig; bool on; };
static void Set(Patch& p, bool on) {          // RET di awal fungsi = fungsi dilewati
    if (on == p.on) return;
    if (on) { p.orig = *(BYTE*)p.addr; BYTE ret = 0xC3; Write(p.addr, &ret, 1); }
    else Write(p.addr, &p.orig, 1);
    p.on = on;
}
static Patch pShadow[2] = {{0x708300},{0x70A960}};
static Patch pCloud{0x713950}, pCorona{0x6FAEC0}, pReflect{0x6FB630},
             pBird{0x712810}, pGrass{0x5DBAE0}, pPost{0x7046E0}, pCross{0x58E020};

static float origLod; static DWORD origStream; static BYTE origLimiter;

static void Apply() {
    Set(pShadow[0], it[SHADOW].val); Set(pShadow[1], it[SHADOW].val);
    Set(pCloud, it[CLOUD].val);   Set(pCorona, it[CORONA].val);
    Set(pReflect, it[REFLECT].val); Set(pBird, it[BIRD].val);
    Set(pGrass, it[GRASS].val);   Set(pPost, it[POSTFX].val);
    *(float*)0x8CD800 = origLod * it[LOD].val / 100.0f;
    *(DWORD*)0x8A5A80 = it[STREAM].val == 256 ? origStream : (DWORD)it[STREAM].val << 20;
}

// ---------- config ----------
static const char* INI = ".\\ViellaBoost.ini";
static void Load() {
    for (int i = 0; i < COUNT; i++) {
        int v = GetPrivateProfileIntA("viella", it[i].key, it[i].val, INI);
        it[i].val = v < it[i].lo ? it[i].lo : v > it[i].hi ? it[i].hi : v;
    }
}
static void Save() {
    char b[16];
    for (int i = 0; i < COUNT; i++) {
        sprintf(b, "%d", it[i].val);
        WritePrivateProfileStringA("viella", it[i].key, b, INI);
    }
}

// ---------- gambar ----------
struct Vtx { float x, y, z, w; DWORD c; };
static void Box(IDirect3DDevice9* d, float x, float y, float w, float h, DWORD c) {
    x -= 0.5f; y -= 0.5f;
    Vtx v[4] = {{x,y,0,1,c},{x+w,y,0,1,c},{x,y+h,0,1,c},{x+w,y+h,0,1,c}};
    d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vtx));
}
// font 5x7 bawaan, tidak butuh d3dx
static const unsigned long long NUM[10] = {
 0x3E5149453E,0x00427F4000,0x4261514946,0x2141454B31,0x1814127F10,
 0x2745454539,0x3C4A494930,0x0171090503,0x3649494936,0x064949291E};
static const unsigned long long ABC[26] = {
 0x7E1111117E,0x7F49494936,0x3E41414122,0x7F4141221C,0x7F49494941,0x7F09090901,
 0x3E4149497A,0x7F0808087F,0x00417F4100,0x2040413F01,0x7F08142241,0x7F40404040,
 0x7F020C027F,0x7F0408107F,0x3E4141413E,0x7F09090906,0x3E4151215E,0x7F09192946,
 0x4649494931,0x01017F0101,0x3F4040403F,0x1F2040201F,0x3F4038403F,0x6314081463,
 0x0708700807,0x6151494543};
static void Text(IDirect3DDevice9* d, float x, float y, const char* s, DWORD c, float px = 2) {
    for (; *s; s++, x += 6 * px) {
        char ch = (char)toupper((unsigned char)*s);
        unsigned long long g = 0;
        if (ch >= '0' && ch <= '9') g = NUM[ch - '0'];
        else if (ch >= 'A' && ch <= 'Z') g = ABC[ch - 'A'];
        else if (ch == ':') g = 0x0036360000;
        else if (ch == '-') g = 0x0808080808;
        else if (ch == '<') g = 0x0814224100;
        else if (ch == '>') g = 0x0041221408;
        for (int col = 0; col < 5; col++)
            for (int row = 0; row < 7; row++)
                if ((g >> ((4 - col) * 8 + row)) & 1) Box(d, x + col*px, y + row*px, px, px, c);
    }
}

// mode kamera membidik senjata biasa; sniper/RPG/kamera tetap pakai bawaan
static bool Aiming() {
    BYTE idx = *(BYTE*)(0xB6F028 + 0x59);
    if (idx > 2) return false;
    short m = *(short*)(0xB6F028 + 0x174 + idx * 0x238 + 0x0C);
    return m == 53 || m == 55 || m == 65;
}
static void Crosshair(IDirect3DDevice9* d) {
    D3DVIEWPORT9 vp; d->GetViewport(&vp);
    float cx = (float)(int)(vp.Width  * *(float*)0xB6EC14);
    float cy = (float)(int)(vp.Height * *(float*)0xB6EC10);
    float s = (float)it[CH_SIZE].val, g = (float)it[CH_GAP].val, t = (float)it[CH_THICK].val;
    float h = (float)(it[CH_THICK].val / 2);
    float r[5][4] = {
        {cx-g-h-s, cy-h, s, t}, {cx+g+t-h, cy-h, s, t},   // kiri, kanan
        {cx-h, cy-g-h-s, t, s}, {cx-h, cy+g+t-h, t, s},   // atas, bawah
        {cx-h, cy-h, t, t}};                              // titik
    int n = it[CH_DOT].val ? 5 : 4;
    if (it[CH_OUT].val)
        for (int i = 0; i < n; i++) Box(d, r[i][0]-1, r[i][1]-1, r[i][2]+2, r[i][3]+2, 0xE6000000);
    for (int i = 0; i < n; i++) Box(d, r[i][0], r[i][1], r[i][2], r[i][3], colors[it[CH_COLOR].val]);
}

// ---------- menu ----------
static bool menuOpen; static int sel;
static bool Pressed(int vk) {
    static bool prev[256];
    bool down = (GetAsyncKeyState(vk) & 0x8000) != 0;
    bool hit = down && !prev[vk];
    prev[vk] = down;
    return hit;
}
static void Input() {
    DWORD pid = 0; GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    if (pid != GetCurrentProcessId()) return;
    if (Pressed('P') && (GetAsyncKeyState(VK_MENU) & 0x8000)) { menuOpen = !menuOpen; if (!menuOpen) Save(); }
    if (!menuOpen) return;
    if (Pressed(VK_UP))   sel = (sel + COUNT - 1) % COUNT;
    if (Pressed(VK_DOWN)) sel = (sel + 1) % COUNT;
    int dir = (Pressed(VK_RIGHT) ? 1 : 0) - (Pressed(VK_LEFT) ? 1 : 0);
    if (!dir) return;
    Item& i = it[sel];
    int v = i.val + dir * i.step;
    i.val = v < i.lo ? i.lo : v > i.hi ? i.hi : v;
    if (sel == BOOST_ALL) {
        for (int k = SHADOW; k <= POSTFX; k++) it[k].val = i.val;
        it[LOD].val = i.val ? 70 : 100;
        it[STREAM].val = i.val ? 512 : 256;
    }
    if (sel == NOLIMIT) *(BYTE*)0xBA6794 = i.val ? 0 : origLimiter;
}
static void Menu(IDirect3DDevice9* d) {
    float x = 30, y = 120, w = 380;
    Box(d, x, y, w, 62 + COUNT * 20, 0xE60B0F14);
    Box(d, x, y, w, 3, 0xFF00FFC8);
    Text(d, x+12, y+12, "VIELLA FPS BOOST", 0xFF00FFC8, 3);
    Text(d, x+12, y+38, "BY VIELLA AKA DHAMAR FROM YK", 0xFF8A98A8);
    for (int i = 0; i < COUNT; i++) {
        float ry = y + 58 + i * 20;
        if (i == sel) Box(d, x+4, ry-3, w-8, 20, 0x5500FFC8);
        Text(d, x+12, ry, it[i].name, 0xFFFFFFFF);
        char b[20];
        if (i == CH_COLOR) sprintf(b, "%s", colorName[it[i].val]);
        else if (it[i].hi == 1) sprintf(b, "%s", it[i].val ? "ON" : "OFF");
        else sprintf(b, "< %d >", it[i].val);
        Text(d, x+270, ry, b, i == CH_COLOR ? colors[it[i].val] : it[i].val ? 0xFF00FFC8 : 0xFF707A88);
    }
}

// ---------- hook D3D9 ----------
typedef HRESULT (__stdcall *EndScene_t)(IDirect3DDevice9*);
typedef HRESULT (__stdcall *Reset_t)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
static EndScene_t oEndScene; static Reset_t oReset;
static IDirect3DStateBlock9* block;

static HRESULT __stdcall hkEndScene(IDirect3DDevice9* d) {
    static bool init;
    if (*(DWORD*)0xC8D4C0 != 9) return oEndScene(d);   // tunggu masuk game
    if (!init) {
        origLod = *(float*)0x8CD800; origStream = *(DWORD*)0x8A5A80;
        origLimiter = *(BYTE*)0xBA6794;
        Load();
        if (it[NOLIMIT].val) *(BYTE*)0xBA6794 = 0;
        init = true;
    }
    Input(); Apply();
    bool custom = it[CH_ON].val && Aiming();
    Set(pCross, custom);

    static int frames, fps; static DWORD last;
    frames++;
    if (GetTickCount() - last >= 1000) { fps = frames; frames = 0; last = GetTickCount(); }

    if (!block) d->CreateStateBlock(D3DSBT_ALL, &block);
    if (block) {
        block->Capture();
        d->SetVertexShader(NULL); d->SetPixelShader(NULL);
        d->SetTexture(0, NULL);
        d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE);
        d->SetRenderState(D3DRS_ZENABLE, FALSE);
        d->SetRenderState(D3DRS_FOGENABLE, FALSE);
        d->SetRenderState(D3DRS_LIGHTING, FALSE);
        d->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        d->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        d->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        d->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        d->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
        d->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
        d->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        if (custom) Crosshair(d);
        if (it[FPSHUD].val) { char b[16]; sprintf(b, "FPS: %d", fps); Text(d, 10, 10, b, 0xFF00FFC8); }
        if (menuOpen) Menu(d);
        block->Apply();
    }
    return oEndScene(d);
}
static HRESULT __stdcall hkReset(IDirect3DDevice9* d, D3DPRESENT_PARAMETERS* pp) {
    if (block) { block->Release(); block = NULL; }
    return oReset(d, pp);
}

static DWORD WINAPI Init(LPVOID) {
    if (*(DWORD*)0x82457C != 0x94BF) return 0;          // hanya GTA SA 1.0 US
    while (!*(IDirect3DDevice9**)0xC97C28 || *(DWORD*)0xC8D4C0 != 9) Sleep(200);
    Sleep(1000);                                        // biar SA-MP pasang hook dulu
    void** vt = *(void***)*(IDirect3DDevice9**)0xC97C28;
    oReset = (Reset_t)vt[16]; oEndScene = (EndScene_t)vt[42];
    void* r = (void*)hkReset; void* e = (void*)hkEndScene;
    Write((DWORD)&vt[16], &r, 4); Write((DWORD)&vt[42], &e, 4);
    return 0;
}
BOOL APIENTRY DllMain(HMODULE m, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(m);
        CloseHandle(CreateThread(NULL, 0, Init, NULL, 0, NULL));
    }
    return TRUE;
}
