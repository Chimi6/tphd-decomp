/*
 * HD: the shaders. All that the game needs were compiled before; Shaders.pack has them with a list of their keys
 * (GXHD_ShaderKey as numbers in a text). A state without a shader is not drawn.
 */
#include <RVL_Wrap/GXHDSystem.h>
#include <cstdio>
#include <cstring>
#include <m_Do/m_Do_hd_system.h>
#include <revolution/dvd.h>

extern "C" {
void __bzero(void*, u32);  // in 4-byte words

extern const char* GXHD_packName;
extern const char* GXHD_shaderFolder;
extern const char* GXHD_shaderList;
extern const char* GXHD_shaderPrefix;
extern const char* GXHD_shaderSuffix;
extern void* GXHD_shaderPack;
extern u8 GXHD_isPackKnown;
/* what the channels missing in a vertex format become, by format */
extern const u32 GXHD_attribCompMap[20];
extern const u32 GXHD_attribCompMap2[20];

}

enum {
    ATTRIB_U8X4_INT = 0x105,
    ATTRIB_U8X4 = 0x00A,
    ATTRIB_S16X4 = 0x20E,
    ATTRIB_F32X2 = 0x80D,
    ATTRIB_F32X3 = 0x811,
    ATTRIB_F32X4 = 0x813,
};

static inline void initStream(GX2AttribStream* o_stream, s32 i_location, u32 i_buffer, u32 i_offset, u32 i_format,
                              const u32* i_compMap) {
    o_stream->location = i_location;
    o_stream->buffer = i_buffer;
    o_stream->offset = i_offset;
    o_stream->format = i_format;
    o_stream->indexType = i_buffer;
    o_stream->divisor = i_buffer;
    o_stream->compMap = i_compMap[i_format & 0x1F];
    o_stream->endianSwap = 3;
}


GXHD_TevCombine::GXHD_TevCombine() { memset(this, 0, sizeof(*this)); }
GXHD_KeyChannel::GXHD_KeyChannel() { memset(this, 0, sizeof(*this)); }
GXHD_KeyIndStage::GXHD_KeyIndStage() { memset(this, 0, sizeof(*this)); }
GXHD_KeyTexture::GXHD_KeyTexture() { memset(this, 0, sizeof(*this)); }

GXHD_KeyHeader::GXHD_KeyHeader() {
    vertex = 0;
    numTextures = 0;
    numIndStages = 0;
    numTevStages = 0;
    mtxMode = 0;
    channels = 0;
    alphaCompare = 0;
    fogType = 0;
}

GXHD_ShaderKey::GXHD_ShaderKey() { instance = 0; }

extern "C" {
int atoi(const char*);

/* a number of the list; the text goes on behind the _ after it */
void GXHD_readNumber(u8* o_value, const char** io_text) {
    *o_value = atoi(*io_text);
    while ((u32)(**io_text - '0') <= 9) {
        (*io_text)++;
    }
    while (**io_text == '_') {
        (*io_text)++;
    }
}
}

/* how many lights the lit channels use together */
u32 GXHD_ShaderKey::getLightNum() const {
    u32 lights = 0;
    for (u32 i = 0; i < 4; i++) {
        if (channels & 1 << i) {
            lights |= channel[i].lights;
        }
    }
    return lights != 0 ? 32 - __builtin_clz(lights) : 0;
}

/* how many matrices of its own the shader uses */
u8 GXHD_ShaderKey::getMaxMtx() const {
    u8 max = 0;
    for (u32 i = 0; i < numTextures; i++) {
        if (texture[i].mtx < 0xFE && texture[i].mtx > max) {
            max = texture[i].mtx;
        }
        if (texture[i].postMtx < 0xFE && texture[i].postMtx > max) {
            max = texture[i].postMtx;
        }
    }
    return max;
}

