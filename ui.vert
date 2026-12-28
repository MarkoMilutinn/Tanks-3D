#version 330 core

layout(location = 0) in vec2 inPos;   // kvadrat od -0.5 do 0.5
layout(location = 1) in vec2 inTex;

uniform mat4 uP;      // ortogonalna projekcija u pikselima
uniform vec2 uPos;    // centar slike u pikselima (0,0 = donji levi ugao)
uniform vec2 uSize;   // sirina i visina slike u pikselima
uniform float uZ;     // dubina (NDC z) slike; koristi se kad je depth test ukljucen 

out vec2 chTex;

void main()
{
    gl_Position = uP * vec4(uPos + inPos * uSize, 0.0, 1.0);
    gl_Position.z = uZ;
    chTex = inTex;
}