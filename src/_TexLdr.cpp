#include "_TexLdr.h"
#include <string>
#include <cctype>

_TexLdr::_TexLdr() {
	width = height = 0;
	image = nullptr;
	tex = 0;
}

_TexLdr::~_TexLdr() {

}

static bool fileExists(const std::string& f) {
	std::ifstream in(f, std::ios::binary);
	return in.good();
}

static std::string lowerExt(const std::string& f) {
	size_t dot = f.find_last_of('.');
	size_t slash = f.find_last_of("/\\");
	if (dot == std::string::npos || (slash != std::string::npos && dot < slash)) return "";
	std::string e = f.substr(dot);
	for (char& c : e) c = (char)tolower((unsigned char)c);
	return e;
}

//The Doom mod's model definitions sometimes name a skin with the wrong extension
//(Imp.jpg is really Imp.png), so if the file is missing try the same name with other extensions.
//SOIL can't read PCX: the mod's PCX skins were converted to PNG once, so a .pcx path loads that PNG.
static std::string resolveTexPath(const char* fileName) {
	std::string f(fileName);
	std::string stem = f;
	if (!lowerExt(f).empty()) stem = f.substr(0, f.find_last_of('.'));

	if (lowerExt(f) == ".pcx" && fileExists(stem + ".png")) return stem + ".png";
	if (fileExists(f)) return f;

	const char* exts[] = {".png", ".jpg", ".jpeg", ".tga", ".bmp"};
	for (const char* e : exts) {
		if (fileExists(stem + e)) {
			cout << "Texture " << f << " not found, using " << stem + e << endl;
			return stem + e;
		}
	}
	return f;
}

void _TexLdr::loadTex(const char* fileName) {
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);

	std::string path = resolveTexPath(fileName);
	image = SOIL_load_image(path.c_str(), &width, &height, 0, SOIL_LOAD_RGBA);

	if (!image) {
		cout << "Failed to load image file: " << fileName << endl;
		MessageBox(NULL, fileName, "TEXTURE LOADER ERROR", MB_OK | MB_ICONSTOP | MB_TOPMOST | MB_SETFOREGROUND);

		//magenta placeholder so a missing texture is easy to spot instead of an empty texture
		unsigned char magenta[16] = {255, 0, 255, 255, 255, 0, 255, 255, 255, 0, 255, 255, 255, 0, 255, 255};
		width = height = 2;
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, magenta);
	}
	else {
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		SOIL_free_image_data(image);
	}
	image = nullptr;

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

void _TexLdr::texBind() {
	glBindTexture(GL_TEXTURE_2D, tex);
}
