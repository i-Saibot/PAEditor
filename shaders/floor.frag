#version 330 core
in vec2 vXY;
out vec4 fragColor;

float line(float d, float w)
{
	return 1.0 - smoothstep(0.0, w, d);
}

void main()
{
	float r = length(vXY);
	float fw = max(fwidth(r), 1e-4);

	float ringDist = abs(fract(r / 0.5 + 0.5) - 0.5) * 0.5;
	float rings = line(ringDist, fw * 1.3) * smoothstep(0.1, 0.25, r);

	float seg = 6.2831853 / 16.0;
	float ang = atan(vXY.y, vXY.x);
	float spokeDist = abs(fract(ang / seg + 0.5) - 0.5) * seg * r;
	float spokes = line(spokeDist, fw * 1.1) * smoothstep(0.5, 0.5 + fw * 2.0, r) * 0.55;

	float fade = 1.0 - smoothstep(1.2, 5.5, r);
	float lines = max(rings, spokes) * fade;

	float disc = (1.0 - smoothstep(0.0, 4.0, r)) * 0.55;
	float shadow = (1.0 - smoothstep(0.05, 0.6, r)) * 0.5;

	vec3 col = vec3(0.155, 0.155, 0.16);
	float a = disc;
	col = mix(col, vec3(0.36, 0.36, 0.38), lines);
	a = a + lines * 0.7 * (1.0 - a);
	col = mix(col, vec3(0.0), shadow);
	a = a + shadow * (1.0 - a);
	fragColor = vec4(col, a);
}
