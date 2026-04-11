#version 460
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;

layout(location = 0) out vec3 fragNormal;

layout(binding = 0, set = 0) uniform ViewUBO {
    mat4 view;
    mat4 projection;
    vec4 cameraPosition;
    float near;
    float far;
} viewUbo;

// SSBO (matrices)
layout(location = 2) in vec4 m0;
layout(location = 3) in vec4 m1;
layout(location = 4) in vec4 m2;
layout(location = 5) in vec4 m3;

void main() {
    // gl_Position = viewUbo.projection * viewUbo.view * vec4(inPosition, 1.0);
    // fragNormal = inNormal;
    //mat4 model = mat4(m0, m1, m2, m3);
    mat4 model = mat4(
        m0,
        m1,
        m2,
        m3
    );
    gl_Position = viewUbo.projection * viewUbo.view * model * vec4(inPosition, 1.0);
}
