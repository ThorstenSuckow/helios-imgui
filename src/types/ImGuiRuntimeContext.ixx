module;

#include <utility>

export module helios.imgui.types;

import helios.ecs;
import helios.engine;


export namespace helios::imgui {

    template<typename TRenderHandles>
    struct ImGuiRuntimeContext {

        using ViewportHandle = typename TRenderHandles::ViewportHandle;
        using CameraHandle = typename TRenderHandles::CameraHandle;

        std::pair<ViewportHandle, CameraHandle> selectedViewportToCamera{};


        void selectCamera(ViewportHandle viewportHandle, CameraHandle cameraHandle) {
            selectedViewportToCamera = {viewportHandle, cameraHandle};
        }

        bool isCameraSelected(ViewportHandle viewportHandle, CameraHandle cameraHandle) {
            return selectedViewportToCamera.first == viewportHandle
                && selectedViewportToCamera.second == cameraHandle;
        }

        [[nodiscard]] std::pair<ViewportHandle, CameraHandle> selectedCamera() const noexcept {
            return selectedViewportToCamera;
        }
    };

}