#version 330 core

in vec2 chTex;
out vec4 outCol;

uniform sampler2D uTex;
uniform vec4 uColor;   // boja i providnost kojom se mnozi tekstura

void main()
{
    outCol = texture(uTex, chTex) * uColor;
}