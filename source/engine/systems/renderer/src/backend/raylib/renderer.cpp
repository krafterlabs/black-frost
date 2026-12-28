#include <renderer/renderer.h>

#include <glm/gtc/type_ptr.hpp>
#include <raylib.h>
#include <rlgl.h>

namespace bfrost::renderer {
    namespace {
        ::Color ToRaylib(Color color) {
            return {color.R, color.G, color.B, color.A};
        }

        ::Vector3 ToRaylib(const Vec3& vector) {
            return {vector.x, vector.y, vector.z};
        }

        class RaylibRenderer final : public Renderer {
        public:
            void BeginFrame(Color clear, const Camera& camera) override {
                BeginDrawing();
                ClearBackground(ToRaylib(clear));
                BeginMode3D({ToRaylib(camera.Position),
                             ToRaylib(camera.Target),
                             {0.0F, 1.0F, 0.0F},
                             camera.FieldOfView,
                             CAMERA_PERSPECTIVE});
            }

            void DrawBox(const Transform& transform, Color tint) override {
                const Mat4 matrix = ToMatrix(transform);
                rlPushMatrix();
                rlMultMatrixf(glm::value_ptr(matrix));
                DrawCube({0.0F, 0.0F, 0.0F}, 1.0F, 1.0F, 1.0F, ToRaylib(tint));
                rlPopMatrix();
            }

            void EndFrame() override {
                EndMode3D();
                EndDrawing();
            }
        };
    }  // namespace

    std::unique_ptr<Renderer> Renderer::Create() {
        return std::make_unique<RaylibRenderer>();
    }

}  // namespace bfrost::renderer
