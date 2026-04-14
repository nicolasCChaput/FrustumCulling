#pragma once

#include <imgui.h>
#include <memory>
#include <string>
#include <vector>
#include <random> // Pour le choix aléatoire de nos briques et des couleurs
#include <iostream>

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
        bool currentCamera;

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
        m_camera.init(Vec3f(0, 0, 3), Vec3f(0), true);

        m_virtualCamera.init(Vec3f(0, 0, 3), Vec3f(0));

        renderer()->addShaderIncludePaths(m_shaderPath);
        m_pipelineDesc.init({m_shaderPath + "draw_indexed.vert", m_shaderPath + "draw_indexed.frag"});


        /*** Ajout d'un deuxième binding pour supporter l'instancing ***/
        std::vector<RHI::VertexInputBinding> bindings = {
            {0, sizeof(DrawIndexedSampleData::Vertex), RHI::VertexInputRate::eVertex  }, // données de vertex (position, normale)
            {1, sizeof(BrickMatrix),                   RHI::VertexInputRate::eInstance} // données par instance (matrice de transformation)
        };
        /*******/
            

        /*** Attributs des vertex classiques + ajout de la matrice modèle par instance ***/
        std::vector<RHI::VertexInputAttribute> attributes = {
            // vertex (pré-existant) (location 0 et 1)
            {0, 0, RHI::Format::eR32G32B32SF, offsetof(DrawIndexedSampleData::Vertex, pos)},
            {1, 0, RHI::Format::eR32G32B32SF, offsetof(DrawIndexedSampleData::Vertex, normal)},

            // matrice (on envoit notre matrice 4x4 comme un vec4) (location 2 à 5)
            {2, 1, RHI::Format::eR32G32B32A32SF, 0},
            {3, 1, RHI::Format::eR32G32B32A32SF, sizeof(Vec4f)},
            {4, 1, RHI::Format::eR32G32B32A32SF, 2 * sizeof(Vec4f)},
            {5, 1, RHI::Format::eR32G32B32A32SF, 3 * sizeof(Vec4f)},

            // couleur (location 6)
            {6, 1, RHI::Format::eR32G32B32A32SF, 4 * sizeof(Vec4f)}
        };
        /*******/


        m_pipelineDesc.setVertexInput(bindings, attributes);

        renderer()->createPipeline(m_pipelineDesc);
        m_pipelineDesc.setUBO(&m_viewUbo, "viewUbo");


        /*** Localisation des modèles de briques ***/
        std::vector<std::string> brickFiles = {
            "models/Brick1.obj",
            "models/Brick2.obj",
            "models/Brick3.obj",
            "models/Brick4.obj",
            "models/Brick5.obj"};
        /*******/


        // Définitions pour les espacements entre les briques
        // inutile dans mon implémentation, mais tout de même implémenté
        float totalX = 0.0f;
        float totalY = 0.0f;
        float totalZ = 0.0f;
        int brickCount = 0;


        /*** Chargement de chaque modèle de brique et création de leurs buffer GPU ***/
        for (const auto &file : brickFiles) {
            TriangleData triData = TriangleMeshLoader::loadTriangleData(file);
    
            /*** Calcul de la taille moyenne des briques ***/
            Vec3f min = Vec3f(FLT_MAX);
            Vec3f max = Vec3f(-FLT_MAX);

            for (const auto &p : triData.position) {
                min = glm::min(min, Vec3f(p));
                max = glm::max(max, Vec3f(p));
            }

            Vec3f size = max - min;

            // Accumuler les espacements
            totalX += size.x;
            totalY += size.y;
            totalZ += size.z;

            brickCount++;
            /*******/


            std::vector<DrawIndexedSampleData::Vertex> vertices;
            vertices.reserve(triData.position.size());

            for (size_t v = 0; v < triData.position.size(); v++) {
                vertices.push_back({Vec3f(triData.position[v]),
                                    Vec3f(triData.normal[v])});
            }

            BrickGPU brick;

            // Chaque brique possède son propre vertex buffer
            brick.vertexBuffer.specialUsage = RHI::Usage::eVertex;
            createAndUploadBuffer(*renderer(), brick.vertexBuffer, vertices, file + " VB");

            // Chaque brique possède son propre index buffer
            brick.indexBuffer.specialUsage = RHI::Usage::eIndex;
            createAndUploadBuffer(*renderer(), brick.indexBuffer, triData.indices, file + " IB");

            brick.indexCount = static_cast<uint32_t>(triData.indices.size());

            m_bricks.push_back(brick);
        }
        /*******/


        /*** Randomizer pour avoir différents type de brique (parmi nos modèles) ***/
        // Fournit par l'IA générative
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> dist(0, m_bricks.size() - 1);
        /*******/


        m_instancesPerBrick.resize(m_bricks.size());
        m_instanceBuffers.resize(m_bricks.size());

        int width = 30; // Nbre de brique en x
        int height = 30; // Nbre de brique en y
        int depth = 10; // Nbre de brique en z
        std::uniform_real_distribution<float> colorDist(0.0f, 1.0f);


        /*** Calcul de l'espace entre briques ***/
        float avgX = totalX / brickCount;
        float avgY = totalY / brickCount;
        float avgZ = totalZ / brickCount;

        // Marge
        float marginX = 0.0f; // 0.01f * avgX;
        float marginY = 0.0f; // 0.01f * avgY;
        float marginZ = 0.0f; // 0.01f * avgZ;

        float spacingX = avgX + marginX;
        float spacingY = avgY + marginY;
        float spacingZ = avgZ + marginZ;
        /*******/


        /*** Création de notre grille 3D de briques ***/
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < height; y++) {
                for (int z = 0; z < depth; z++) {

                    // Garder seulement la surface externe de notre cube (faire quatre murs)
                    if (x == 0 || x == width - 1 || // mur court
                        z == 0 || z == depth - 1 || // mur long
                        y == 0) // sol
                        {
                        // Centrer la boîte avec l'espacement approprié
                        Vec3f pos = Vec3f(
                            (x - width / 2) * spacingX,
                            (y - height / 2) * spacingY,
                            (z - depth / 2) * spacingZ);

                        // Transformation de position dans la grille
                        Mat4f model = glm::translate(Mat4f(1.0f), pos);

                        BrickInstance instance;
                        instance.matrix.m0 = model[0];
                        instance.matrix.m1 = model[1];
                        instance.matrix.m2 = model[2];
                        instance.matrix.m3 = model[3];

                        // couleur aléatoire
                        instance.matrix.color = Vec4f(
                            colorDist(gen),
                            colorDist(gen),
                            colorDist(gen),
                            1.0f);

                        instance.brickTypeIndex = dist(gen);

                        m_instances.push_back(instance);
                    }
                }
            }
        }
        /*******/
        

        /*** Grouper les instances par type = un seul draw call par type de brique ***/
        for (const auto &inst : m_instances) {
            m_instancesPerBrick[inst.brickTypeIndex].push_back(inst.matrix);
        }
        /*******/


        /*** Création d'un buffer GPU par type de brique ***/
        for (size_t i = 0; i < m_bricks.size(); i++) {

            m_instanceBuffers[i].specialUsage = RHI::Usage::eVertex;

            createAndUploadBuffer(
                *renderer(),
                m_instanceBuffers[i],
                m_instancesPerBrick[i],
                "Instance Buffer " + std::to_string(i));
        }
        /*******/
    }

    void shutdown() override { renderer()->removeShaderIncludePaths(m_shaderPath); }

    /*** Implémentation originale de ces méthodes de gestions de camera(pré camera virtuelle) ***/
    // void handleEvent() override { m_virtualCamera.handleEvents(); }
    // void resize(int width, int height) override { m_camera.resize(width, height); }
    // void animate(float deltaTime) override { m_camera.animate(deltaTime); }
    /*******/

    /*** Implémentation modifié de ces méthodes de gestions de camera (post camera virtuelle) ***/
    void handleEvent() override {
        static bool cPressedLastFrame = false;
        bool cPressedNow = ImGui::IsKeyDown(ImGuiKey_C);

        if (cPressedNow && !cPressedLastFrame) {
            changeCamera();
        }
        cPressedLastFrame = cPressedNow;

        if (m_camera.getIsCurrentCamera()) {
            m_camera.handleEvents();
        } else {
            m_virtualCamera.handleEvents();
        }
    }

    void resize(int width, int height) override {
        if (m_camera.getIsCurrentCamera()) {
            m_camera.resize(width, height);
        } else {
            m_virtualCamera.resize(width, height);
        }
    }

    void animate(float deltaTime) override {
        if (m_camera.getIsCurrentCamera()) {
            m_camera.animate(deltaTime);
        } else {
            m_virtualCamera.animate(deltaTime);
        }
    }
    /*******/


    void render() override {
        // Associer la bonne camera au shader
        if (m_camera.getIsCurrentCamera()) {
            m_viewUbo.updateViewUBO(m_camera);
        } else {
            m_viewUbo.updateViewUBO(m_virtualCamera);
        }

        RHI::CommandList commandList;
        commandList.bindPipeline(&m_pipelineDesc);
        
        for (auto &vec : m_instancesPerBrick)
            vec.clear();

        /*** Implémentation du frustum culling ***/
        Frustum frustum = createFrustum(m_camera.getProjectionMatrix() * m_camera.getViewMatrix());

        for (const auto &inst : m_instances) {

            // position = translation de la matrice
            Vec3f position = Vec3f(inst.matrix.m3);

            // Distance minimale et maximale attribué au champ de vision pour savoir quand faire disparaître les briques
            Vec3f min = position - Vec3f(6.0f);
            Vec3f max = position + Vec3f(6.0f);

            // Vérifier si la brique est dans notre intervalle de distance. Si oui, elle ne sera pas render
            if (isBrickVisible(frustum, min, max)) {
                m_instancesPerBrick[inst.brickTypeIndex].push_back(inst.matrix);
            }
        }
        
        // Synchronisation des instances visibles CPU -> GPU.
        for (size_t i = 0; i < m_bricks.size(); i++) {
            createAndUploadBuffer(
                *renderer(),
                m_instanceBuffers[i],
                m_instancesPerBrick[i],
                "Instance Buffer " + std::to_string(i));
        }
        /*******/

        /*** DRAW: Pour chaque type de brique, 1 draw call pour toutes les instance de ce type de brique ***/
        for (size_t i = 0; i < m_bricks.size(); i++) {

            auto &brick = m_bricks[i];

            commandList.useVertexBuffer(0, 0, &brick.vertexBuffer); // géométrie de la brique
            commandList.useIndexBuffer(0, RHI::IndexType::eUint32, &brick.indexBuffer);

            commandList.useVertexBuffer(1, 0, &m_instanceBuffers[i]); // matrices des instances

            // Draw instancié
            commandList.drawIndexed(
                brick.indexCount, // nombre d'indices du mesh
                m_instancesPerBrick[i].size(), // nombre d'instances pour cette brique
                0, 0, 0);
        }
        /*******/
   
        renderer()->compileAndUseCommandList(commandList);
    }

    void displayUI() override {
        ImGui::Begin(name().c_str());
        if (ImGui::Button("Reload Shaders")) { m_pipelineDesc.reloadShaders(); }
        displayInstrumentation("DrawIndexed", m_pipelineDesc, renderer(), gpuTimeHistory);
        ImGui::End();
        
        ImGui::Text("Active Camera: %s", m_camera.getIsCurrentCamera() ? "Main" : "Virtual");

        m_camera.displayUI();
    }

    /*** Gestion du changement de camera ***/
    void changeCamera() {
        bool mainActive = m_camera.getIsCurrentCamera();

        m_camera.setIsCurrentCamera(!mainActive);
        m_virtualCamera.setIsCurrentCamera(mainActive);

        if (m_camera.getIsCurrentCamera()) {
            std::cout << "[Camera] Switched to MAIN camera\n";
        } else {
            std::cout << "[Camera] Switched to VIRTUAL camera\n";
        }
    }
    /*******/

    

