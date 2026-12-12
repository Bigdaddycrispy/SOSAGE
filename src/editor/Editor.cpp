#include "editor/Editor.h"

#include <GLFW/glfw3.h>
#include <glad/gl.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "core/Input.h"
#include "core/Log.h"
#include "imgui.h"
#include "imgui_internal.h"

namespace sosage {

glm::vec3 EditorCamera::Forward() const {
    float yawRad = glm::radians(yaw);
    float pitchRad = glm::radians(pitch);
    return glm::normalize(glm::vec3(std::cos(pitchRad) * std::cos(yawRad), std::sin(pitchRad), std::cos(pitchRad) * std::sin(yawRad)));
}

namespace {

void APIENTRY GLDebugCallback(GLenum, GLenum type, GLuint, GLenum severity, GLsizei, const GLchar* message, const void*) {
    if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) {
        return;
    }
    if (type == GL_DEBUG_TYPE_ERROR) {
        Log::Error(std::string("GL: ") + message);
    } else {
        Log::Warn(std::string("GL: ") + message);
    }
}

void ApplyStyle() {
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 3.0f;
    style.FrameRounding = 3.0f;
    style.TabRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.FramePadding = ImVec2(6.0f, 4.0f);
    style.ItemSpacing = ImVec2(8.0f, 5.0f);
    ImVec4* c = style.Colors;
    c[ImGuiCol_WindowBg] = ImVec4(0.10f, 0.10f, 0.11f, 1.0f);
    c[ImGuiCol_ChildBg] = ImVec4(0.10f, 0.10f, 0.11f, 1.0f);
    c[ImGuiCol_TitleBg] = ImVec4(0.08f, 0.08f, 0.09f, 1.0f);
    c[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.12f, 0.13f, 1.0f);
    c[ImGuiCol_Header] = ImVec4(0.55f, 0.30f, 0.14f, 0.55f);
    c[ImGuiCol_HeaderHovered] = ImVec4(0.70f, 0.38f, 0.16f, 0.70f);
    c[ImGuiCol_HeaderActive] = ImVec4(0.80f, 0.44f, 0.18f, 0.85f);
    c[ImGuiCol_Tab] = ImVec4(0.14f, 0.14f, 0.15f, 1.0f);
    c[ImGuiCol_TabHovered] = ImVec4(0.70f, 0.38f, 0.16f, 0.80f);
    c[ImGuiCol_TabSelected] = ImVec4(0.55f, 0.30f, 0.14f, 1.0f);
    c[ImGuiCol_CheckMark] = ImVec4(0.95f, 0.60f, 0.25f, 1.0f);
    c[ImGuiCol_SliderGrab] = ImVec4(0.85f, 0.50f, 0.20f, 1.0f);
    c[ImGuiCol_DockingPreview] = ImVec4(0.85f, 0.50f, 0.20f, 0.60f);
}

}

