/**
 * @file EcsBrowserWidget.ixx
 * @brief ImGui widget for browsing ECS entities.
 */
module;

#include <string>
#include <vector>
#include <numbers>
#include <cassert>
#include <exception>

#include "imgui.h"

export module helios.imgui.widgets.EcsBrowserWidget;

import helios.imgui.ImGuiWidget;
import helios.imgui.types;

import helios.engine.core.components;

import helios.engine.scene;
import helios.engine.runtime.GameWorld;
import helios.ecs.entity;

import helios.engine;

import helios.math.types;
import helios.math.utils;
import helios.engine.core.types;

export namespace helios::imgui::widgets {


    template<typename TRenderHandles>
    class EcsBrowserWidget : public ImGuiWidget {
        using EntityWorld = helios::ecs::entity::EntityWorld;
        using GameWorld = helios::engine::runtime::GameWorld;

        using CameraHandle = typename TRenderHandles::CameraHandle;
        using SceneHandle = typename TRenderHandles::SceneHandle;
        using ViewportHandle = typename TRenderHandles::ViewportHandle;
        using SceneBindingComponent = helios::engine::scene::components::SceneBindingComponent<TRenderHandles>;
        using DebugNameComponent = helios::engine::core::components::DebugNameComponent;
        using CameraBindingComponent = helios::engine::scene::components::CameraBindingComponent<TRenderHandles>;


        struct ViewportEntry {
            ViewportHandle viewportHandle;
            std::string name;
            SceneHandle sceneHandle;
            CameraHandle cameraHandle;
        };
        struct SceneEntry {
            SceneHandle handle;
            std::string name;
        };
        struct CameraEntry {
            CameraHandle handle;
            std::string name;
            bool isUsedWithViewport{false};
        };

        std::vector<CameraEntry> queryCameras(EntityWorld& entityWorld, SceneHandle sceneHandle) {
            using CameraQuery = ecs::entity::query::Query<
                CameraHandle,
                ecs::entity::ReadSet<DebugNameComponent, SceneBindingComponent>,
                ecs::entity::WriteSet<>,
                ecs::entity::query::Filter<>,
                ecs::entity::query::Optional<DebugNameComponent>
            >;

            std::vector<CameraEntry> cameraEntries;

            auto query = CameraQuery{&entityWorld.entityManager<CameraHandle>()};

            for (auto [entity, debugName, sceneBinding] : query) {
                if (sceneBinding->targetHandle() == sceneHandle) {
                    cameraEntries.push_back({
                        entity.handle(),
                        (debugName ? debugName->value : "Camera " + std::to_string(entity.handle().entityId()))
                    });
                }
            }
            return cameraEntries;
        }



        SceneEntry queryScene(EntityWorld& entityWorld, SceneHandle sceneHandle) {

            using SceneQuery = ecs::entity::query::Query<
                SceneHandle,
                ecs::entity::ReadSet<DebugNameComponent>,
                ecs::entity::WriteSet<>,
                ecs::entity::query::Filter<>,
                ecs::entity::query::Optional<DebugNameComponent>
            >;

            auto query = SceneQuery{&entityWorld.entityManager<SceneHandle>()};

            auto result = query.get(sceneHandle);

            auto [entity, debugName] = *result;

            return {
                entity.handle(),
                debugName ? debugName->value : "Scene " + std::to_string(entity.handle().entityId())
            };

        }


        std::vector<ViewportEntry> queryViewports(EntityWorld& entityWorld) {

            using ViewportQuery = helios::ecs::entity::query::Query<
                ViewportHandle,
                helios::ecs::entity::ReadSet<DebugNameComponent, SceneBindingComponent, CameraBindingComponent>,
                helios::ecs::entity::WriteSet<>,
                helios::ecs::entity::query::Filter<>,
                helios::ecs::entity::query::Optional<DebugNameComponent>
            >;

            std::vector<ViewportEntry> viewportEntries;

            auto query = ViewportQuery{&entityWorld.entityManager<ViewportHandle>()};

            int i = 0;
            for (auto [entity, debugName, sceneBinding, cameraBinding] : query) {
                viewportEntries.push_back({
                    entity.handle(),
                    (debugName ? debugName->value : "Viewport " + std::to_string(i)),
                    sceneBinding->targetHandle(),
                    cameraBinding->targetHandle()
                });
                ++i;
            }
            return viewportEntries;
        }

        ImGuiRuntimeContext<TRenderHandles>& imGuiRuntimeContext_;


        void selectCamera(EntityWorld& entityWorld, ViewportHandle viewportHandle, CameraHandle cameraHandle) {

            imGuiRuntimeContext_.selectCamera(viewportHandle, cameraHandle);

            auto viewport = entityWorld.entityManager<ViewportHandle>().entity(viewportHandle);
            auto* cmp = viewport->template get<CameraBindingComponent>();
            if (!cmp) {
                assert(false && "CameraBindingComponent expected on viewport entity");
                std::terminate();
            }

            cmp->setTargetHandle(cameraHandle);

        }

    public:



        /**
         * @brief Creates the widget bound to a runtime `GameWorld`.
         *
         * @param gameWorld World used for viewport/camera discovery and component edits.
         * @param imguiRuntimeContext
         */
        explicit EcsBrowserWidget(ImGuiRuntimeContext<TRenderHandles>& imGuiRuntimeContext) noexcept
            : imGuiRuntimeContext_(imGuiRuntimeContext) {}


        void draw(EntityWorld& entityWorld) override {
            ImGui::SetNextWindowSize(ImVec2(380, 520), ImGuiCond_FirstUseEver);

            if (!ImGui::Begin("ECS Browser", nullptr, ImGuiWindowFlags_NoCollapse)) {
                ImGui::End();
                return;
            }

            ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth;

            if (ImGui::TreeNodeEx("Viewports", nodeFlags)) {
                auto viewportEntries = queryViewports(entityWorld);
                int i = 0;
                for (auto& viewportEntry : viewportEntries) {
                    if (ImGui::TreeNodeEx(viewportEntry.name.c_str(), nodeFlags)) {

                        if (ImGui::TreeNodeEx("Scenes", nodeFlags)) {
                            auto sceneEntry = queryScene(entityWorld, viewportEntry.sceneHandle);

                            if (ImGui::TreeNodeEx(sceneEntry.name.c_str(), nodeFlags)) {

                                auto cameras = queryCameras(entityWorld, sceneEntry.handle);

                                if (ImGui::TreeNodeEx("Cameras", nodeFlags)) {
                                    for (auto& camera : cameras) {

                                        ImGuiTreeNodeFlags cameraNodeFlags =  ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_SpanAvailWidth;

                                        if (viewportEntry.cameraHandle == camera.handle) {
                                            cameraNodeFlags |= ImGuiTreeNodeFlags_Selected;
                                        }

                                        if (ImGui::TreeNodeEx(camera.name.c_str(), cameraNodeFlags)) {
                                            if (ImGui::IsItemClicked()) {
                                                selectCamera(entityWorld, viewportEntry.viewportHandle, camera.handle);
                                            }
                                            ImGui::TreePop();
                                        }
                                    }
                                    ImGui::TreePop();
                                }

                                ImGui::TreePop();
                            }

                            ImGui::TreePop();
                        }
                        ImGui::TreePop();
                    }
                }

                ImGui::TreePop();
            }



            queryViewports(entityWorld);


            ImGui::End();
        }
    };

}