void GXHD_ShaderKey::read(const char* i_text) {
    /* the numbers begin behind the folder and the letters of the file's name */
    const char* text = i_text;
    const char* slash = NULL;
    for (const char* p = i_text;; p++) {
        if (*p == '/') {
            slash = p;
        }
        if (*p == '\0') {
            break;
        }
    }
    if (slash != NULL) {
        text = slash + 1;
    }
    while (*text != '\0' && (u32)(*text - '0') > 9) {
        text++;
    }

    GXHD_readNumber(&vertex, &text);
    GXHD_readNumber(&numTextures, &text);
    GXHD_readNumber(&numIndStages, &text);
    GXHD_readNumber(&numTevStages, &text);
    GXHD_readNumber(&mtxMode, &text);
    GXHD_readNumber(&channels, &text);
    GXHD_readNumber(&alphaCompare, &text);
    GXHD_readNumber(&fogType, &text);
    for (u32 i = 0; i < numTevStages; i++) {
        u8* p = (u8*)&tev[i];
        for (u32 j = 0; j < sizeof(GXHD_TevCombine); j++) {
            GXHD_readNumber(&p[j], &text);
        }
    }
    for (u32 i = 0; i < 4; i++) {
        if (channels & 1 << i) {
            GXHD_readNumber(&channel[i].lights, &text);
            GXHD_readNumber(&channel[i].ctrl, &text);
        }
    }
    for (u32 i = 0; i < numIndStages; i++) {
        GXHD_readNumber(&indStage[i].texture, &text);
        GXHD_readNumber(&indStage[i].format, &text);
    }
    for (u32 i = 0; i < numTextures; i++) {
        GXHD_readNumber(&texture[i].src, &text);
        GXHD_readNumber(&texture[i].mtx, &text);
        GXHD_readNumber(&texture[i].postMtx, &text);
        GXHD_readNumber(&texture[i].func, &text);
    }
    if (vertex & 0x80) {
        GXHD_readNumber(&instance, &text);
    }
}

/* FNV-1a */
static inline u32 hashBytes(u32 i_hash, const void* i_data, u32 i_size) {
    const u8* p = (const u8*)i_data;
    for (u32 i = 0; i < i_size; i++) {
        i_hash = (i_hash ^ p[i]) * 0x01000193;
    }
    return i_hash;
}

u32 GXHD_ShaderKey::getHash() const {
    u32 hash = hashBytes(0x811C9DC5, this, 8 + numTevStages * sizeof(GXHD_TevCombine));
    if (channels & 0xF) {
        for (u32 i = 0; i < 4; i++) {
            if (channels & 1 << i) {
                hash = hashBytes(hash, &channel[i], sizeof(GXHD_KeyChannel));
            }
        }
    }
    hash = hashBytes(hash, indStage, numIndStages * sizeof(GXHD_KeyIndStage));
    hash = hashBytes(hash, texture, numTextures * sizeof(GXHD_KeyTexture));
    if (vertex & 0x80) {
        hash = hashBytes(hash, &instance, 1);
    }
    return hash;
}

void* GXHD_Shader::operator new(size_t i_size) { return MEMAllocFromDefaultHeap(i_size); }
void GXHD_Shader::operator delete(void* i_shader) { MEMFreeToDefaultHeap(i_shader); }

static inline const GX2AttribVar* findAttrib(const GX2VertexShader* i_shader, const char* i_name) {
    for (u32 i = 0; i < i_shader->numAttribVars; i++) {
        if (strcmp(i_shader->attribVars[i].name, i_name) == 0) {
            return &i_shader->attribVars[i];
        }
    }
    return NULL;
}

/* only what the shader really reads becomes a stream */
static inline void addStream(GX2AttribStream* o_streams, u32& io_num, const GX2VertexShader* i_shader,
                             const char* i_name, u32 i_buffer, u32 i_offset, u32 i_format) {
    const GX2AttribVar* var = findAttrib(i_shader, i_name);
    if (var != NULL && var->location >= 0) {
        initStream(&o_streams[io_num], var->location, i_buffer, i_offset, i_format, GXHD_attribCompMap);
        io_num++;
    }
}

static inline void initFetchShader(GX2FetchShader* o_shader, const GX2AttribStream* i_streams, u32 i_num) {
    void* program = MEMAllocFromDefaultHeapEx(GX2CalcFetchShaderSizeEx(i_num, 0, 0), 0x100);
    GX2InitFetchShaderEx(o_shader, program, i_num, i_streams, 0, 0);
}

