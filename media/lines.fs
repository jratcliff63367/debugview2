#version 330 core

out vec4 FragColor;

in VS_OUT {
    vec3 FragPos;
    vec4 Color;
} fs_in;

void main()
{
    FragColor = vec4(fs_in.Color.z,fs_in.Color.y,fs_in.Color.x,1);
}