bool Editor::Init() {
    if (!glfwInit()) {
        Log::Error("Failed to initialise GLFW. HEY! DON'T GO OPEN A GIT ISSUE!!! IT'S OPEN SOURCE, DO IT FOR ME!");
        return false;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifndef NDEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif
    window_ = glfwCreateWindow(1600, 900, "SOSAGE Editor", nullptr, nullptr);
    if (!window_) {
        Log::Error("HOW? Failed to create a window with an OpenGL 4.5 core context");
        glfwTerminate();
        return false;
    }
    glfwMakeContextCurrent(window_);
    glfwSwapInterval(1);
    if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
        Log::Error("Failed to load OpenGL functions");
        return false;
    }
    Log::Info(std::string("OpenGL ") + reinterpret_cast<const char*>(glGetString(GL_VERSION)));
    Log::Info(std::string("GPU ") + reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glDebugMessageCallback(GLDebugCallback, nullptr);
#endif

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable | ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = "sosage_layout.ini";
    ApplyStyle();
    ImGui_ImplGlfw_InitForOpenGL(window_, true);
    ImGui_ImplOpenGL3_Init("#version 450");

    if (!renderer_.Init()) {
        Log::Error("Renderer failed to initialise");
        return false;
    }
    scene_ = std::make_unique<Scene>();
    BuildDefaultScene();
    glfwGetCursorPos(window_, &lastCursor_.x, &lastCursor_.y);
    Log::Info("Boom, now ya got a gaem engine. It's unity controls.");
    return true;
}

void Editor::Shutdown() {
    if (playing_) {
        scene_->StopScripts();
    }
    framebuffer_.Destroy();
    renderer_.Shutdown();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    if (window_) {
        glfwDestroyWindow(window_);
    }
    glfwTerminate();
}

void Editor::BuildDefaultScene() {
    Entity& ground = scene_->CreatePrimitive(Primitive::Plane, "Ground");
    ground.transform.scale = glm::vec3(40.0f, 1.0f, 40.0f);
    ground.mesh->color = glm::vec3(0.55f, 0.57f, 0.60f);
    ground.mesh->roughness = 0.9f;

    Entity& cube = scene_->CreatePrimitive(Primitive::Cube, "Cube");
    cube.transform.position = glm::vec3(-2.0f, 0.5f, 0.0f);
    cube.mesh->color = glm::vec3(0.85f, 0.35f, 0.25f);
    scene_->AddScript(cube, "Spinner");

    Entity& sphere = scene_->CreatePrimitive(Primitive::Sphere, "Sphere");
    sphere.transform.position = glm::vec3(0.0f, 1.0f, 0.0f);
    sphere.mesh->color = glm::vec3(0.95f, 0.85f, 0.35f);
    sphere.mesh->metallic = 1.0f;
    sphere.mesh->roughness = 0.25f;
    scene_->AddScript(sphere, "Bobber");

    Entity& cylinder = scene_->CreatePrimitive(Primitive::Cylinder, "Cylinder");
    cylinder.transform.position = glm::vec3(2.0f, 0.5f, 0.0f);
    cylinder.mesh->color = glm::vec3(0.30f, 0.65f, 0.90f);
    cylinder.mesh->roughness = 0.35f;
    scene_->AddScript(cylinder, "WasdMover");

    Entity& cone = scene_->CreatePrimitive(Primitive::Cone, "Cone");
    cone.transform.position = glm::vec3(4.0f, 0.5f, -1.0f);
    cone.mesh->color = glm::vec3(0.45f, 0.80f, 0.45f);

    Entity& sun = scene_->Create("Sun");
    Light sunLight;
    sunLight.type = LightType::Directional;
    sunLight.color = glm::vec3(1.0f, 0.95f, 0.85f);
    sunLight.intensity = 3.0f;
    sun.light = sunLight;
    sun.transform.position = glm::vec3(0.0f, 6.0f, 0.0f);
    sun.transform.rotation = glm::vec3(-50.0f, -30.0f, 0.0f);

    Entity& lamp = scene_->Create("Lamp");
    Light lampLight;
    lampLight.color = glm::vec3(1.0f, 0.65f, 0.35f);
    lampLight.intensity = 30.0f;
    lamp.light = lampLight;
    lamp.transform.position = glm::vec3(1.0f, 2.2f, 2.0f);

    Entity& camera = scene_->Create("Main Camera");
    camera.camera = Camera{};
    camera.transform.position = glm::vec3(0.0f, 2.5f, 8.0f);
    camera.transform.rotation = glm::vec3(-12.0f, 0.0f, 0.0f);
}

void Editor::Play() {
    if (playing_) {
        return;
    }
    snapshot_ = scene_->Clone();
    scene_->StartScripts();
    playing_ = true;
    Log::Info("Play mode started");
}

void Editor::Stop() {
    if (!playing_) {
        return;
    }
    scene_->StopScripts();
    scene_ = std::move(snapshot_);
    playing_ = false;
    GetInputState() = InputState{};
    if (selected_ != 0 && !scene_->Find(selected_)) {
        selected_ = 0;
    }
    Log::Info("Play mode stopped");
}

void Editor::Run() {
    double last = glfwGetTime();
    while (!glfwWindowShouldClose(window_)) {
        glfwPollEvents();
        if (glfwGetWindowAttrib(window_, GLFW_ICONIFIED)) {
            glfwWaitEventsTimeout(0.1);
            last = glfwGetTime();
            continue;
        }
        double now = glfwGetTime();
        frameDt_ = static_cast<float>(std::min(now - last, 0.1));
        last = now;

        UpdateGame(frameDt_);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        DrawUI();
        ImGui::Render();

        int width = 0;
        int height = 0;
        glfwGetFramebufferSize(window_, &width, &height);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, width, height);
        glClearColor(0.07f, 0.07f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window_);
    }
}

