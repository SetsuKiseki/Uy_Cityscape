in vec4 v_color;
in vec2 v_uv;

uniform sampler2D tex;

uniform vec3 u_lightDir; // points toward the light, normalized
uniform vec3 u_lightColor;
uniform vec3 u_ambientLight;

out vec4 PixelColor;

void main()
{
    // normal's always 0, 1, 0 since this plane faces up only
    float nDotL = max(0.0, u_lightDir.y);
    vec3 diffuseLight = u_lightColor * nDotL;

    vec4 albedo = texture(tex, v_uv) * v_color;
    PixelColor.rgb = albedo.rgb * (u_ambientLight + diffuseLight);
    PixelColor.a = albedo.a;
}