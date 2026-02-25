#version 330 core

uniform vec3 object_color;
uniform float u_occupancy;

out vec4 frag_color;

void main()
{
    vec3 emptyColor = object_color;
    vec3 fullColor = vec3(1.0, 1.0, 0.0);

    vec3 finalColor = mix(emptyColor, fullColor, u_occupancy);
    frag_color = vec4(finalColor, 1.0);
}