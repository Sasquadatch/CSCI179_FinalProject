#include "_LoadShdr.h"

_LoadShdr::_LoadShdr() {

}

_LoadShdr::~_LoadShdr() {
	cleanUp();
}

void _LoadShdr::loadFile(const char* filename, string& str) {
	char tmp[1024];
	ifstream in(filename);
	if (!in.is_open()) {
		cout << "Shader engine cannot load file: " << filename << endl;
	} else {
		while (!in.eof()) {
			in.getline(tmp, 1024);
			str += tmp;
			str += '\n';
		}
		//cout << str << endl;	//debug
	}
}

unsigned int _LoadShdr::loadShdr(string& source, unsigned int mode) {
	unsigned id;	//handler for shader
	
	const char* cSource;	//convert string to char array
	char error[1024] = { 0 };	//post compile error log

	id = glCreateShader(mode);	//create shader type
	cSource = source.c_str();
	glShaderSource(id, 1, &cSource, NULL);

	glCompileShader(id);
	glGetShaderInfoLog(id, 1024, NULL, error);

	cout << "Shader Compile Status: " << endl << error << endl;	//debug compile status

	return id;
}

void _LoadShdr::initShdr(const char* vFile, const char* fFile) {
	string source;	//load data

	loadFile(vFile, source);	//read vertex shader
	vs = loadShdr(source, GL_VERTEX_SHADER);

	source = "";

	loadFile(fFile, source);	//read fragment shader
	fs = loadShdr(source, GL_FRAGMENT_SHADER);

	prog = glCreateProgram();	//program including both shader instructions
	glAttachShader(prog, vs);
	glAttachShader(prog, fs);

	glLinkProgram(prog);


}

void _LoadShdr::cleanUp() {		//cleanup and delete shaders
	glDetachShader(prog, fs);
	glDetachShader(prog, vs);
	glDeleteShader(vs);
	glDeleteShader(fs);
	glDeleteProgram(prog);
}
