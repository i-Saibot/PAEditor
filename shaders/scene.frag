#version 330 core
in vec3 vNrm;
in vec2 vUv;
uniform sampler2D uTex;
uniform bool uHasTex;
uniform bool uUnlit;
uniform vec4 uColor;
out vec4 fragColor;
void main()
{
	vec4 c = uColor;
	if (uHasTex)
		c *= texture(uTex, vUv);
	if (c.a < 0.02)
		discard;
	if (!uUnlit) {
		vec3 n = normalize(vNrm);
		float d = abs(dot(n, normalize(vec3(0.35, 0.65, 0.7))));
		c.rgb *= 0.5 + 0.6 * d;
	}
	fragColor = c;
}
