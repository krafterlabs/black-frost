#include "geometry.h"
#include "picture.h"
#include "shaderConstants.h"

#include <base/diagnostics/logMacros.h>
#include <renderer/renderer.h>

#include <glm/gtc/type_ptr.hpp>
#include <raylib.h>
#include <rlgl.h>
#include <shaders/mesh_pixel.h>
#include <shaders/mesh_vertex.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace bfrost::raylib
{
    namespace
    {

        ::Color ToRaylib(Color color)
        {
            return {color.R, color.G, color.B, color.A};
        }

        ::Vector3 ToRaylib(const Vec3& vector)
        {
            return {vector.x, vector.y, vector.z};
        }

        Mat4 FromRaylib(const Matrix& matrix)
        {
            return glm::transpose(glm::make_mat4(&matrix.m0));
        }

        constexpr int FONT_PIXELS = 96;

        template <typename Constants>
        void Send(const Shader& shader, int location, const Constants& constants)
        {
            SetShaderValueV(shader, location, &constants, SHADER_UNIFORM_VEC4,
                            static_cast<int>(sizeof(Constants) / sizeof(Vec4)));
        }

        class RaylibRenderer final : public renderer::Renderer
        {
        public:
            RaylibRenderer() : PlainShader(LoadShaderFromMemory(shaders::MESH_VERTEX, shaders::MESH_PIXEL))
            {
                Surface = LoadMaterialDefault();
                UseSurface(PlainShader);
            }

            ~RaylibRenderer() override
            {
                for (const Mesh& mesh : Meshes)
                {
                    UnloadMesh(mesh);
                }

                for (u32 image = 1; image <= Images.size(); ++image)
                {
                    if (image != PictureImage)
                    {
                        UnloadTexture(Images[image - 1]);
                    }
                }

                DropFont();
                DropShaders();
                Surface.shader = PlainShader;
                UnloadMaterial(Surface);
            }

            u32 AddMesh(std::span<const Vec3> corners, std::span<const Color> tints) override
            {
                Vertices vertices = BuildVertices(corners, tints);
                const usize count = vertices.Positions.size() / 3;
                if (count == 0)
                {
                    return 0;
                }

                Mesh mesh{};
                mesh.vertexCount = static_cast<int>(count);
                mesh.triangleCount = static_cast<int>(count / 3);
                mesh.vertices = vertices.Positions.data();
                mesh.normals = vertices.Normals.data();
                mesh.colors = vertices.Colours.data();
                UploadMesh(&mesh, false);
                mesh.vertices = nullptr;
                mesh.normals = nullptr;
                mesh.colors = nullptr;
                Meshes.push_back(mesh);
                return static_cast<u32>(Meshes.size());
            }

            u32 AddImage(std::span<const unsigned char> picture) override
            {
                const Image image = LoadImageFromMemory(".png", picture.data(), static_cast<int>(picture.size()));
                const Texture2D texture = LoadTextureFromImage(image);
                UnloadImage(image);
                if (texture.id == 0)
                {
                    BFROST_LOG_ERROR(Engine, "image not loaded bytes={}", picture.size());
                    return 0;
                }

                SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
                Images.push_back(texture);
                return static_cast<u32>(Images.size());
            }

            void SetShaders(const renderer::GameShaders& gameShaders) override
            {
                DropShaders();
                const int count = static_cast<int>(gameShaders.Values.size());
                if (gameShaders.SurfaceCode != nullptr)
                {
                    const Shader made = LoadShaderFromMemory(shaders::MESH_VERTEX, gameShaders.SurfaceCode);
                    if (IsOwn(made))
                    {
                        SendShaderValues(made, gameShaders.Values.data(), count);
                        GameSurface = made;
                        UseSurface(made);
                    }
                }

                if (gameShaders.BackgroundCode != nullptr)
                {
                    const Shader made = LoadShaderFromMemory(nullptr, gameShaders.BackgroundCode);
                    if (IsOwn(made))
                    {
                        SendShaderValues(made, gameShaders.Values.data(), count);
                        ScreenAt = GetShaderLocation(made, "Screen");
                        Background = made;
                    }
                }
            }

            bool SetFont(std::span<const unsigned char> font) override
            {
                Font made =
                    LoadFontFromMemory(".ttf", font.data(), static_cast<int>(font.size()), FONT_PIXELS, nullptr, 0);
                if (made.texture.id == 0 || made.texture.id == GetFontDefault().texture.id)
                {
                    BFROST_LOG_ERROR(Engine, "font not loaded bytes={}", font.size());
                    return false;
                }

                GenTextureMipmaps(&made.texture);
                SetTextureFilter(made.texture, TEXTURE_FILTER_TRILINEAR);
                DropFont();
                TextFont = made;
                return true;
            }

            u32 SetPicture(Extent2 size) override
            {
                if (!Offscreen.Open(size))
                {
                    return 0;
                }

                if (PictureImage == 0)
                {
                    Images.emplace_back();
                    PictureImage = static_cast<u32>(Images.size());
                }

                Images[PictureImage - 1] = Offscreen.Texture();
                return PictureImage;
            }

            void EndPicture() override
            {
                Offscreen.Close();
            }

            void BeginFrame(const renderer::Camera& camera) override
            {
                BeginDrawing();
                if (Offscreen.IsOpen())
                {
                    BeginTextureMode(Offscreen.Frame());
                }

                Drawn = {};
                ClearBackground(ToRaylib(camera.Clear));
                const ViewBasis view = LookBasis(camera.Position, camera.Target, camera.Up);
                if (Background.id != 0)
                {
                    DrawBackground(view, camera.FieldOfView);
                }

                Send(Surface.shader, ViewAt, ViewConstants{.Eye = Vec4{camera.Position, static_cast<f32>(GetTime())}});
                rlSetClipPlanes(static_cast<double>(camera.Near), static_cast<double>(camera.Far));
                BeginMode3D({ToRaylib(camera.Position), ToRaylib(camera.Position + view.Forward), ToRaylib(view.Up),
                             camera.FieldOfView, CAMERA_PERSPECTIVE});
            }

            void DrawBox(const Transform& transform, Color tint) override
            {
                const Mat4 matrix = ToMatrix(transform);
                rlPushMatrix();
                rlMultMatrixf(glm::value_ptr(matrix));
                DrawCube({0.0F, 0.0F, 0.0F}, 1.0F, 1.0F, 1.0F, ToRaylib(tint));
                rlPopMatrix();
                ++Drawn.Boxes;
                Drawn.Triangles += 12;
            }

            void DrawMesh(u32 mesh, const Transform& transform) override
            {
                if (mesh == 0 || mesh > Meshes.size())
                {
                    return;
                }

                const Mat4 model = ToMatrix(transform);
                const Mat4 mvp = FromRaylib(rlGetMatrixProjection()) * FromRaylib(rlGetMatrixModelview()) * model;
                Send(Surface.shader, DrawAt, DrawConstants{.Mvp = glm::transpose(mvp), .Model = glm::transpose(model)});
                ::DrawMesh(Meshes[mesh - 1], Surface, Matrix{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1});
                ++Drawn.Meshes;
                Drawn.Triangles += static_cast<u64>(Meshes[mesh - 1].triangleCount);
            }

            void EndWorld() override
            {
                EndMode3D();
            }

            f32 PixelDensity() const override
            {
                return static_cast<f32>(GetRenderWidth()) / static_cast<f32>(std::max(GetScreenWidth(), 1));
            }

            Vec2 ScreenSize() const override
            {
                if (Offscreen.IsOpen())
                {
                    return {static_cast<f32>(Offscreen.Texture().width), static_cast<f32>(Offscreen.Texture().height)};
                }

                return {static_cast<f32>(GetScreenWidth()), static_cast<f32>(GetScreenHeight())};
            }

            void DrawText(std::string_view text, Vec2 at, f32 height, Color tint) override
            {
                Line.assign(text);
                if (TextFont.texture.id != 0)
                {
                    DrawTextEx(TextFont, Line.c_str(), {at.x, at.y}, height, 0.0F, ToRaylib(tint));
                    return;
                }

                ::DrawText(Line.c_str(), static_cast<int>(at.x), static_cast<int>(at.y), static_cast<int>(height),
                           ToRaylib(tint));
            }

            void DrawRect(Vec2 at, Vec2 size, Color tint) override
            {
                DrawRectangleV({at.x, at.y}, {size.x, size.y}, ToRaylib(tint));
            }

            void DrawImage(u32 image, Vec2 at, Vec2 size) override
            {
                if (image == 0 || image > Images.size())
                {
                    return;
                }

                const Texture2D& texture = Images[image - 1];
                const f32 height = static_cast<f32>(texture.height);
                const Rectangle source{0.0F, 0.0F, static_cast<f32>(texture.width),
                                       image == PictureImage ? -height : height};
                DrawTexturePro(texture, source, {at.x, at.y, size.x, size.y}, {0.0F, 0.0F}, 0.0F, {255, 255, 255, 255});
            }

            u32 SetPixels(u32 image, Extent2 size, std::span<const unsigned char> rgba) override
            {
                const usize needed = static_cast<usize>(size.Width) * size.Height * 4;
                if (image > Images.size() || (!rgba.empty() && (needed == 0 || rgba.size() < needed)))
                {
                    return 0;
                }

                if (image != 0)
                {
                    UnloadTexture(Images[image - 1]);
                    Images[image - 1] = {};
                }

                if (rgba.empty())
                {
                    return 0;
                }

                const Image picture{.data = const_cast<unsigned char*>(rgba.data()),
                                    .width = static_cast<int>(size.Width),
                                    .height = static_cast<int>(size.Height),
                                    .mipmaps = 1,
                                    .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
                const Texture2D texture = LoadTextureFromImage(picture);
                if (texture.id == 0)
                {
                    BFROST_LOG_ERROR(Engine, "pixels not loaded width={} height={}", size.Width, size.Height);
                    return 0;
                }

                SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
                if (image != 0)
                {
                    Images[image - 1] = texture;
                    return image;
                }

                Images.push_back(texture);
                return static_cast<u32>(Images.size());
            }

            void DrawTriangles(u32 image, std::span<const renderer::Corner> corners, std::span<const u16> indices,
                               Vec2 clipAt, Vec2 clipSize) override
            {
                if (image == 0 || image > Images.size() || clipSize.x <= 0.0F || clipSize.y <= 0.0F)
                {
                    return;
                }

                BeginScissorMode(static_cast<int>(clipAt.x), static_cast<int>(clipAt.y), static_cast<int>(clipSize.x),
                                 static_cast<int>(clipSize.y));
                rlDisableBackfaceCulling();
                rlSetTexture(Images[image - 1].id);
                rlBegin(RL_TRIANGLES);
                for (const u16 index : indices)
                {
                    if (index >= corners.size())
                    {
                        continue;
                    }

                    const renderer::Corner& corner = corners[index];
                    rlColor4ub(corner.Tint.R, corner.Tint.G, corner.Tint.B, corner.Tint.A);
                    rlTexCoord2f(corner.Uv.x, image == PictureImage ? 1.0F - corner.Uv.y : corner.Uv.y);
                    rlVertex2f(corner.At.x, corner.At.y);
                }

                rlEnd();
                rlSetTexture(0);
                EndScissorMode();
                rlEnableBackfaceCulling();
            }

            renderer::FrameStats Stats() const override
            {
                renderer::FrameStats stats = Drawn;
                stats.LoadedMeshes = static_cast<u32>(Meshes.size());
                stats.LoadedImages = static_cast<u32>(Images.size());
                return stats;
            }

            std::string_view Backend() const override
            {
                switch (rlGetVersion())
                {
                case RL_OPENGL_11:
                    return "OpenGL 1.1";
                case RL_OPENGL_21:
                    return "OpenGL 2.1";
                case RL_OPENGL_33:
                    return "OpenGL 3.3";
                case RL_OPENGL_43:
                    return "OpenGL 4.3";
                case RL_OPENGL_ES_20:
                    return "OpenGL ES 2.0 (WebGL)";
                case RL_OPENGL_ES_30:
                    return "OpenGL ES 3.0 (WebGL 2)";
                default:
                    return "unknown graphics API";
                }
            }

            void EndFrame() override
            {
                EndDrawing();
            }

        private:
            void DrawBackground(const ViewBasis& view, f32 fieldOfView)
            {
                const f32 spread = std::tan(glm::radians(fieldOfView) * 0.5F);
                const Vec2 pixels = Offscreen.IsOpen()
                                        ? ScreenSize()
                                        : Vec2{static_cast<f32>(GetRenderWidth()), static_cast<f32>(GetRenderHeight())};
                const Vec3 up = -view.Up * spread;
                Send(Background, ScreenAt,
                     ScreenConstants{.Forward = Vec4{view.Forward, 0.0F},
                                     .Right = Vec4{view.Right * spread, 0.0F},
                                     .Up = Vec4{up, 0.0F},
                                     .Resolution = Vec4{pixels, 0.0F, 0.0F}});
                BeginShaderMode(Background);
                const Vec2 area = ScreenSize();
                DrawRectangle(0, 0, static_cast<int>(area.x), static_cast<int>(area.y), {255, 255, 255, 255});
                EndShaderMode();
            }

        private:
            static bool IsOwn(const Shader& shader)
            {
                const bool isOwn = shader.id != 0 && shader.id != rlGetShaderIdDefault();
                if (!isOwn)
                {
                    BFROST_LOG_ERROR(Engine, "shader not loaded");
                }

                return isOwn;
            }

            static void SendShaderValues(const Shader& shader, const Vec4* values, int count)
            {
                SetShaderValueV(shader, GetShaderLocation(shader, "Look"), values, SHADER_UNIFORM_VEC4, count);
            }

            void UseSurface(const Shader& shader)
            {
                Surface.shader = shader;
                DrawAt = GetShaderLocation(shader, "Draw");
                ViewAt = GetShaderLocation(shader, "View");
            }

            void DropFont()
            {
                if (TextFont.texture.id != 0)
                {
                    UnloadFont(TextFont);
                }

                TextFont = {};
            }

            void DropShaders()
            {
                UseSurface(PlainShader);
                if (GameSurface.id != 0)
                {
                    UnloadShader(GameSurface);
                }

                if (Background.id != 0)
                {
                    UnloadShader(Background);
                }

                GameSurface = {};
                Background = {};
            }

        private:
            Shader PlainShader;
            Shader GameSurface{};
            Shader Background{};
            int DrawAt = -1;
            int ViewAt = -1;
            int ScreenAt = -1;
            Material Surface{};
            Font TextFont{};
            std::vector<Mesh> Meshes;
            std::vector<Texture2D> Images;
            Picture Offscreen;
            u32 PictureImage = 0;
            renderer::FrameStats Drawn;
            std::string Line;
        };
    }  // namespace

}  // namespace bfrost::raylib

namespace bfrost::renderer
{

    std::unique_ptr<Renderer> Renderer::Create()
    {
        return std::make_unique<raylib::RaylibRenderer>();
    }

}  // namespace bfrost::renderer
