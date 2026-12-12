#include "render/Renderer.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>

#include "core/Log.h"

namespace sosage {

namespace {

const char* LitVertex = R"(#version 450 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
uniform mat4 uModel;
uniform mat4 uViewProj;
uniform mat3 uNormalMat;
out vec3 vWorld;
out vec3 vNormal;
out vec2 vUV;
void main() {
    vec4 w = uModel * vec4(aPos, 1.0);
    vWorld = w.xyz;
    vNormal = normalize(uNormalMat * aNormal);
    vUV = aUV;
    gl_Position = uViewProj * w;
}
)";

const char* LitFragment = R"(#version 450 core
in vec3 vWorld;
in vec3 vNormal;
in vec2 vUV;
out vec4 oColor;
uniform vec3 uCamPos;
uniform vec3 uAlbedo;
uniform float uMetallic;
uniform float uRoughness;
uniform int uChecker;
uniform int uLightCount;
uniform vec4 uLightPos[16];
uniform vec4 uLightColor[16];
uniform vec3 uSkyColor;
uniform vec3 uGroundColor;
const float PI = 3.14159265359;

float DistributionGGX(float NoH, float a) {
    float a2 = a * a;
    float d = NoH * NoH * (a2 - 1.0) + 1.0;
    return a2 / (PI * d * d);
}

float GeometrySchlick(float NoX, float k) {
    return NoX / (NoX * (1.0 - k) + k);
}

float GeometrySmith(float NoV, float NoL, float roughness) {
    float r = roughness + 1.0;
    float k = (r * r) / 8.0;
    return GeometrySchlick(NoV, k) * GeometrySchlick(NoL, k);
}

vec3 FresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

vec3 ACES(vec3 x) {
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

void main() {
    vec3 N = normalize(vNormal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(uCamPos - vWorld);
    vec3 albedo = uAlbedo;
    if (uChecker != 0) {
        vec2 c = floor(vWorld.xz);
        albedo *= mix(0.78, 1.0, mod(c.x + c.y, 2.0));
    }
    float rough = clamp(uRoughness, 0.04, 1.0);
    float a = rough * rough;
    vec3 F0 = mix(vec3(0.04), albedo, uMetallic);
    float NoV = max(dot(N, V), 1e-4);
    vec3 Lo = vec3(0.0);
    for (int i = 0; i < uLightCount; ++i) {
        vec3 L;
        float att = 1.0;
        if (uLightPos[i].w < 0.5) {
            L = normalize(uLightPos[i].xyz);
        } else {
            vec3 d = uLightPos[i].xyz - vWorld;
            float dist = length(d);
            L = d / max(dist, 1e-4);
            float f = clamp(1.0 - pow(dist / uLightColor[i].w, 4.0), 0.0, 1.0);
            att = f * f / (dist * dist + 1.0);
        }
        float NoL = max(dot(N, L), 0.0);
        if (NoL <= 0.0) continue;
        vec3 H = normalize(V + L);
        float NoH = max(dot(N, H), 0.0);
        float VoH = max(dot(V, H), 0.0);
        float D = DistributionGGX(NoH, a);
        float G = GeometrySmith(NoV, NoL, rough);
        vec3 F = FresnelSchlick(VoH, F0);
        vec3 spec = D * G * F / max(4.0 * NoV * NoL, 1e-4);
        vec3 kd = (1.0 - F) * (1.0 - uMetallic);
        Lo += (kd * albedo / PI + spec) * uLightColor[i].rgb * att * NoL;
    }
    float hemi = N.y * 0.5 + 0.5;
    vec3 ambient = mix(uGroundColor, uSkyColor, hemi) * albedo * (1.0 - uMetallic * 0.9);
    vec3 color = ACES(ambient + Lo);
    color = pow(color, vec3(1.0 / 2.2));
    oColor = vec4(color, 1.0);
}
)";

const char* LineVertex = R"(#version 450 core
layout(location = 0) in vec3 aPos;
uniform mat4 uModel;
uniform mat4 uViewProj;
out vec3 vWorld;
void main() {
    vec4 w = uModel * vec4(aPos, 1.0);
    vWorld = w.xyz;
    gl_Position = uViewProj * w;
}
)";

const char* LineFragment = R"(#version 450 core
in vec3 vWorld;
out vec4 oColor;
uniform vec4 uColor;
uniform vec3 uCamPos;
uniform float uFadeStart;
uniform float uFadeEnd;
void main() {
    float d = length(vWorld.xz - uCamPos.xz);
    float f = 1.0 - smoothstep(uFadeStart, uFadeEnd, d);
    oColor = vec4(uColor.rgb, uColor.a * f);
}
)";

