#include "_Md2.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <unordered_map>

// Quake models store triangles clockwise, OpenGL treats counter-clockwise as the front.
// Both flags were checked against the Imp, Demon and Cacodemon (normals point outward).
static const bool kMd2ReverseWinding = true;
static const bool kMd3ReverseWinding = true;

// ---------- little-endian readers with bounds checks ----------

namespace {
struct Reader {
    const std::vector<unsigned char>& d;
    bool ok = true;
    explicit Reader(const std::vector<unsigned char>& data) : d(data) {}

    bool has(size_t off, size_t len) const { return off <= d.size() && len <= d.size() - off; }
    int32_t i32(size_t off) {
        if (!has(off, 4)) { ok = false; return 0; }
        return (int32_t)((uint32_t)d[off] | ((uint32_t)d[off + 1] << 8) | ((uint32_t)d[off + 2] << 16) | ((uint32_t)d[off + 3] << 24));
    }
    int16_t i16(size_t off) {
        if (!has(off, 2)) { ok = false; return 0; }
        return (int16_t)((uint16_t)d[off] | ((uint16_t)d[off + 1] << 8));
    }
    uint16_t u16(size_t off) { return (uint16_t)i16(off); }
    float f32(size_t off) {
        uint32_t u = (uint32_t)i32(off);
        float f;
        std::memcpy(&f, &u, 4);
        return f;
    }
    std::string str(size_t off, size_t len) {
        if (!has(off, len)) { ok = false; return ""; }
        std::string s((const char*)&d[off], len);
        size_t nul = s.find('\0');
        if (nul != std::string::npos) s.resize(nul);
        return s;
    }
};

std::string lower(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

// Z-up file space -> Y-up game space: (x, y, z) -> (x, z, -y)
inline void toYUp(float x, float y, float z, float* out) {
    out[0] = x;
    out[1] = z;
    out[2] = -y;
}
}

bool Md2Model::fail(const std::string& why) {
    std::cout << "Model loader: " << path << ": " << why << std::endl;
    frames.clear();
    texCoords.clear();
    indices.clear();
    numVerts = 0;
    return false;
}

std::shared_ptr<Md2Model> Md2Model::loadShared(const char* file) {
    static std::map<std::string, std::weak_ptr<Md2Model>> cache;
    std::string key = lower(file);
    auto it = cache.find(key);
    if (it != cache.end()) {
        if (auto live = it->second.lock()) return live;
    }
    auto m = std::make_shared<Md2Model>();
    if (!m->load(file)) return nullptr;
    cache[key] = m;
    return m;
}

bool Md2Model::load(const char* file) {
    path = file;
    frames.clear();
    texCoords.clear();
    indices.clear();
    numVerts = 0;

    std::ifstream in(file, std::ios::binary);
    if (!in) return fail("can't open file");
    std::vector<unsigned char> d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (d.size() < 4) return fail("file too small");

    if (std::memcmp(d.data(), "IDP2", 4) == 0) return parseMd2(d);
    if (std::memcmp(d.data(), "IDP3", 4) == 0) return parseMd3(d);
    return fail("not an MD2 (IDP2) or MD3 (IDP3) file");
}

// ---------- MD2 ----------

bool Md2Model::parseMd2(const std::vector<unsigned char>& d) {
    Reader r(d);
    if (!r.has(0, 68)) return fail("truncated header");

    int version    = r.i32(4);
    int skinW      = r.i32(8);
    int skinH      = r.i32(12);
    int frameSize  = r.i32(16);
    int nVerts     = r.i32(24);
    int nSt        = r.i32(28);
    int nTris      = r.i32(32);
    int nFrames    = r.i32(40);
    int offSt      = r.i32(48);
    int offTris    = r.i32(52);
    int offFrames  = r.i32(56);

    if (version != 8) return fail("unsupported MD2 version " + std::to_string(version));
    if (nFrames < 1 || nVerts < 1 || nTris < 1 || nSt < 1) return fail("empty model");
    if (offSt < 0 || offTris < 0 || offFrames < 0 || frameSize < 40 + 4 * nVerts) return fail("bad offsets");
    if (!r.has(offSt, (size_t)nSt * 4) || !r.has(offTris, (size_t)nTris * 12) ||
        !r.has(offFrames, (size_t)nFrames * frameSize))
        return fail("truncated file");
    if (skinW <= 0) skinW = 1;
    if (skinH <= 0) skinH = 1;

    // Unweld: one output vertex per (position, texcoord) pair used by the triangles
    std::unordered_map<uint32_t, unsigned> remap;
    std::vector<int> srcVert;
    indices.reserve((size_t)nTris * 3);

    for (int t = 0; t < nTris; t++) {
        size_t o = (size_t)offTris + (size_t)t * 12;
        unsigned tri[3];
        for (int k = 0; k < 3; k++) {
            uint16_t v = r.u16(o + k * 2);
            uint16_t s = r.u16(o + 6 + k * 2);
            if (v >= nVerts || s >= nSt) return fail("triangle index out of range");

            uint32_t key = ((uint32_t)v << 16) | s;
            auto it = remap.find(key);
            if (it == remap.end()) {
                unsigned id = (unsigned)srcVert.size();
                remap[key] = id;
                srcVert.push_back(v);
                texCoords.push_back(r.i16(offSt + s * 4) / (float)skinW);   //header size, not the image size
                texCoords.push_back(r.i16(offSt + s * 4 + 2) / (float)skinH);
                tri[k] = id;
            }
            else tri[k] = it->second;
        }
        indices.push_back(tri[0]);
        indices.push_back(kMd2ReverseWinding ? tri[2] : tri[1]);
        indices.push_back(kMd2ReverseWinding ? tri[1] : tri[2]);
    }
    numVerts = (int)srcVert.size();

    frames.resize(nFrames);
    std::vector<float> src((size_t)nVerts * 3);
    for (int f = 0; f < nFrames; f++) {
        size_t o = (size_t)offFrames + (size_t)f * frameSize;
        float scl[3] = {r.f32(o), r.f32(o + 4), r.f32(o + 8)};
        float trn[3] = {r.f32(o + 12), r.f32(o + 16), r.f32(o + 20)};
        frames[f].name = r.str(o + 24, 16);

        const unsigned char* v = &d[o + 40];
        for (int i = 0; i < nVerts; i++)
            toYUp(v[i * 4] * scl[0] + trn[0], v[i * 4 + 1] * scl[1] + trn[1], v[i * 4 + 2] * scl[2] + trn[2], &src[i * 3]);

        frames[f].positions.resize((size_t)numVerts * 3);
        for (int i = 0; i < numVerts; i++)
            for (int k = 0; k < 3; k++) frames[f].positions[i * 3 + k] = src[srcVert[i] * 3 + k];
    }
    if (!r.ok) return fail("truncated file");

    finish(srcVert, nVerts);    //smooth across UV seams: group by the original MD2 vertex
    return true;
}

// ---------- MD3 ----------

bool Md2Model::parseMd3(const std::vector<unsigned char>& d) {
    Reader r(d);
    if (!r.has(0, 108)) return fail("truncated header");

    int version  = r.i32(4);
    int nFrames  = r.i32(76);
    int nSurf    = r.i32(84);
    int offFrm   = r.i32(92);
    int offSurf  = r.i32(100);

    if (version != 15) return fail("unsupported MD3 version " + std::to_string(version));
    if (nFrames < 1 || nSurf < 1) return fail("empty model");
    if (offFrm < 0 || !r.has(offFrm, (size_t)nFrames * 56)) return fail("truncated frames");

    frames.resize(nFrames);
    for (int f = 0; f < nFrames; f++) frames[f].name = r.str(offFrm + f * 56 + 40, 16);

    // Every surface goes into one mesh (one texture). Vertices are already one per UV.
    std::vector<int16_t> rawXyz;    //frame 0 positions, used to smooth normals across seams
    size_t so = (size_t)offSurf;
    for (int s = 0; s < nSurf; s++) {
        if (!r.has(so, 108) || std::memcmp(&d[so], "IDP3", 4) != 0) return fail("bad surface header");
        int sFrames = r.i32(so + 72);
        int sVerts  = r.i32(so + 80);
        int sTris   = r.i32(so + 84);
        int oTris   = r.i32(so + 88);
        int oSt     = r.i32(so + 96);
        int oXyz    = r.i32(so + 100);
        int oEnd    = r.i32(so + 104);

        if (sFrames != nFrames) return fail("surface frame count differs from header");
        if (sVerts < 0 || sTris < 0 || oTris < 0 || oSt < 0 || oXyz < 0 || oEnd <= 0) return fail("bad surface offsets");
        if (!r.has(so + oTris, (size_t)sTris * 12) || !r.has(so + oSt, (size_t)sVerts * 8) ||
            !r.has(so + oXyz, (size_t)sVerts * 8 * nFrames))
            return fail("truncated surface");

        unsigned base = (unsigned)numVerts;
        for (int t = 0; t < sTris; t++) {
            int a = r.i32(so + oTris + t * 12), b = r.i32(so + oTris + t * 12 + 4), c = r.i32(so + oTris + t * 12 + 8);
            if (a < 0 || b < 0 || c < 0 || a >= sVerts || b >= sVerts || c >= sVerts) return fail("triangle index out of range");
            indices.push_back(base + a);
            indices.push_back(base + (kMd3ReverseWinding ? c : b));
            indices.push_back(base + (kMd3ReverseWinding ? b : c));
        }
        for (int v = 0; v < sVerts; v++) {
            texCoords.push_back(r.f32(so + oSt + v * 8));
            texCoords.push_back(r.f32(so + oSt + v * 8 + 4));
        }
        for (int f = 0; f < nFrames; f++) {
            std::vector<float>& p = frames[f].positions;
            for (int v = 0; v < sVerts; v++) {
                size_t o = so + oXyz + ((size_t)f * sVerts + v) * 8;
                int16_t x = r.i16(o), y = r.i16(o + 2), z = r.i16(o + 4);
                float out[3];
                toYUp(x / 64.0f, y / 64.0f, z / 64.0f, out);
                p.insert(p.end(), out, out + 3);
                if (f == 0) { rawXyz.push_back(x); rawXyz.push_back(y); rawXyz.push_back(z); }
            }
        }
        numVerts += sVerts;
        so += oEnd;
    }
    if (!r.ok) return fail("truncated file");
    if (numVerts == 0 || indices.empty()) return fail("empty model");

    // Vertices at the same frame 0 position share one smooth normal (hides UV seams)
    std::map<uint64_t, int> groupOf;
    std::vector<int> group(numVerts);
    for (int v = 0; v < numVerts; v++) {
        uint64_t key = ((uint64_t)(uint16_t)rawXyz[v * 3] << 32) | ((uint64_t)(uint16_t)rawXyz[v * 3 + 1] << 16) | (uint16_t)rawXyz[v * 3 + 2];
        auto it = groupOf.find(key);
        if (it == groupOf.end()) { int id = (int)groupOf.size(); groupOf[key] = id; group[v] = id; }
        else group[v] = it->second;
    }
    finish(group, (int)groupOf.size());
    return true;
}

// ---------- shared ----------

void Md2Model::finish(const std::vector<int>& smoothGroup, int numGroups) {
    std::vector<float> acc((size_t)numGroups * 3);
    for (Md2Frame& fr : frames) {
        const std::vector<float>& p = fr.positions;
        std::fill(acc.begin(), acc.end(), 0.0f);

        for (size_t t = 0; t + 2 < indices.size(); t += 3) {   //same vertex order as the drawn triangle
            const float* a = &p[indices[t] * 3];
            const float* b = &p[indices[t + 1] * 3];
            const float* c = &p[indices[t + 2] * 3];
            float e1[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
            float e2[3] = {c[0] - a[0], c[1] - a[1], c[2] - a[2]};
            float n[3] = {e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0]};
            for (int k = 0; k < 3; k++)
                for (int j = 0; j < 3; j++) acc[smoothGroup[indices[t + k]] * 3 + j] += n[j];
        }

        fr.normals.resize((size_t)numVerts * 3);
        for (int v = 0; v < numVerts; v++) {
            const float* n = &acc[smoothGroup[v] * 3];
            float len = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
            if (len > 1e-8f) for (int j = 0; j < 3; j++) fr.normals[v * 3 + j] = n[j] / len;
            else { fr.normals[v * 3] = 0; fr.normals[v * 3 + 1] = 1; fr.normals[v * 3 + 2] = 0; }
        }
    }

    for (int k = 0; k < 3; k++) { minB[k] = 1e30f; maxB[k] = -1e30f; }
    const std::vector<float>& p0 = frames[0].positions;
    for (int v = 0; v < numVerts; v++)
        for (int k = 0; k < 3; k++) {
            if (p0[v * 3 + k] < minB[k]) minB[k] = p0[v * 3 + k];
            if (p0[v * 3 + k] > maxB[k]) maxB[k] = p0[v * 3 + k];
        }
}

int Md2Model::findFrame(const std::string& name) const {
    std::string want = lower(name);
    for (int i = 0; i < numFrames(); i++)
        if (lower(frames[i].name) == want) return i;
    return -1;
}

bool Md2Model::findSequence(const std::string& prefix, int& first, int& last) const {
    std::string want = lower(prefix);
    auto matches = [&](const std::string& n) {
        std::string s = lower(n);
        if (s.compare(0, want.size(), want) != 0) return false;
        for (size_t i = want.size(); i < s.size(); i++)
            if (!std::isdigit((unsigned char)s[i])) return false;
        return true;
    };

    for (int i = 0; i < numFrames(); i++) {
        if (!matches(frames[i].name)) continue;
        int j = i;
        while (j + 1 < numFrames() && matches(frames[j + 1].name)) j++;
        first = i;
        last = j;
        return true;
    }
    return false;
}
