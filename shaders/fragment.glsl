#version 330 core

in vec3 fragmentNormal;
in vec3 fragmentPosition;
in vec2 fragmentTexCoord;

out vec4 color;

uniform vec3 lightPosition;
uniform vec3 cameraPosition;

uniform sampler2D exteriorTexture;
uniform sampler2D interiorTexture;
uniform int useExteriorTexture;
uniform int useInteriorTexture;

vec3 evaluateLight(
    vec3 normal,
    vec3 viewDirection,
    vec3 lightDirection,
    vec3 lightColor,
    vec3 albedo,
    float shininess,
    float specularStrength)
{
    float nDotL = max(dot(normal, lightDirection), 0.0);
    vec3 diffuse = albedo * lightColor * nDotL;

    vec3 halfwayDirection = normalize(lightDirection + viewDirection);
    float spec = pow(max(dot(normal, halfwayDirection), 0.0), shininess);
    vec3 specular = lightColor * specularStrength * spec * smoothstep(0.0, 0.15, nDotL);

    return diffuse + specular;
}

void main()
{
    vec3 normal = normalize(fragmentNormal);
    vec3 viewDirection = normalize(cameraPosition - fragmentPosition);

    // Render both exterior and interior walls with correctly oriented normals
    bool isFrontFace = gl_FrontFacing;
    if (!isFrontFace)
    {
        normal = -normal;
    }

    // Rotate UV so horizontal growth bands run around the cross-section ring
    vec2 shellUv = vec2(fragmentTexCoord.y, fragmentTexCoord.x);

    vec3 exteriorSample = (useExteriorTexture != 0)
        ? texture(exteriorTexture, shellUv).rgb
        : vec3(0.82, 0.65, 0.44);

    vec3 interiorSample = (useInteriorTexture != 0)
        ? texture(interiorTexture, shellUv).rgb
        : vec3(0.86, 0.76, 0.68);

    // Convert sRGB albedo to linear lighting space
    vec3 exteriorColor = pow(exteriorSample, vec3(2.2));
    vec3 interiorColor = pow(interiorSample, vec3(2.2));

    float nDotV = max(dot(normal, viewDirection), 0.0);
    float fresnel = pow(1.0 - nDotV, 3.0);

    vec3 albedo = isFrontFace ? exteriorColor : interiorColor;

    // Distinct material response: satin textured exterior vs. lustrous pearly interior
    if (!isFrontFace)
    {
        vec3 pearlTint = mix(
            vec3(0.95, 0.85, 0.88),
            vec3(0.80, 0.90, 0.92),
            smoothstep(0.0, 0.8, 1.0 - nDotV)
        );
        albedo = mix(albedo, albedo * pearlTint, 0.35);
    }

    float shininess = isFrontFace ? 36.0 : 64.0;
    float specularStrength = isFrontFace ? 0.24 : 0.36;
    float ambientScale = isFrontFace ? 1.0 : 0.76;

    // Hemisphere ambient lighting (cool sky above, warm dark bounce below)
    float hemiFactor = normal.z * 0.5 + 0.5;
    vec3 skyAmbient = vec3(0.20, 0.24, 0.30);
    vec3 groundAmbient = vec3(0.10, 0.08, 0.06);
    vec3 ambient = albedo * mix(groundAmbient, skyAmbient, hemiFactor) * ambientScale;

    // Key light (warm studio light from lightPosition)
    vec3 keyDirection = normalize(lightPosition - fragmentPosition);
    vec3 keyColor = vec3(1.0, 0.94, 0.86) * 1.40;
    vec3 lighting = evaluateLight(
        normal, viewDirection, keyDirection, keyColor,
        albedo, shininess, specularStrength
    );

    // Fill light (cool soft light to reveal shadow side from any angle)
    vec3 fillDirection = normalize(vec3(-7.0, 6.0, 4.0) - fragmentPosition);
    vec3 fillColor = vec3(0.62, 0.74, 0.95) * 0.44;
    lighting += evaluateLight(
        normal, viewDirection, fillDirection, fillColor,
        albedo, shininess, specularStrength * 0.35
    );

    // Back/rim directional light for silhouette separation
    vec3 backDirection = normalize(vec3(-2.0, -8.0, 4.0) - fragmentPosition);
    vec3 backColor = vec3(0.95, 0.86, 0.75) * 0.34;
    lighting += evaluateLight(
        normal, viewDirection, backDirection, backColor,
        albedo, shininess, specularStrength * 0.45
    );

    // Subtle Fresnel rim highlight (iridescent sheen on the interior nacre)
    vec3 rimColor = isFrontFace
        ? vec3(0.72, 0.78, 0.88)
        : vec3(0.90, 0.82, 0.86);
    vec3 rim = rimColor * fresnel * (isFrontFace ? 0.13 : 0.14);

    vec3 linearColor = ambient + lighting + rim;

    // Soft Reinhard tone mapping + gamma correction to sRGB
    vec3 mapped = linearColor * (1.0 + linearColor / 4.84) / (1.0 + linearColor);
    vec3 finalColor = pow(clamp(mapped, 0.0, 1.0), vec3(1.0 / 2.2));

    color = vec4(finalColor, 1.0);
}