in vec4 v_color;
in vec2 v_uv;

uniform sampler2D tex;

out vec4 PixelColor;

void main()
{
    // Texture color multiplied by the (tint * face shade) color
    PixelColor = texture(tex, v_uv) * v_color;
}