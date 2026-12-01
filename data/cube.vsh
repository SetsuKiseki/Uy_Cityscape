uniform mat4 transformed;
uniform vec4 u_color;
uniform vec3 u_scale;       // this cube's scale (width, height, depth)
uniform float u_tileSize;   // world units covered by one repeat of the texture

in vec4 a_position;
in vec3 a_normal;
in vec2 a_uv;
in vec4 a_color;

out vec4 v_color;
out vec2 v_uv;

void main()
{
    gl_Position = transformed * a_position;

    vec3 n = abs(a_normal);
    vec2 faceSize = n.x * u_scale.zy + n.y * u_scale.xz + n.z * u_scale.xy;

    v_uv = a_uv * faceSize / u_tileSize;

    v_color = a_color * u_color;
}