void Editor::UpdateGame(float dt) {
    InputState& input = GetInputState();
    double cx = 0.0;
    double cy = 0.0;
    glfwGetCursorPos(window_, &cx, &cy);
    if (playing_ && viewportFocused_) {
        for (int key = GLFW_KEY_SPACE; key <= GLFW_KEY_LAST && key < 512; ++key) {
            input.keys[key] = glfwGetKey(window_, key) == GLFW_PRESS;
        }
        for (int button = 0; button < 8; ++button) {
            input.mouseButtons[button] = glfwGetMouseButton(window_, button) == GLFW_PRESS;
        }
        input.mouseDelta = glm::vec2(static_cast<float>(cx - lastCursor_.x), static_cast<float>(cy - lastCursor_.y));
    } else {
        input = InputState{};
    }
    lastCursor_ = glm::dvec2(cx, cy);

    if (playing_) {
        scene_->UpdateScripts(dt);
    }
    scene_->ProcessDestroys();
    if (selected_ != 0 && !scene_->Find(selected_)) {
        selected_ = 0;
    }
}

void Editor::DrawUI() {
    DrawMenuBar();
    DrawDockHost();
    DrawHierarchy();
    DrawInspector();
    DrawViewport();
    DrawConsole();
}

void Editor::AddEntityMenu() {
    Entity* created = nullptr;
    if (ImGui::MenuItem("Empty")) {
        created = &scene_->Create("Empty");
    }
    ImGui::Separator();
    for (int i = 0; i < static_cast<int>(Primitive::Count); ++i) {
        Primitive primitive = static_cast<Primitive>(i);
        if (ImGui::MenuItem(PrimitiveName(primitive))) {
            created = &scene_->CreatePrimitive(primitive, PrimitiveName(primitive));
            if (primitive == Primitive::Plane) {
                created->transform.scale = glm::vec3(10.0f, 1.0f, 10.0f);
            }
        }
    }
    ImGui::Separator();
    if (ImGui::MenuItem("Point Light")) {
        created = &scene_->Create("Point Light");
        created->light = Light{};
        created->transform.position = glm::vec3(0.0f, 2.0f, 0.0f);
    }
    if (ImGui::MenuItem("Directional Light")) {
        created = &scene_->Create("Directional Light");
        Light light;
        light.type = LightType::Directional;
        light.intensity = 3.0f;
        created->light = light;
        created->transform.position = glm::vec3(0.0f, 5.0f, 0.0f);
        created->transform.rotation = glm::vec3(-50.0f, -30.0f, 0.0f);
    }
    if (ImGui::MenuItem("Camera")) {
        created = &scene_->Create("Camera");
        created->camera = Camera{};
        created->transform.position = camera_.position;
        created->transform.rotation = glm::vec3(camera_.pitch, -90.0f - camera_.yaw, 0.0f);
    }
    if (created) {
        selected_ = created->id;
    }
}

void Editor::DrawMenuBar() {
    if (!ImGui::BeginMainMenuBar()) {
        return;
    }
    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Quit")) {
            glfwSetWindowShouldClose(window_, GLFW_TRUE);
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Entity")) {
        AddEntityMenu();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Scene")) {
        if (ImGui::MenuItem("Play", nullptr, false, !playing_)) Play();
        if (ImGui::MenuItem("Stop", nullptr, false, playing_)) Stop();
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();
}