private:
    const std::string m_shaderPath = "src/drawSamples/DrawIndexed/shaders/";
    Camera m_camera; // Main camera
    Camera m_virtualCamera; // Virtual camera
    DrawIndexedSampleData::ViewUBO m_viewUbo;
    RHI::PipelineDesc m_pipelineDesc;


    /*** Structure GPU contenant nos buffers et notre nombre d'indices pour une certaine brique ***/
    struct BrickGPU {
        RHI::BufferDesc vertexBuffer;
        RHI::BufferDesc indexBuffer;
        uint32_t indexCount;
    };

    std::vector<BrickGPU> m_bricks;
    /*******/


    /*** Structure de notre matrice de briques 4x4 envoyé au GPU ***/
    struct BrickMatrix {
        Vec4f m0;
        Vec4f m1;
        Vec4f m2;
        Vec4f m3;
        Vec4f color;
    };
    /*******/


    /*** Structure de l'instance d'une brique dans la scène ***/
    struct BrickInstance {
        BrickMatrix matrix; // transformation
        uint32_t brickTypeIndex; // type de brique utilisé
    };
    /*******/

    /*** Structure utilisée pour tester ou est une brique par rapport au frustum de la caméra  ***/
    struct Plan {
        Vec3f normal;
        float distance;

        // Calcul la distance entre un point et le plan
        float getSignedDistanceToPlane(const Vec3f &point) const {
            return glm::dot(normal, point) + distance;
        }
        // Si x > 0 -> le point est devant le plan -> dans le frustum
        // Si x < 0 -> le point est derrière le plan -> hors du frustum
        // Si x = 0 -> le point est exactement sur le plan
    };
    /*******/

    /*** Structure de notre frustum ***/
    struct Frustum {
        // Un frustum est composé de 6 plans dans le cas de notre simulation 3d soit
        // un plan à gauche, à droite, en haut, en bas, un proche et un loin par rapport à la caméra principale
        Plan planes[6];
    };
    /*******/


    /*** Méthode pour créer notre frustum avec ses plans rempli ***/
    Frustum createFrustum(const Mat4f &view_projection) {
        Frustum frustum;

        // Extraction des 6 plans du frustum à partir de la matrice "view projection"
        // Chaque plan est calculer en combinant la dernière colonne avec une des colonnes principales

        // gauche
        frustum.planes[0] = {Vec3f(view_projection[0][3] + view_projection[0][0], view_projection[1][3] + view_projection[1][0], view_projection[2][3] + view_projection[2][0]), view_projection[3][3] + view_projection[3][0]};
        
        // droite
        frustum.planes[1] = {Vec3f(view_projection[0][3] - view_projection[0][0], view_projection[1][3] - view_projection[1][0], view_projection[2][3] - view_projection[2][0]), view_projection[3][3] - view_projection[3][0]};

        // haut
        frustum.planes[3] = {Vec3f(view_projection[0][3] - view_projection[0][1], view_projection[1][3] - view_projection[1][1], view_projection[2][3] - view_projection[2][1]), view_projection[3][3] - view_projection[3][1]};

        // bas
        frustum.planes[2] = {Vec3f(view_projection[0][3] + view_projection[0][1], view_projection[1][3] + view_projection[1][1], view_projection[2][3] + view_projection[2][1]), view_projection[3][3] + view_projection[3][1]};
         
        // proche
        frustum.planes[4] = {Vec3f(view_projection[0][3] + view_projection[0][2], view_projection[1][3] + view_projection[1][2], view_projection[2][3] + view_projection[2][2]), view_projection[3][3] + view_projection[3][2]};
        
        // loin
        frustum.planes[5] = {Vec3f(view_projection[0][3] - view_projection[0][2], view_projection[1][3] - view_projection[1][2], view_projection[2][3] - view_projection[2][2]), view_projection[3][3] - view_projection[3][2]};

        // On normalise les plans pour faciliter les tests de distance
        for (auto &p : frustum.planes) {
            float len = glm::length(p.normal);
            if (len > 0.0f) {
                p.normal /= len;
                p.distance /= len;
            }
        }

        return frustum;
    }
    /*******/


    /*** Méthode pour vérifier si la brique est dans le frustum ***/
    bool isBrickVisible(const Frustum &frustum, const Vec3f &min, const Vec3f &max) {
        for (int i = 0; i < 6; i++) {
            const Plan &plan = frustum.planes[i];

            Vec3f positiveVertex = min;

            if (plan.normal.x >= 0) positiveVertex.x = max.x;
            if (plan.normal.y >= 0) positiveVertex.y = max.y;
            if (plan.normal.z >= 0) positiveVertex.z = max.z;

            if (plan.getSignedDistanceToPlane(positiveVertex) < 0) {
                return false; // la brique est à l'extérieur du frustum
            }
        }
        return true; // la brique est dans le frustum (et sera render)
    }
    /*******/


    Vec3f halfSize = Vec3f(0.5f); // approx (ou mieux: taille réelle calculée)

    std::vector<BrickInstance> m_instances;
    std::vector<std::vector<BrickMatrix> > m_instancesPerBrick;
    std::vector<RHI::BufferDesc> m_instanceBuffers;

    uint32_t m_indexCount = 0;
    std::deque<nanosecondsF> gpuTimeHistory;
};

REGISTER_SUBAPP("DrawIndexed", SubAppDrawIndexed)