GLuint CompileStage(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        Log::Error(std::string("Shader compile failed: ") + log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint BuildProgram(const char* vertexSource, const char* fragmentSource) {
    GLuint vs = CompileStage(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = CompileStage(GL_FRAGMENT_SHADER, fragmentSource);
    if (!vs || !fs) {
        return 0;
    }
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    GLint ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[2048];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        Log::Error(std::string("Program link failed: ") + log);
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

GLint Loc(GLuint program, const char* name) {
    return glGetUniformLocation(program, name);
}

void SetMat4(GLuint program, const char* name, const glm::mat4& m) {
    glUniformMatrix4fv(Loc(program, name), 1, GL_FALSE, glm::value_ptr(m));
}

void SetVec3(GLuint program, const char* name, const glm::vec3& v) {
    glUniform3fv(Loc(program, name), 1, glm::value_ptr(v));
}

void SetVec4(GLuint program, const char* name, const glm::vec4& v) {
    glUniform4fv(Loc(program, name), 1, glm::value_ptr(v));
}

}

bool Renderer::Init() {
    lit_ = BuildProgram(LitVertex, LitFragment);
    line_ = BuildProgram(LineVertex, LineFragment);
    if (!lit_ || !line_) {
        return false;
    }
    for (int i = 0; i < static_cast<int>(Primitive::Count); ++i) {
        meshes_[i].Upload(BuildPrimitive(static_cast<Primitive>(i)));
    }

    std::vector<float> lines;
    const int extent = 100;
    auto addLine = [&lines](float x0, float z0, float x1, float z1) {
        lines.insert(lines.end(), {x0, 0.0f, z0, x1, 0.0f, z1});
    };
    for (int i = -extent; i <= extent; ++i) {
        if (i == 0 || i % 10 == 0) continue;
        addLine(static_cast<float>(i), -extent, static_cast<float>(i), extent);
        addLine(-extent, static_cast<float>(i), extent, static_cast<float>(i));
    }
    minorCount_ = static_cast<GLsizei>(lines.size() / 3);
    for (int i = -extent; i <= extent; i += 10) {
        if (i == 0) continue;
        addLine(static_cast<float>(i), -extent, static_cast<float>(i), extent);
        addLine(-extent, static_cast<float>(i), extent, static_cast<float>(i));
    }
    majorCount_ = static_cast<GLsizei>(lines.size() / 3) - minorCount_;
    addLine(-extent, 0, extent, 0);
    addLine(0, -extent, 0, extent);

    glCreateVertexArrays(1, &gridVao_);
    glCreateBuffers(1, &gridVbo_);
    glNamedBufferData(gridVbo_, static_cast<GLsizeiptr>(lines.size() * sizeof(float)), lines.data(), GL_STATIC_DRAW);
    glVertexArrayVertexBuffer(gridVao_, 0, gridVbo_, 0, 3 * sizeof(float));
    glEnableVertexArrayAttrib(gridVao_, 0);
    glVertexArrayAttribFormat(gridVao_, 0, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribBinding(gridVao_, 0, 0);
    return true;
}

void Renderer::Shutdown() {
    for (auto& mesh : meshes_) {
        mesh.Destroy();
    }
    if (gridVao_) glDeleteVertexArrays(1, &gridVao_);
    if (gridVbo_) glDeleteBuffers(1, &gridVbo_);
    if (lit_) glDeleteProgram(lit_);
    if (line_) glDeleteProgram(line_);
    gridVao_ = gridVbo_ = lit_ = line_ = 0;
}

void Renderer::Render(Scene& scene, const RenderView& view, Framebuffer& target, uint32_t selectedId, bool drawGrid) {
    target.Bind();
    glViewport(0, 0, target.Width(), target.Height());
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glClearColor(0.11f, 0.12f, 0.14f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    const glm::mat4 viewProj = view.proj * view.view;

    glm::vec4 lightPos[16];
    glm::vec4 lightColor[16];
    int lightCount = 0;
    for (const auto& entity : scene.Entities()) {
        if (!entity->active || entity->pendingDestroy || !entity->light || lightCount >= 16) {
            continue;
        }
        const Light& light = *entity->light;
        glm::vec3 color = light.color * light.intensity;
        if (light.type == LightType::Directional) {
            lightPos[lightCount] = glm::vec4(-entity->transform.Forward(), 0.0f);
        } else {
            lightPos[lightCount] = glm::vec4(entity->transform.position, 1.0f);
        }
        lightColor[lightCount] = glm::vec4(color, light.range);
        ++lightCount;
    }

    glUseProgram(lit_);
    SetMat4(lit_, "uViewProj", viewProj);
    SetVec3(lit_, "uCamPos", view.position);
    SetVec3(lit_, "uSkyColor", glm::vec3(0.30f, 0.38f, 0.50f));
    SetVec3(lit_, "uGroundColor", glm::vec3(0.12f, 0.11f, 0.10f));
    glUniform1i(Loc(lit_, "uLightCount"), lightCount);
    if (lightCount > 0) {
        glUniform4fv(Loc(lit_, "uLightPos"), lightCount, glm::value_ptr(lightPos[0]));
        glUniform4fv(Loc(lit_, "uLightColor"), lightCount, glm::value_ptr(lightColor[0]));
    }

    for (const auto& entity : scene.Entities()) {
        if (!entity->active || entity->pendingDestroy || !entity->mesh) {
            continue;
        }
        const MeshRenderer& mesh = *entity->mesh;
        glm::mat4 model = entity->transform.Matrix();
        glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));
        SetMat4(lit_, "uModel", model);
        glUniformMatrix3fv(Loc(lit_, "uNormalMat"), 1, GL_FALSE, glm::value_ptr(normalMat));
        SetVec3(lit_, "uAlbedo", mesh.color);
        glUniform1f(Loc(lit_, "uMetallic"), mesh.metallic);
        glUniform1f(Loc(lit_, "uRoughness"), mesh.roughness);
        glUniform1i(Loc(lit_, "uChecker"), mesh.primitive == Primitive::Plane ? 1 : 0);
        meshes_[static_cast<int>(mesh.primitive)].Draw();
    }

    if (drawGrid) {
        DrawGrid(view);
    }
    if (selectedId != 0) {
        if (const Entity* selected = scene.Find(selectedId)) {
            DrawSelection(*selected, view);
        }
    }

    glBindVertexArray(0);
    glUseProgram(0);
    target.Unbind();
}

void Renderer::DrawGrid(const RenderView& view) {
    glUseProgram(line_);
    SetMat4(line_, "uModel", glm::mat4(1.0f));
    SetMat4(line_, "uViewProj", view.proj * view.view);
    SetVec3(line_, "uCamPos", view.position);
    glUniform1f(Loc(line_, "uFadeStart"), 20.0f);
    glUniform1f(Loc(line_, "uFadeEnd"), 90.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glBindVertexArray(gridVao_);
    SetVec4(line_, "uColor", glm::vec4(1.0f, 1.0f, 1.0f, 0.08f));
    glDrawArrays(GL_LINES, 0, minorCount_);
    SetVec4(line_, "uColor", glm::vec4(1.0f, 1.0f, 1.0f, 0.2f));
    glDrawArrays(GL_LINES, minorCount_, majorCount_);
    GLint axisStart = minorCount_ + majorCount_;
    SetVec4(line_, "uColor", glm::vec4(0.9f, 0.25f, 0.25f, 0.8f));
    glDrawArrays(GL_LINES, axisStart, 2);
    SetVec4(line_, "uColor", glm::vec4(0.3f, 0.45f, 0.95f, 0.8f));
    glDrawArrays(GL_LINES, axisStart + 2, 2);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
}

void Renderer::DrawSelection(const Entity& entity, const RenderView& view) {
    glUseProgram(line_);
    SetMat4(line_, "uViewProj", view.proj * view.view);
    SetVec3(line_, "uCamPos", view.position);
    glUniform1f(Loc(line_, "uFadeStart"), 1.0e6f);
    glUniform1f(Loc(line_, "uFadeEnd"), 2.0e6f);
    glDisable(GL_CULL_FACE);
    glEnable(GL_POLYGON_OFFSET_LINE);
    glPolygonOffset(-1.0f, -1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    if (entity.mesh) {
        SetMat4(line_, "uModel", entity.transform.Matrix());
        SetVec4(line_, "uColor", glm::vec4(1.0f, 0.62f, 0.15f, 1.0f));
        meshes_[static_cast<int>(entity.mesh->primitive)].Draw();
    } else {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), entity.transform.position);
        model = glm::scale(model, glm::vec3(0.5f));
        SetMat4(line_, "uModel", model);
        SetVec4(line_, "uColor", entity.camera ? glm::vec4(0.4f, 0.9f, 1.0f, 1.0f) : glm::vec4(1.0f, 0.9f, 0.3f, 1.0f));
        meshes_[static_cast<int>(Primitive::Sphere)].Draw();
    }
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_POLYGON_OFFSET_LINE);
    glEnable(GL_CULL_FACE);
}

}