void GXHD_Shader::load(const char* i_name) {
    const void* file = GXHD_findInPack(GXHD_shaderPack, i_name);
    vertexShader = GFDGetVertexShaderPointer(0, file);
    pixelShader = GFDGetPixelShaderPointer(0, file);

    /* the vertices lie in the buffer as GXBegin writes them */
    GX2AttribStream streams[32];
    char name[28];
    u32 num = 0;
    u32 offset = 0;
    if (key.mtxMode != 0) {
        addStream(streams, num, vertexShader, "aAnimIndex", 0, 0, ATTRIB_U8X4_INT);
        offset = 4;
    }
    const GX2AttribVar* var = findAttrib(vertexShader, "aPosition");
    initStream(&streams[num++], var != NULL ? var->location : -1, 0, offset, ATTRIB_F32X3, GXHD_attribCompMap);
    offset += 12;
    if (key.vertex & 1) {
        addStream(streams, num, vertexShader, "aNormal", 0, offset, ATTRIB_F32X3);
        offset += 12;
    }
    for (u32 i = 0; i < (key.vertex >> 1 & 3u); i++) {
        sprintf(name, "aColour[%u]", i);
        addStream(streams, num, vertexShader, name, 0, offset, ATTRIB_U8X4);
        offset += 4;
    }
    for (u32 i = 0; i < (key.vertex >> 3 & 0xFu); i++) {
        sprintf(name, "aTexCoord[%u]", i);
        addStream(streams, num, vertexShader, name, 0, offset, ATTRIB_F32X2);
        offset += 8;
    }

    if (key.vertex & 0x80) {
        offset = 0;
        if (key.instance & 1) {
            for (u32 i = 0; i < 3; i++) {
                sprintf(name, "aInstancePosMtx[%u]", i);
                addStream(streams, num, vertexShader, name, 1, offset, ATTRIB_F32X4);
                offset += 16;
            }
        }
        if (key.instance & 2) {
            addStream(streams, num, vertexShader, "aInstanceAmbClr0", 1, offset, ATTRIB_U8X4);
            offset += 4;
        }
        for (u32 i = 0; i < 4; i++) {
            if (key.instance & 4 << i) {
                if (i == 0) {
                    sprintf(name, "aInstanceTevPrev");
                } else {
                    sprintf(name, "aInstanceTevReg%u", i - 1);
                }
                addStream(streams, num, vertexShader, name, 1, offset, ATTRIB_S16X4);
                offset += 8;
            }
        }
        if (key.instance & 0xC0) {
            addStream(streams, num, vertexShader, "aInstanceFogColour", 1, offset, ATTRIB_U8X4);
            offset += 4;
            addStream(streams, num, vertexShader, "aInstanceFogParams", 1, offset, ATTRIB_F32X4);
        }
    }

    fetchShader = (GX2FetchShader*)MEMAllocFromDefaultHeap(sizeof(GX2FetchShader));
    initFetchShader(fetchShader, streams, num);
    for (u32 i = 0; i < 2; i++) {
        if (i == 0 || key.vertex & 1) {
            streams[i].buffer = 1;
            deformFetchShader[i] = (GX2FetchShader*)MEMAllocFromDefaultHeap(sizeof(GX2FetchShader));
            initFetchShader(deformFetchShader[i], streams, num);
        }
    }
    isReady = true;
}

GXHD_Shader::GXHD_Shader(const GXHD_ShaderKey& i_key, const char* i_name) : key(i_key) {
    isReady = false;
    vertexShader = NULL;
    pixelShader = NULL;
    fetchShader = NULL;
    for (u32 i = 0; i < 2; i++) {
        deformFetchShader[i] = NULL;
    }
    if (i_name != NULL) {
        load(i_name);
    }
}

static inline void deleteFetchShader(GX2FetchShader*& io_shader) {
    if (io_shader != NULL) {
        MEMFreeToDefaultHeap(io_shader->program);
        io_shader->program = NULL;
        MEMFreeToDefaultHeap(io_shader);
        io_shader = NULL;
    }
}

