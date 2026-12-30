#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNrm;
layout(location = 2) in vec2 aUv;
uniform mat4 uMvp;
out vec3 vNrm;
out vec2 vUv;
void main()
{
	vNrm = aNrm;
	vUv = aUv;
	gl_Position = uMvp * vec4(aPos, 1.0);
}