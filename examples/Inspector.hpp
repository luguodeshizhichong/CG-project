#pragma once
// Desktop-only panels. SceneEditor owns all edits and their history.
struct Inspector {
    Gizmo drag;
    std::string message;
    char output[256] = "selection.obj";
    Inspector(SDL_Window *window) {
        SDL_SetWindowMinimumSize(window, 800, 560);
        ImGui::CreateContext();
        ImGui::GetIO().IniFilename = nullptr;
        ImGui_ImplSDL2_InitForOpenGL(window, SDL_GL_GetCurrentContext());
        ImGui_ImplOpenGL3_Init("#version 150");
        auto &style = ImGui::GetStyle();
        style.WindowRounding = 8;
        style.FrameRounding = 4;
        style.WindowPadding = {12, 12};
        style.ItemSpacing = {6, 7};
        style.FramePadding = {6, 5};
        style.Colors[ImGuiCol_WindowBg] = {.055f, .09f, .14f, .96f};
        style.Colors[ImGuiCol_Button] = {.10f, .31f, .38f, 1};
        style.Colors[ImGuiCol_Header] = {.05f, .42f, .44f, 1};
    }
    ~Inspector() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
    }
    void properties(SceneEditor &e, Object &o) {
        ImGui::PushID(int(e.selected));
        ImGui::Text("#%u   %s", e.selected, o.type.c_str());
        ImGui::TextWrapped("%s", o.asset.c_str());
        if (ImGui::BeginCombo("Type", o.type.c_str())) {
            for (auto type : {"platform", "spawn", "goal", "coin", "player", "checkpoint",
                              "obstacle", "decoration"})
                if (ImGui::Selectable(type, o.type == type)) {
                    e.record();
                    o.type = type;
                }
            ImGui::EndCombo();
        }
        auto p = e.scene.parent(e.selected);
        if (ImGui::BeginCombo("Parent", p ? std::to_string(p).c_str() : "Root")) {
            auto choose = [&](unsigned id) {
                if (id != p) {
                    e.record();
                    e.scene.setParent(e.selected, id);
                }
            };
            if (ImGui::Selectable("Root", !p))
                choose(0);
            for (auto &[id, item] : e.scene.entries()) {
                unsigned ancestor = id;
                while (ancestor && ancestor != e.selected)
                    ancestor = e.scene.parent(ancestor);
                if (!ancestor &&
                    ImGui::Selectable((std::to_string(id) + " " + item.type).c_str(), p == id))
                    choose(id);
            }
            ImGui::EndCombo();
        }
        for (auto key : {SDLK_g, SDLK_r, SDLK_s}) {
            if (key != SDLK_g)
                ImGui::SameLine();
            if (ImGui::Button(key == SDLK_g ? "Move" : key == SDLK_r ? "Rotate" : "Scale"))
                e.mode = key;
        }
        ImGui::SeparatorText("Local transform");
        auto edit = [&](const char *name, Vec3 &values, bool color = false) {
            ImGui::TextUnformatted(name);
            ImGui::SetNextItemWidth(-1);
            Vec3 v = values;
            std::string label = std::string("##") + name;
            bool changed =
                color ? ImGui::ColorEdit3(label.c_str(), v.data(), ImGuiColorEditFlags_NoPicker)
                      : ImGui::DragFloat3(label.c_str(), v.data(), .025f, 0, 0, "%.2f");
            if (ImGui::IsItemActivated())
                e.record();
            if (changed) {
                if (&values == &o.transform.scale)
                    for (float &x : v)
                        if (std::abs(x) < .001f)
                            x = .001f;
                values = v;
            }
        };
        edit("Position", o.transform.position);
        edit("Rotation (rad)", o.transform.rotation);
        edit("Scale", o.transform.scale);
        edit("Tint", o.tint, true);
        bool visible = o.visible, enabled = o.enabled;
        if (ImGui::Checkbox("Visible", &visible)) {
            e.record();
            o.visible = visible;
        }
        ImGui::SameLine();
        if (ImGui::Checkbox("Active", &enabled)) {
            e.record();
            o.enabled = enabled;
        }
        if (ImGui::Button("Focus"))
            e.command(SDLK_f);
        ImGui::SameLine();
        if (ImGui::Button("Copy"))
            e.command(SDLK_d, true);
        ImGui::SeparatorText("Local mesh");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##output", output, sizeof output);
        if (ImGui::Button("Export OBJ")) {
            try {
                if (Path(output).extension() != ".obj" || std::filesystem::exists(output))
                    message = "Choose a new .obj path";
                else {
                    o.model->exportObj(output);
                    message = "OBJ exported";
                }
            } catch (const std::exception &ex) {
                message = ex.what();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Delete"))
            e.command(SDLK_DELETE);
        ImGui::PopID();
    }
    void frame(SceneEditor &e) {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        auto size = ImGui::GetIO().DisplaySize;
        if (ImGui::BeginMainMenuBar()) {
            try {
                if (ImGui::Button("Save")) {
                    e.command(SDLK_s, true);
                    message = "Saved";
                }
                ImGui::SameLine();
                if (ImGui::Button("Reload")) {
                    e.reload();
                    message = "Reloaded";
                }
                ImGui::SameLine();
                if (ImGui::Button("Undo"))
                    e.restore(false);
                ImGui::SameLine();
                if (ImGui::Button("Redo"))
                    e.restore(true);
            } catch (const std::exception &ex) {
                message = ex.what();
            }
            ImGui::SameLine();
            ImGui::Text("  %s    %u drawn / %zu    %.0f fps", e.file.filename().string().c_str(),
                        e.scene.drawnCount(), e.scene.entries().size(), ImGui::GetIO().Framerate);
            ImGui::EndMainMenuBar();
        }
        constexpr int flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
        ImGui::SetNextWindowPos({10, 40});
        ImGui::SetNextWindowSize({170, std::max(80.f, size.y - 55)});
        if (ImGui::Begin("Hierarchy", nullptr, flags)) {
            if (ImGui::Button("+ Box"))
                e.command(SDLK_b);
            ImGui::SameLine();
            if (ImGui::Button("Fit all")) {
                e.selected = 0;
                e.command(SDLK_f);
            }
            ImGui::Separator();
            auto list = [&](auto &self, unsigned p, int depth) -> void {
                for (auto &[id, o] : e.scene.entries())
                    if (e.scene.parent(id) == p) {
                        std::string label = std::string(std::min(depth, 6) * 2, ' ') +
                                            std::to_string(id) + "  " + o.type;
                        if (ImGui::Selectable(label.c_str(), id == e.selected))
                            e.selected = id;
                        self(self, id, depth + 1);
                    }
            };
            list(list, 0, 0);
            ImGui::Separator();
            ImGui::TextWrapped("Drop an OBJ to add a model.");
            ImGui::TextWrapped("%s", message.c_str());
        }
        ImGui::End();
        ImGui::SetNextWindowPos({size.x - 234, 40});
        ImGui::SetNextWindowSize({224, std::max(80.f, size.y - 55)});
        if (ImGui::Begin("Inspector", nullptr, flags)) {
            if (auto o = e.scene.find(e.selected))
                properties(e, *o);
            else
                ImGui::TextWrapped("Click a model or select an object in the hierarchy.\n\nRight "
                                   "drag   Orbit\nMiddle drag  Pan\nWheel        Zoom\nF           "
                                   " Focus\nCtrl+Z / Y   Undo / Redo");
        }
        ImGui::End();
    }
    void finish(SceneEditor &e, const Mat4 &vp) {
        if (e.selected) {
            auto *draw = ImGui::GetBackgroundDrawList();
            auto size = ImGui::GetIO().DisplaySize;
            auto project = [&](Vec3 p, ImVec2 &out) {
                float w = vp[3] * p[0] + vp[7] * p[1] + vp[11] * p[2] + vp[15];
                auto q = point(vp, p);
                if (w <= 0 || q[2] < -w)
                    return false;
                out = {(1 + q[0] / w) * size.x * .5f, (1 - q[1] / w) * size.y * .5f};
                return true;
            };
            auto line = [&](Vec3 a, Vec3 b, ImU32 color, float width) {
                ImVec2 x, y;
                if (project(a, x) && project(b, y))
                    draw->AddLine(x, y, color, width);
            };
            auto box = e.scene.worldBounds(e.selected);
            auto corner = [&](int m) -> Vec3 {
                return {m & 1 ? box.max[0] : box.min[0], m & 2 ? box.max[1] : box.min[1],
                        m & 4 ? box.max[2] : box.min[2]};
            };
            for (int m = 0; m < 8; m++)
                for (int bit : {1, 2, 4})
                    if (!(m & bit))
                        line(corner(m), corner(m | bit), IM_COL32(255, 203, 90, 220), 1.5f);
            auto mouse = ImGui::GetIO().MousePos;
            int hot = drag.active ? e.axis : Gizmo::hit(e, mouse.x, mouse.y, size.x, size.y);
            ImU32 colors[] = {IM_COL32(255, 90, 80, 255), IM_COL32(80, 255, 140, 255),
                              IM_COL32(80, 150, 255, 255)};
            for (int i = 0; i < 3; i++) {
                auto h = Gizmo::handle(e, i, size.x, size.y);
                if (!h.pixels)
                    continue;
                auto at = [&](float t, float d = 0) {
                    return ImVec2{h.x + t * h.dx - d * h.dy, h.y + t * h.dy + d * h.dx};
                };
                auto color = hot == i ? IM_COL32_WHITE : colors[i];
                draw->AddLine(at(0), at(62), IM_COL32(10, 20, 40, 180), 5);
                draw->AddLine(at(0), at(62), color, 3);
                if (e.mode == SDLK_g)
                    draw->AddTriangleFilled(at(73), at(59, 6), at(59, -6), color);
                else if (e.mode == SDLK_r)
                    draw->AddCircle(at(65), 6, color, 16, 3);
                else
                    draw->AddRectFilled({at(65).x - 5, at(65).y - 5}, {at(65).x + 5, at(65).y + 5},
                                        color);
                char label[] = {char('X' + i), 0};
                draw->AddText(at(76), color, label);
            }
        }
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }
};