void Editor::BuildDefaultLayout(unsigned int dockId, float width, float height) {
    ImGui::DockBuilderRemoveNode(dockId);
    ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dockId, ImVec2(width, height));
    ImGuiID center = dockId;
    ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.18f, nullptr, &center);
    ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.24f, nullptr, &center);
    ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.24f, nullptr, &center);
    ImGui::DockBuilderDockWindow("Hierarchy", left);
    ImGui::DockBuilderDockWindow("Inspector", right);
    ImGui::DockBuilderDockWindow("Console", bottom);
    ImGui::DockBuilderDockWindow("Viewport", center);
    ImGui::DockBuilderFinish(dockId);
}

void Editor::DrawDockHost() {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos);
    ImGui::SetNextWindowSize(viewport->WorkSize);
    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus |
                             ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoBackground;
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::Begin("DockHost", nullptr, flags);
    ImGui::PopStyleVar(3);
    ImGuiID dockId = ImGui::GetID("SosageDock");
    if (ImGui::DockBuilderGetNode(dockId) == nullptr) {
        BuildDefaultLayout(dockId, viewport->WorkSize.x, viewport->WorkSize.y);
    }
    ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_None);
    ImGui::End();
}

void Editor::DrawHierarchy() {
    ImGui::Begin("Hierarchy");
    if (ImGui::Button("+ Add")) {
        ImGui::OpenPopup("AddEntityPopup");
    }
    if (ImGui::BeginPopup("AddEntityPopup")) {
        AddEntityMenu();
        ImGui::EndPopup();
    }
    ImGui::Separator();

    uint32_t duplicateId = 0;
    uint32_t deleteId = 0;
    for (const auto& entity : scene_->Entities()) {
        if (entity->pendingDestroy) {
            continue;
        }
        ImGui::PushID(static_cast<int>(entity->id));
        std::string label = entity->name;
        if (!entity->active) {
            label += " (disabled)";
        }
        if (ImGui::Selectable(label.c_str(), entity->id == selected_)) {
            selected_ = entity->id;
        }
        if (ImGui::BeginPopupContextItem()) {
            selected_ = entity->id;
            if (ImGui::MenuItem("Duplicate")) duplicateId = entity->id;
            if (ImGui::MenuItem("Delete")) deleteId = entity->id;
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
    if (ImGui::IsWindowFocused() && ImGui::IsKeyPressed(ImGuiKey_Delete) && selected_ != 0) {
        deleteId = selected_;
    }
    if (duplicateId != 0) {
        selected_ = scene_->Duplicate(duplicateId).id;
    }
    if (deleteId != 0) {
        scene_->Destroy(deleteId);
    }
    ImGui::End();
}

void Editor::DrawInspector() {
    ImGui::Begin("Inspector");
    Entity* entity = selected_ ? scene_->Find(selected_) : nullptr;
    if (!entity) {
        ImGui::TextDisabled("Nothing selected");
        ImGui::End();
        return;
    }

    char nameBuffer[128];
    std::snprintf(nameBuffer, sizeof(nameBuffer), "%s", entity->name.c_str());
    if (ImGui::InputText("Name", nameBuffer, sizeof(nameBuffer))) {
        entity->name = nameBuffer;
    }
    ImGui::Checkbox("Active", &entity->active);

    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::DragFloat3("Position", &entity->transform.position.x, 0.05f);
        ImGui::DragFloat3("Rotation", &entity->transform.rotation.x, 0.5f);
        ImGui::DragFloat3("Scale", &entity->transform.scale.x, 0.02f);
    }

    bool removeMesh = false;
    if (entity->mesh && ImGui::CollapsingHeader("Mesh Renderer", ImGuiTreeNodeFlags_DefaultOpen)) {
        MeshRenderer& mesh = *entity->mesh;
        int current = static_cast<int>(mesh.primitive);
        if (ImGui::BeginCombo("Shape", PrimitiveName(mesh.primitive))) {
            for (int i = 0; i < static_cast<int>(Primitive::Count); ++i) {
                if (ImGui::Selectable(PrimitiveName(static_cast<Primitive>(i)), i == current)) {
                    mesh.primitive = static_cast<Primitive>(i);
                }
            }
            ImGui::EndCombo();
        }
        ImGui::ColorEdit3("Color", &mesh.color.x);
        ImGui::SliderFloat("Metallic", &mesh.metallic, 0.0f, 1.0f);
        ImGui::SliderFloat("Roughness", &mesh.roughness, 0.04f, 1.0f);
        removeMesh = ImGui::SmallButton("Remove Mesh Renderer");
    }

    bool removeLight = false;
    if (entity->light && ImGui::CollapsingHeader("Light", ImGuiTreeNodeFlags_DefaultOpen)) {
        Light& light = *entity->light;
        int type = static_cast<int>(light.type);
        if (ImGui::Combo("Type", &type, "Directional\0Point\0")) {
            light.type = static_cast<LightType>(type);
        }
        ImGui::ColorEdit3("Light Color", &light.color.x);
        ImGui::DragFloat("Intensity", &light.intensity, 0.1f, 0.0f, 1000.0f);
        if (light.type == LightType::Point) {
            ImGui::DragFloat("Range", &light.range, 0.1f, 0.1f, 500.0f);
        }
        removeLight = ImGui::SmallButton("Remove Light");
    }

    bool removeCamera = false;
    if (entity->camera && ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) {
        Camera& camera = *entity->camera;
        ImGui::SliderFloat("FOV", &camera.fovDegrees, 20.0f, 120.0f);
        ImGui::DragFloat("Near", &camera.nearPlane, 0.01f, 0.01f, 10.0f);
        ImGui::DragFloat("Far", &camera.farPlane, 1.0f, 10.0f, 5000.0f);
        removeCamera = ImGui::SmallButton("Remove Camera");
    }

    int removeScript = -1;
    for (size_t i = 0; i < entity->scripts.size(); ++i) {
        ScriptSlot& slot = entity->scripts[i];
        ImGui::PushID(static_cast<int>(i));
        std::string header = "Script: " + slot.name;
        if (ImGui::CollapsingHeader(header.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
            std::vector<Property> properties;
            slot.instance->Properties(properties);
            for (Property& property : properties) {
                ImGui::DragFloat(property.name, property.value, property.speed, property.minValue, property.maxValue);
            }
            if (ImGui::SmallButton("Remove Script")) {
                removeScript = static_cast<int>(i);
            }
        }
        ImGui::PopID();
    }

    ImGui::Separator();
    if (ImGui::Button("Add Component")) {
        ImGui::OpenPopup("AddComponentPopup");
    }
    if (ImGui::BeginPopup("AddComponentPopup")) {
        if (!entity->mesh && ImGui::MenuItem("Mesh Renderer")) entity->mesh = MeshRenderer{};
        if (!entity->light && ImGui::MenuItem("Light")) entity->light = Light{};
        if (!entity->camera && ImGui::MenuItem("Camera")) entity->camera = Camera{};
        if (ImGui::BeginMenu("Script")) {
            for (const ScriptLanguage& language : ScriptLanguages()) {
                if (language.available) {
                    if (ImGui::BeginMenu(language.name)) {
                        for (const std::string& name : ScriptRegistry::Get().Names()) {
                            if (ImGui::MenuItem(name.c_str())) {
                                scene_->AddScript(*entity, name);
                                if (scene_->Running()) {
                                    scene_->StartScripts();
                                }
                            }
                        }
                        ImGui::EndMenu();
                    }
                } else {
                    std::string label = std::string(language.name) + " (not built yet)";
                    ImGui::MenuItem(label.c_str(), nullptr, false, false);
                }
            }
            ImGui::EndMenu();
        }
        ImGui::EndPopup();
    }

    if (removeMesh) entity->mesh.reset();
    if (removeLight) entity->light.reset();
    if (removeCamera) entity->camera.reset();
    if (removeScript >= 0) {
        ScriptSlot& slot = entity->scripts[static_cast<size_t>(removeScript)];
        if (slot.started) {
            slot.instance->OnStop();
        }
        entity->scripts.erase(entity->scripts.begin() + removeScript);
    }
    ImGui::End();
}

void Editor::UpdateFlyCamera(float dt) {
    ImGuiIO& io = ImGui::GetIO();
    if (!flying_ && viewportHovered_ && !playing_ && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        flying_ = true;
        glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
    if (!flying_) {
        return;
    }
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Right)) {
        flying_ = false;
        glfwSetInputMode(window_, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        return;
    }
    camera_.yaw += io.MouseDelta.x * 0.12f;
    camera_.pitch = std::clamp(camera_.pitch - io.MouseDelta.y * 0.12f, -89.0f, 89.0f);
    if (io.MouseWheel != 0.0f) {
        camera_.speed = std::clamp(camera_.speed * (1.0f + io.MouseWheel * 0.15f), 0.5f, 200.0f);
    }
    glm::vec3 forward = camera_.Forward();
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));
    glm::vec3 move(0.0f);
    if (ImGui::IsKeyDown(ImGuiKey_W)) move += forward;
    if (ImGui::IsKeyDown(ImGuiKey_S)) move -= forward;
    if (ImGui::IsKeyDown(ImGuiKey_D)) move += right;
    if (ImGui::IsKeyDown(ImGuiKey_A)) move -= right;
    if (ImGui::IsKeyDown(ImGuiKey_E)) move.y += 1.0f;
    if (ImGui::IsKeyDown(ImGuiKey_Q)) move.y -= 1.0f;
    if (glm::dot(move, move) > 0.0f) {
        float boost = ImGui::IsKeyDown(ImGuiKey_LeftShift) ? 3.0f : 1.0f;
        camera_.position += glm::normalize(move) * camera_.speed * boost * dt;
    }
}

