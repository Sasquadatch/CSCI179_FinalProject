#pragma once

// Vertex-animated (keyframe) models: Quake II .md2 and Quake III .md3.
//
// Assimp only imports frame 0 of these formats, so every model from the Doom mod would be
// frozen. Md2Model reads the files itself and keeps every frame. _Anim3D uses it automatically
// for .md2/.md3 files and plays a chosen frame range (see _Anim3D::setRange / setSequence).
//
// The data is CPU only (no GL objects), so it is safe to share between any number of
// _Anim3D instances and it survives the GL context being recreated (F1 fullscreen toggle).
//
// Coordinates are converted at load time from the file's Z-up space to the game's Y-up space:
// (x, y, z) -> (x, z, -y). Units stay as Doom map units (the Imp is about 91 tall), the origin
// stays where the artist put it (at the feet for ground monsters) and the model faces +X.

#include <string>
#include <vector>
#include <memory>

struct Md2Frame {
    std::string name;               // e.g. "walk3" (MD3 files often leave this empty)
    std::vector<float> positions;   // 3 floats per vertex, Y-up
    std::vector<float> normals;     // 3 floats per vertex, unit length
};

class Md2Model {
public:
    // Parse a .md2 or .md3 file (picked by its header, not its extension). False + message on error.
    bool load(const char* path);

    // Same as load(), but a file that is already loaded is shared instead of parsed again.
    static std::shared_ptr<Md2Model> loadShared(const char* path);

    int  numFrames() const { return (int)frames.size(); }
    int  findFrame(const std::string& name) const;     // exact name (ignores case), -1 if none
    // first..last = contiguous run of frames named prefix + optional digits (ignores case),
    // e.g. "walk" -> walk1..walk4. False (first/last untouched) when no frame matches.
    bool findSequence(const std::string& prefix, int& first, int& last) const;

    std::vector<Md2Frame> frames;
    std::vector<float>    texCoords;   // 2 floats per vertex, top-left origin (matches SOIL)
    std::vector<unsigned> indices;     // 3 per triangle, counter-clockwise front faces
    int   numVerts = 0;
    float minB[3] = {0, 0, 0};         // frame 0 bounds, Y-up, file units
    float maxB[3] = {0, 0, 0};
    std::string path;

private:
    bool parseMd2(const std::vector<unsigned char>& d);
    bool parseMd3(const std::vector<unsigned char>& d);
    void finish(const std::vector<int>& smoothGroup, int numGroups);  // normals + bounds
    bool fail(const std::string& why);
};
