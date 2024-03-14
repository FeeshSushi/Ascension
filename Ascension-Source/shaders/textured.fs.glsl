#version 330

// From vertex shader
in vec2 texcoord;

// Application data
uniform sampler2D sampler0;
uniform vec3 fcolor;
uniform int flash;
uniform int initialHit;

// Output color
layout(location = 0) out  vec4 color;

void main()
{
	float radius = distance(vec2(0.5), texcoord);
	if (flash == 1 && radius < 0.5) {
		vec4 originalColor = texture(sampler0, vec2(texcoord.x, texcoord.y));
		if (originalColor.z != 0.0 && initialHit == 1) {
			color = originalColor + vec4(1.0, 1.0, 1.0, 1.0)*(0.5-radius); // white
		} else if (originalColor.z != 0.0 && initialHit == 0) {
			color = originalColor - vec4(1.0, 1.0, 1.0, 1.0)*(0.5-radius); // black
		} else {
			color = originalColor;
		}
	} else {
		color = vec4(fcolor, 1.0) * texture(sampler0, vec2(texcoord.x, texcoord.y));
	}
}