void Editor::Pick(const glm::mat4& view, const glm::mat4& proj, const glm::vec2& mouse, const glm::vec2& size) {
    glm::vec2 ndc(mouse.x / size.x * 2.0f - 1.0f, 1.0f - mouse.y / size.y * 2.0f);
    glm::mat4 inverse = glm::inverse(proj * view);
    glm::vec4 nearPoint = inverse * glm::vec4(ndc, -1.0f, 1.0f);
    glm::vec4 farPoint = inverse * glm::vec4(ndc, 1.0f, 1.0f);
    glm::vec3 origin = glm::vec3(nearPoint) / nearPoint.w;
    glm::vec3 direction = glm::normalize(glm::vec3(farPoint) / farPoint.w - origin);

    float bestT = 1.0e30f;
    uint32_t best = 0;
    for (const auto& entity : scene_->Entities()) {
        if (!entity->active || entity->pendingDestroy) {
            continue;
        }
        if (entity->mesh) {
            glm::mat4 inverseModel = glm::inverse(entity->transform.Matrix());
            glm::vec3 o = glm::vec3(inverseModel * glm::vec4(origin, 1.0f));
            glm::vec3 d = glm::vec3(inverseModel * glm::vec4(direction, 0.0f));
            glm::vec3 half(0.5f);
            if (entity->mesh->primitive == Primitive::Plane) {
                half.y = 0.02f;
            }
            glm::vec3 t1 = (-half - o) / d;
            glm::vec3 t2 = (half - o) / d;
            glm::vec3 tmin = glm::min(t1, t2);
            glm::vec3 tmax = glm::max(t1, t2);
            float enter = std::max(std::max(tmin.x, tmin.y), tmin.z);
            float exit = std::min(std::min(tmax.x, tmax.y), tmax.z);
            if (exit >= std::max(enter, 0.0f)) {
                float t = std::max(enter, 0.0f);
                if (t < bestT) {
                    bestT = t;
                    best = entity->id;
                }
            }
        } else {
            glm::vec3 toEntity = entity->transform.position - origin;
            float t = glm::dot(toEntity, direction);
            if (t > 0.0f && glm::length(toEntity - direction * t) < 0.3f && t < bestT) {
                bestT = t;
                best = entity->id;
            }
        }
    }
    selected_ = best;
}

