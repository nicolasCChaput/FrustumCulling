#pragma once

#include <imgui.h>
#include <memory>
#include <string>
#include <vector>

#include "application/SubApplication.hpp"
#include "camera.hpp"
#include "rhi/PipelineDesc.hpp"
#include "utils/subAppUtils.hpp"

#include "ObjLoader.hpp"

namespace DrawIndexedSampleData {
    struct Vertex {
        Vec3f pos;
        Vec3f normal;
    };

    struct ViewUBO : public RHI::BaseUBO {
        Mat4f view;
        Mat4f projection;
        Vec4f cameraPosition;
        float near;
        float far;

        GENERATE_UBO_FUNCTIONS(view, projection, cameraPosition, near, far)

        void updateViewUBO(const Camera &camera) {
            Mat4f camera_view = camera.getViewMatrix();
            Mat4f camera_projection = camera.getProjectionMatrix();
            camera_projection[1][1] *= -1; // flip y coordinate
            view = camera_view;
            projection = camera_projection;
            cameraPosition = Vec4f(camera.getPosition(), 1);
            near = camera.getZNear();
            far = camera.getZFar();
        }
    };
    }

class SubAppDrawIndexed : public SubApplication {
public:
    std::string name() const override { return "DrawIndexed"; }

    void init() override {
        m_camera.init(Vec3f(0, 0, 3), Vec3f(0));

        renderer()->addShaderIncludePaths(m_shaderPath);
        m_pipelineDesc.init({m_shaderPath + "draw_indexed.vert", m_shaderPath + "draw_indexed.frag"});

        std::vector<RHI::VertexInputBinding> bindings = {
            {0, sizeof(DrawIndexedSampleData::Vertex), RHI::VertexInputRate::eVertex  },
            {1, sizeof(BrickMatrix),                   RHI::VertexInputRate::eInstance}
        };

        /*
        std::vector<RHI::VertexInputAttribute> attributes = {
            {0, 0, RHI::Format::eR32G32B32SF, (uint32_t)offsetof(DrawIndexedSampleData::Vertex, pos)},
            {1, 0, RHI::Format::eR32G32B32SF, (uint32_t)offsetof(DrawIndexedSampleData::Vertex, normal)}
        };
        */
            
        std::vector<RHI::VertexInputAttribute> attributes = {
            // vertex
            {0, 0, RHI::Format::eR32G32B32SF, offsetof(DrawIndexedSampleData::Vertex, pos)},
            {1, 0, RHI::Format::eR32G32B32SF, offsetof(DrawIndexedSampleData::Vertex, normal)},

            // matrice (4 vec4)
            {2, 1, RHI::Format::eR32G32B32A32SF, 0},
            {3, 1, RHI::Format::eR32G32B32A32SF, sizeof(Vec4f)},
            {4, 1, RHI::Format::eR32G32B32A32SF, 2 * sizeof(Vec4f)},
            {5, 1, RHI::Format::eR32G32B32A32SF, 3 * sizeof(Vec4f)}
        };

        m_pipelineDesc.setVertexInput(bindings, attributes);

        renderer()->createPipeline(m_pipelineDesc);
        m_pipelineDesc.setUBO(&m_viewUbo, "viewUbo");
        
        // Load brick model
        //TriangleData triData = TriangleMeshLoader::loadTriangleData("models/Brick1.obj");
        
        int width = 20;
        int height = 10;
        float spacing = 3.0f; // espace entre briques

        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {

                Vec3f pos = Vec3f(
                    x * spacing,
                    y * spacing,
                    0.0f);

                Mat4f model = Mat4f(1.0f);
                model = glm::translate(model, pos);

                BrickMatrix bm;
                bm.m0 = model[0];
                bm.m1 = model[1];
                bm.m2 = model[2];
                bm.m3 = model[3];

                m_matrices.push_back(bm);
            }
        }

        m_instanceBuffer.specialUsage = RHI::Usage::eVertex;
        createAndUploadBuffer(*renderer(), m_instanceBuffer, m_matrices, "Instance Buffer");

        // On load nos modèles de brique
        std::vector<std::string> brickFiles = {
            "models/Brick1.obj",
            "models/Brick2.obj",
            "models/Brick3.obj",
            "models/Brick4.obj",
            "models/Brick5.obj"};