GXHD_Shader::~GXHD_Shader() {
    vertexShader = NULL;
    pixelShader = NULL;
    deleteFetchShader(fetchShader);
    for (u32 i = 0; i < 2; i++) {
        deleteFetchShader(deformFetchShader[i]);
    }
}

void GXHD_Shader::bind(const GX2FetchShader* i_fetchShader) {
    GX2SetFetchShader(i_fetchShader != NULL ? i_fetchShader : fetchShader);
    GX2SetVertexShader(vertexShader);
    GX2SetPixelShader(pixelShader);
}

void* GXHD_CopyShader::operator new(size_t i_size) { return MEMAllocFromDefaultHeap(i_size); }
void GXHD_CopyShader::operator delete(void* i_shader) { MEMFreeToDefaultHeap(i_shader); }

GXHD_CopyShader::GXHD_CopyShader(const char* i_name, const GX2AttribStream* i_streams, u32 i_streamNum) {
    const void* file = GXHD_findInPack(GXHD_shaderPack, i_name);
    vertexShader = GFDGetVertexShaderPointer(0, file);
    pixelShader = GFDGetPixelShaderPointer(0, file);
    initFetchShader(&fetchShader, i_streams, i_streamNum);
}

GXHD_CopyShader::~GXHD_CopyShader() {
    pixelShader = NULL;
    vertexShader = NULL;
    MEMFreeToDefaultHeap(fetchShader.program);
    fetchShader.program = NULL;
}

extern "C" void GXHD_setShader(void* i_shader) {
    const GXHD_CopyShader* shader = (const GXHD_CopyShader*)i_shader;
    GX2SetFetchShader(&shader->fetchShader);
    GX2SetVertexShader(shader->vertexShader);
    GX2SetPixelShader(shader->pixelShader);
}

void GXHD_ShaderTable::removeAll() {
    /* nothing is drawn any more when the program ends */
    if (!mDoHdThreadListener_c::sIsExit) {
        GX2DrawDone();
    }
    while (num != 0) {
        num--;
        delete shaders[num];
        shaders[num] = NULL;
    }
    __bzero(hashes, SHADER_NUM);
    __bzero(table, SHADER_NUM);
    for (u32 i = 0; i < COPY_SHADER_NUM; i++) {
        delete copyShaders[i];
        copyShaders[i] = NULL;
    }
    if (GXHD_shaderPack != NULL) {
        MEMFreeToDefaultHeap(GXHD_shaderPack);
        GXHD_shaderPack = NULL;
    }
}

void GXHD_ShaderTable::loadCopyShaders() {
    GX2AttribStream streams[32];
    copyShaders[1] = new GXHD_CopyShader("Shaders/misc/colour.gsh", streams, 0);
    initStream(&streams[0], 0, 0, 0, ATTRIB_F32X2, GXHD_attribCompMap2);
    initStream(&streams[1], 1, 0, 8, ATTRIB_U8X4, GXHD_attribCompMap2);
    initStream(&streams[2], 2, 0, 12, ATTRIB_F32X2, GXHD_attribCompMap2);
    copyShaders[2] = new GXHD_CopyShader("Shaders/misc/text.gsh", streams, 3);
    copyShaders[3] = new GXHD_CopyShader("Shaders/misc/depthCopy16.gsh", streams, 0);
    copyShaders[0] = new GXHD_CopyShader("Shaders/aa/zaa.gsh", streams, 0);
    copyShaders[4] = new GXHD_CopyShader("Shaders/blur/gaussian_blur_h.gsh", streams, 0);
    copyShaders[5] = new GXHD_CopyShader("Shaders/blur/gaussian_blur_v.gsh", streams, 0);
    copyShaders[6] = new GXHD_CopyShader("Shaders/bloom/brightness.gsh", streams, 0);
    copyShaders[7] = new GXHD_CopyShader("Shaders/bloom/apply.gsh", streams, 0);
    copyShaders[8] = new GXHD_CopyShader("Shaders/dof/dof.gsh", streams, 0);
    copyShaders[9] = new GXHD_CopyShader("Shaders/misc/surfaceCopy.gsh", streams, 0);
    copyShaders[10] = new GXHD_CopyShader("Shaders/misc/depthDownsample.gsh", streams, 0);
}

