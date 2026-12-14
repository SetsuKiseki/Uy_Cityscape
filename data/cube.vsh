uniform mat4 transformed;
uniform mat3 u_normalMatrix; // inverse-transpose of this cube's world matrix
uniform vec4 u_color;
uniform vec3 u_scale; 
uniform float u_tileSize;

in vec4 a_position;
in vec3 a_normal;
in vec2 a_uv;

out vec4 v_color;
out vec3 v_normal; // world-space normal handed to the fragment shader
out vec2 v_uv;

void main()
{
    gl_Position = transformed * a_position;
    
    vec3 n = abs(a_normal);
    vec2 faceSize = n.x * u_scale.zy + n.y * u_scale.xz + n.z * u_scale.xy;

    v_uv = a_uv * faceSize / u_tileSize;

    // just the per-section tint now.
    v_color = u_color;
    v_normal = u_normalMatrix * a_normal;
}