        for (const auto &file : brickFiles) {
            TriangleData triData = TriangleMeshLoader::loadTriangleData(file);

            std::vector<DrawIndexedSampleData::Vertex> vertices;
            vertices.reserve(triData.position.size());

            for (size_t v = 0; v < triData.position.size(); v++) {
                vertices.push_back({Vec3f(triData.position[v]),
                                    Vec3f(triData.normal[v])});
            }

            BrickGPU brick;

            brick.vertexBuffer.specialUsage = RHI::Usage::eVertex;
            createAndUploadBuffer(*renderer(), brick.vertexBuffer, vertices, file + " VB");

            brick.indexBuffer.specialUsage = RHI::Usage::eIndex;
            createAndUploadBuffer(*renderer(), brick.indexBuffer, triData.indices, file + " IB");

            brick.indexCount = static_cast<uint32_t>(triData.indices.size());

            m_bricks.push_back(brick);
        }
        
        /*
        std::vector<DrawIndexedSampleData::Vertex> vertices;
        vertices.reserve(triData.position.size());
        for (size_t v = 0; v < triData.position.size(); v++) {
            vertices.push_back({Vec3f(triData.position[v]), Vec3f(triData.normal[v])});
        }

        m_vertexBuffer.specialUsage = RHI::Usage::eVertex;
        createAndUploadBuffer(*renderer(), m_vertexBuffer, vertices, "DrawIndexed Vertex Buffer");

        m_indexBuffer.specialUsage = RHI::Usage::eIndex;
        createAndUploadBuffer(*renderer(), m_indexBuffer, triData.indices, "DrawIndexed Index Buffer");

        m_indexCount = static_cast<uint32_t>(triData.indices.size());
        */
    }

    void shutdown() override { renderer()->removeShaderIncludePaths(m_shaderPath); }
    void handleEvent() override { m_camera.handleEvents(); }
    void resize(int width, int height) override { m_camera.resize(width, height); }
    void animate(float deltaTime) override { m_camera.animate(deltaTime); }

    void render() override {
        m_viewUbo.updateViewUBO(m_camera);

        RHI::CommandList commandList;
        commandList.bindPipeline(&m_pipelineDesc);

        commandList.useVertexBuffer(1, 0, &m_instanceBuffer);

        // On render chaqu'une de nos briques
        for (auto &brick : m_bricks) {
            commandList.useVertexBuffer(0, 0, &brick.vertexBuffer);
            commandList.useIndexBuffer(0, RHI::IndexType::eUint32, &brick.indexBuffer);
            commandList.drawIndexed(brick.indexCount, m_matrices.size(), 0, 0, 0);
        }

        /*
        commandList.useVertexBuffer(0, 0, &m_vertexBuffer);
        commandList.useIndexBuffer(0, RHI::IndexType::eUint32, &m_indexBuffer);
        commandList.drawIndexed(m_indexCount, 1, 0, 0, 0);
        */
        

        renderer()->compileAndUseCommandList(commandList);
    }

    void displayUI() override {
        ImGui::Begin(name().c_str());
        if (ImGui::Button("Reload Shaders")) { m_pipelineDesc.reloadShaders(); }
        displayInstrumentation("DrawIndexed", m_pipelineDesc, renderer(), gpuTimeHistory);
        ImGui::End();

        m_camera.displayUI();
    }

private:
    const std::string m_shaderPath = "src/drawSamples/DrawIndexed/shaders/";
    Camera m_camera;
    DrawIndexedSampleData::ViewUBO m_viewUbo;
    RHI::PipelineDesc m_pipelineDesc;

    /*** Structure BrickGPU ***/

    struct BrickGPU {
        RHI::BufferDesc vertexBuffer;
        RHI::BufferDesc indexBuffer;
        uint32_t indexCount;
    };

    std::vector<BrickGPU> m_bricks;

    /*******/


    /*** Matrice de nos plusieurs briques ***/

    struct BrickMatrix {
        Vec4f m0;
        Vec4f m1;
        Vec4f m2;
        Vec4f m3;
    };

    std::vector<BrickMatrix> m_matrices;
    RHI::BufferDesc m_instanceBuffer;

    /*******/

    uint32_t m_indexCount = 0;
    std::deque<nanosecondsF> gpuTimeHistory;
};

REGISTER_SUBAPP("DrawIndexed", SubAppDrawIndexed)
