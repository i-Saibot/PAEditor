#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNrm;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec4 aBoneIdx;
layout(location = 4) in vec4 aBoneWgt;
uniform mat4 uProj;
uniform mat4 uView;
uniform mat4 uModel;
uniform bool uSkinned;
uniform mat4 uBones[48];
out vec3 vNrm;
out vec2 vUv;
void main()
{
	mat4 skin = mat4(1.0);
	if (uSkinned) {
		float total = aBoneWgt.x + aBoneWgt.y + aBoneWgt.z + aBoneWgt.w;
		if (total > 0.0) {
			skin = (uBones[int(aBoneIdx.x)] * aBoneWgt.x + uBones[int(aBoneIdx.y)] * aBoneWgt.y
				  + uBones[int(aBoneIdx.z)] * aBoneWgt.z + uBones[int(aBoneIdx.w)] * aBoneWgt.w) / total;
		}
	}
	mat4 model = uModel * skin;
	vNrm = mat3(model) * aNrm;
	vUv = aUv;
	gl_Position = uProj * uView * model * vec4(aPos, 1.0);
}
