uniform float scale;
//varying vec2 vtexCoord;

void main(void) {
	vec4 a = gl_Vertex;
	a.x = a.x * scale;
	a.y = a.y * scale;
	a.z = a.z * scale;

	//vTexCoord = gl_MultiTexCoord0;
	gl_Position = gl_ModelViewProjectionMatrix * a;
	
}