static inline u32 getPlace(u32 i_hash) { return i_hash >> 21; }
static inline u32 getNext(u32 i_place) { return (i_place + 1) & (GXHD_ShaderTable::SHADER_NUM - 1); }

void GXHD_ShaderTable::add(u32 i_hash, GXHD_Shader* i_shader) {
    shaders[num++] = i_shader;
    u32 place = getPlace(i_hash);
    while (hashes[place] != 0) {
        place = getNext(place);
    }
    hashes[place] = i_hash;
    table[place] = i_shader;
}

static inline bool isSpace(char i_char) { return i_char == ' ' || (u32)(i_char - '\t') <= 4; }

void GXHD_ShaderTable::reload() {
    removeAll();
    isMissing = false;

    if (GXHD_isPackKnown) {
        GXHD_dvdForget(GXHD_packName);
    } else {
        GXHD_isPackKnown = true;
    }
    DVDFileInfo fileInfo;
    if (DVDOpen(GXHD_packName, &fileInfo)) {
        GXHD_shaderPack = MEMAllocFromDefaultHeapEx(fileInfo.length, 0x100);
        if (GXHD_shaderPack != NULL && DVDReadPrio(&fileInfo, GXHD_shaderPack, fileInfo.length, 0, 2) != (s32)fileInfo.length) {
            MEMFreeToDefaultHeap(GXHD_shaderPack);
            GXHD_shaderPack = NULL;
        }
        DVDClose(&fileInfo);
    }
    if (GXHD_shaderPack == NULL) {
        return;
    }

    loadCopyShaders();
    char name[0x400];
    sprintf(name, "%s%s", GXHD_shaderFolder, GXHD_shaderList);
    const char* list = (const char*)GXHD_findInPack(GXHD_shaderPack, name);
    u32 size = GXHD_getSizeInPack(GXHD_shaderPack, name);
    if (list == NULL) {
        return;
    }
    for (u32 pos = 0; pos < size;) {
        while (pos < size && isSpace(list[pos])) {
            pos++;
        }
        u32 end = pos;
        while (end < size && !isSpace(list[end])) {
            end++;
        }
        if (end > pos) {
            memcpy(name, list + pos, end - pos);
            name[end - pos] = '\0';
            if (num < SHADER_NUM - 1) {
                GXHD_ShaderKey key;
                key.read(name);
                u32 hash = key.getHash();
                sprintf(name, "%s%s%08X%s", GXHD_shaderFolder, GXHD_shaderPrefix, hash, GXHD_shaderSuffix);
                add(hash, new GXHD_Shader(key, name));
            }
        }
        pos = end;
    }
}

GXHD_ShaderTable::GXHD_ShaderTable() {
    field_0x6030 = 0;
    num = 0;
    isMissing = false;
    __bzero(copyShaders, COPY_SHADER_NUM);
    reload();
}

GXHD_ShaderTable::~GXHD_ShaderTable() { removeAll(); }

GXHD_Shader* GXHD_ShaderTable::find(const GXHD_ShaderKey& i_key) {
    u32 hash = i_key.getHash();
    for (u32 place = getPlace(hash); hashes[place] != 0; place = getNext(place)) {
        if (hashes[place] == hash) {
            return table[place];
        }
    }
    isMissing = true;
    return NULL;
}

extern "C" {

void GXHD_initShaders() {
    if (GXHD_copyShaders == NULL) {
        GXHD_copyShaders = new GXHD_ShaderTable();
    }
}

void GXHD_exitShaders() {
    delete (GXHD_ShaderTable*)GXHD_copyShaders;
    GXHD_copyShaders = NULL;
}

void GXHD_shadersEndFrame(void*, int) {}

void* GXHD_getCopyShader(void* i_shaders, int i_no) { return ((GXHD_ShaderTable*)i_shaders)->copyShaders[i_no]; }

}