void Editor::DrawViewport() {
    ImGui::Begin("Viewport", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    if (!playing_) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.25f, 0.55f, 0.28f, 1.0f));
        if (ImGui::Button("  Play  ")) {
            Play();
        }
        ImGui::PopStyleColor();
    } else {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.25f, 0.22f, 1.0f));
        if (ImGui::Button("  Stop  ")) {
            Stop();
        }
        ImGui::PopStyleColor();
    }
    ImGui::SameLine();
    if (playing_) {
        ImGui::TextColored(ImVec4(0.45f, 0.9f, 0.5f, 1.0f), "Play mode active");
    } else {
        ImGui::TextDisabled("Edit mode   It just uses unity controls man idk what you want");
    }
    ImGui::SameLine(ImGui::GetContentRegionAvail().x - 70.0f + ImGui::GetCursorPosX());
    ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);

    ImVec2 avail = ImGui::GetContentRegionAvail();
    int width = static_cast<int>(avail.x);
    int height = static_cast<int>(avail.y);
    if (width < 8 || height < 8) {
        viewportHovered_ = false;
        viewportFocused_ = false;
        ImGui::End();
        return;
    }
    framebuffer_.Resize(width, height);

    float aspect = static_cast<float>(width) / static_cast<float>(height);
    RenderView view;
    Entity* gameCamera = playing_ ? scene_->FindCamera() : nullptr;
    if (gameCamera) {
        const Camera& camera = *gameCamera->camera;
        glm::mat4 rigid = glm::translate(glm::mat4(1.0f), gameCamera->transform.position) *
                          glm::mat4_cast(glm::quat(glm::radians(gameCamera->transform.rotation)));
        view.view = glm::inverse(rigid);
        view.proj = glm::perspective(glm::radians(camera.fovDegrees), aspect, camera.nearPlane, camera.farPlane);
        view.position = gameCamera->transform.position;
    } else {
        view.view = glm::lookAt(camera_.position, camera_.position + camera_.Forward(), glm::vec3(0.0f, 1.0f, 0.0f));
        view.proj = glm::perspective(glm::radians(camera_.fov), aspect, 0.05f, 1000.0f);
        view.position = camera_.position;
    }

    renderer_.Render(*scene_, view, framebuffer_, playing_ ? 0u : selected_, !playing_);

    ImGui::Image(static_cast<ImTextureID>(framebuffer_.ColorTexture()), avail, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    viewportHovered_ = ImGui::IsItemHovered();
    viewportFocused_ = ImGui::IsWindowFocused();
    ImVec2 imageMin = ImGui::GetItemRectMin();

    UpdateFlyCamera(frameDt_);

    if (viewportHovered_ && !flying_ && !playing_ && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        ImVec2 mouse = ImGui::GetMousePos();
        Pick(view.view, view.proj, glm::vec2(mouse.x - imageMin.x, mouse.y - imageMin.y),
             glm::vec2(static_cast<float>(width), static_cast<float>(height)));
    }
    ImGui::End();
}

void Editor::DrawConsole() {
    ImGui::Begin("Console");
    if (ImGui::Button("Clear")) {
        Log::Clear();
    }
    ImGui::Separator();
    ImGui::BeginChild("ConsoleScroll", ImVec2(0.0f, 0.0f), false, ImGuiWindowFlags_HorizontalScrollbar);
    for (const LogEntry& entry : Log::Entries()) {
        ImVec4 color = entry.level == LogLevel::Error  ? ImVec4(1.0f, 0.4f, 0.4f, 1.0f)
                       : entry.level == LogLevel::Warn ? ImVec4(1.0f, 0.85f, 0.4f, 1.0f)
                                                       : ImVec4(0.85f, 0.85f, 0.85f, 1.0f);
        ImGui::TextColored(color, "%s", entry.text.c_str());
    }
    if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
        ImGui::SetScrollHereY(1.0f);
    }
    ImGui::EndChild();
    ImGui::End();
}

}
