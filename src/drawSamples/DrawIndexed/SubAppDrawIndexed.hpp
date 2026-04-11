#pragma once

#include <imgui.h>
#include <memory>
#include <string>
#include <vector>
#include <random> // Pour le choix aléatoire de nos briques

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
            
        std::vector<RHI::VertexInputAttribute> attributes = {
            // vertex (pré-existant)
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
        
        // old - Load brick model
        // TriangleData triData = TriangleMeshLoader::loadTriangleData("models/Brick1.obj");

        int width = 20;
        int height = 10;
        float spacing = 3.0f; // espace entre briques

        //m_instanceBuffer.specialUsage = RHI::Usage::eVertex;
        //createAndUploadBuffer(*renderer(), m_instanceBuffer, m_matrices, "Instance Buffer");

        // Localisation des modèles de briques
        std::vector<std::string> brickFiles = {
            "models/Brick1.obj",
            "models/Brick2.obj",
            "models/Brick3.obj",
            "models/Brick4.obj",
            "models/Brick5.obj"};

        // Chargement des briques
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

        // Random
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, m_bricks.size() - 1);

        m_instancesPerBrick.resize(m_bricks.size());
        m_instanceBuffers.resize(m_bricks.size());

        // Céation de notre ensemble de brique formant un cube
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {

                Vec3f pos = Vec3f(x * spacing, y * spacing, 0.0f);

                Mat4f model = glm::translate(Mat4f(1.0f), pos);

                BrickInstance instance;

                instance.matrix.m0 = model[0];
                instance.matrix.m1 = model[1];
                instance.matrix.m2 = model[2];
                instance.matrix.m3 = model[3];

                instance.brickIndex = dist(gen);

                m_instances.push_back(instance);
            }
        }
        
        // Grouper les instances par type
        for (const auto &inst : m_instances) {
            m_instancesPerBrick[inst.brickIndex].push_back(inst.matrix);
        }

        // Créer les buffers GPU
        for (size_t i = 0; i < m_bricks.size(); i++) {

            m_instanceBuffers[i].specialUsage = RHI::Usage::eVertex;

            createAndUploadBuffer(
                *renderer(),
                m_instanceBuffers[i],
                m_instancesPerBrick[i],
                "Instance Buffer " + std::to_string(i));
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

        for (size_t i = 0; i < m_bricks.size(); i++) {

            auto &brick = m_bricks[i];

            commandList.useVertexBuffer(0, 0, &brick.vertexBuffer);
            commandList.useIndexBuffer(0, RHI::IndexType::eUint32, &brick.indexBuffer);

            commandList.useVertexBuffer(1, 0, &m_instanceBuffers[i]);

            commandList.drawIndexed(
                brick.indexCount,
                m_instancesPerBrick[i].size(),
                0, 0, 0);
        }

        /*
        commandList.useVertexBuffer(1, 0, &m_instanceBuffer);

        // On render chaqu'une de nos briques
        for (auto &brick : m_bricks) {
            commandList.useVertexBuffer(0, 0, &brick.vertexBuffer);
            commandList.useIndexBuffer(0, RHI::IndexType::eUint32, &brick.indexBuffer);
            commandList.drawIndexed(brick.indexCount, m_matrices.size(), 0, 0, 0);
        }
        */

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

    std::vector<Vec3f> m_brickColors;

    /*** Structure BrickGPU ***/

    struct BrickGPU {
        RHI::BufferDesc vertexBuffer;
        RHI::BufferDesc indexBuffer;
        uint32_t indexCount;
    };

    std::vector<BrickGPU> m_bricks;

    /*******/

    /*** Structure de notre matrice de briques ***/
    struct BrickMatrix {
        Vec4f m0;
        Vec4f m1;
        Vec4f m2;
        Vec4f m3;
    };
    /*******/

    struct BrickInstance {
        BrickMatrix matrix;
        uint32_t brickIndex;
    };

    // std::vector<BrickMatrix> m_matrices;
    std::vector<BrickInstance> m_instances;
    std::vector<std::vector<BrickMatrix> > m_instancesPerBrick;
    std::vector<RHI::BufferDesc> m_instanceBuffers;

    uint32_t m_indexCount = 0;
    std::deque<nanosecondsF> gpuTimeHistory;
};

REGISTER_SUBAPP("DrawIndexed", SubAppDrawIndexed)
