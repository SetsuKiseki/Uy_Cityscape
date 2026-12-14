in vec4 v_color;
in vec3 v_normal;
in vec2 v_uv;

uniform sampler2D tex;

uniform vec3 u_lightDir; // points toward the light, normalized
uniform vec3 u_lightColor;
uniform vec3 u_ambientLight;

out vec4 PixelColor;

void main()
{
    vec3 n = normalize(v_normal);
    vec3 diffuseLight = u_lightColor * max(0.0, dot(n, u_lightDir));

    // texture * tint is the surface color and the light scales it
    vec4 albedo = texture(tex, v_uv) * v_color;
    PixelColor.rgb = albedo.rgb * (u_ambientLight + diffuseLight);
    PixelColor.a = albedo.a;
}