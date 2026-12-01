uniform mat4 transformed;
uniform vec4 u_color;
uniform vec2 u_uvScale;   // Times the texture repeats across the plane

in vec4 a_position;
in vec2 a_uv;

out vec4 v_color;
out vec2 v_uv;

void main()
{
    gl_Position = transformed * a_position;
    v_uv = a_uv * u_uvScale;
    v_color = u_color;
}