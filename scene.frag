#version 330 core

struct Light {
    vec3 pos;
    vec3 kD;
    vec3 kS;
    float radius;   // na ovoj udaljenosti svetlo je oslabljeno na polovinu
};

struct Material {
    vec3 kD;
    vec3 kS;
    float shine;
};

in vec3 chNor;
in vec3 chFragPos;
in vec2 chTex;

out vec4 outCol;

uniform vec3 kA;            // ambijentalno svetlo
uniform vec3 uSunDir;       
uniform vec3 uSunColor;
uniform Light uLight;       // blic pri pucanju (iskljucen = boja 0)
uniform Light uLight2;      // svetlo eksplozije (iskljuceno = boja 0)
uniform Material uMaterial;
uniform int uUseTex;
uniform sampler2D uDiffMap1;
uniform vec3 uViewPos;
uniform float uWreck;       // 0 = normalno, 1 = olupina (tamno sivo)
uniform float uUnlit;       // 0 = normalno osvetljenje, 1 = providan zid bez osvetljenja (boja materijala, bledi ka vrhu)

void main()
{
    vec3 base = uMaterial.kD;
    // if (uUseTex == 1) base = texture(uDiffMap1, chTex).rgb;
    if (uUseTex == 1) base = pow(texture(uDiffMap1, chTex).rgb, vec3(2.2));
    base = mix(base, vec3(dot(base, vec3(0.3, 0.6, 0.1))) * 0.35, uWreck);   // olupina: crno-sivo

    if (uUnlit > 0.5)
    {
        outCol = vec4(uMaterial.kD, mix(0.55, 0.05, chTex.y));   // chTex.y: 0 dole, 1 gore
        return;
    }

    vec3 normal = normalize(chNor);
    vec3 viewDirection = normalize(uViewPos - chFragPos);

    // ambijentalna
    vec3 resA = kA * base;

    // sunce (usmereno: pravac je isti za svaku tacku)
    vec3 sunDirection = normalize(-uSunDir);
    float nD = max(dot(normal, sunDirection), 0.0);
    vec3 resD = uSunColor * (nD * base);
    float s = pow(max(dot(viewDirection, reflect(-sunDirection, normal)), 0.0), uMaterial.shine);
    vec3 resS = uSunColor * (s * uMaterial.kS);

    // blic (tackasto svetlo, slabi sa udaljenoscu)
    vec3 lightDirection = normalize(uLight.pos - chFragPos);
    float d1 = length(uLight.pos - chFragPos);
    float att1 = 1.0 / (1.0 + d1 * d1 / (uLight.radius * uLight.radius));
    float nD1 = max(dot(normal, lightDirection), 0.0);
    vec3 resD1 = att1 * uLight.kD * (nD1 * base);
    float s1 = pow(max(dot(viewDirection, reflect(-lightDirection, normal)), 0.0), uMaterial.shine);
    vec3 resS1 = att1 * uLight.kS * (s1 * uMaterial.kS);

    // eksplozija (isto kao blic)
    vec3 lightDirection2 = normalize(uLight2.pos - chFragPos);
    float d2 = length(uLight2.pos - chFragPos);
    float att2 = 1.0 / (1.0 + d2 * d2 / (uLight2.radius * uLight2.radius));
    float nD2 = max(dot(normal, lightDirection2), 0.0);
    vec3 resD2 = att2 * uLight2.kD * (nD2 * base);
    float s2 = pow(max(dot(viewDirection, reflect(-lightDirection2, normal)), 0.0), uMaterial.shine);
    vec3 resS2 = att2 * uLight2.kS * (s2 * uMaterial.kS);

    vec3 result = resA + resD + resS + resD1 + resS1 + resD2 + resS2;

    //outCol = vec4(result, 1.0);
    outCol = vec4(pow(result, vec3(1.0 / 2.2)), 1.0);   // gama korekcija 
}