#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 uProj;
uniform mat4 uView;
uniform float uZ;
out vec2 vXY;
void main()
{
	vXY = aPos.xy;
	gl_Position = uProj * uView * vec4(aPos.xy, uZ, 1.0);
}
