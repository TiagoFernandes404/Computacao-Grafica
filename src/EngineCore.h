// ---------------- EngineCore.h ----------------
#ifndef ENGINE_CORE_H
#define ENGINE_CORE_H

#ifdef _WIN32
  #define GLUT_DISABLE_ATEXIT_HACK
#endif

// OpenGL e GLUT
#ifdef __APPLE__
  #include <GLUT/glut.h>
#else
  #include <GL/glew.h>
  #include <GL/glut.h>
#endif

#include <IL/il.h>
#include "tinyxml2.h"
#include <vector>
#include <string>
#include <map>
#include <set>
#include <iostream>
#include <cmath>

#ifndef M_PI
  #define M_PI 3.14159265358979323846
#endif

struct Point3D { GLfloat x, y, z, nx, ny, nz, u, v; };
struct Material { GLfloat amb[4], dif[4], spec[4], emi[4]; GLfloat shininess; };
struct ModelVBO { GLuint vboId = 0, texId = 0; int vertexCount = 0; };

struct State {
    int winWidth = 800, winHeight = 600;
    bool warp = false;
    float angle = 0, angle1 = 0;
    Point3D lookAt{0,0,1,0,0,0,0,0};
    Point3D camPos {0,0,10,0,0,0,0,0};
    Point3D up     {0,1,0,0,0,0,0,0};
    float speed = 0.8f, rotSpeed = 0.002f;
    double fov = 60.0, near = 1.0, far = 1000.0;
    GLfloat matAmbient[4]  = {0.2f,0.2f,0.2f,1.0f};
    GLfloat matDiffuse[4]  = {0.8f,0.8f,0.8f,1.0f};
    GLfloat matSpecular[4] = {1.0f,1.0f,1.0f,1.0f};
    GLfloat matEmissive[4] = {0.0f,0.0f,0.0f,1.0f};
    GLfloat shininess = 32.0f;
        // --- novos campos para guardar direção da luz ---
    float lightDirX, lightDirY, lightDirZ;

};

struct Group {
    std::vector<Group> children;
    Point3D translate{0,0,0,0,0,0,0,0};
    Point3D rotate   {0,0,0,0,0,0,0,0};
    Point3D scale    {1,1,1,0,0,0,0,0};
    float angle = 0.0f;
    float translateTime = 0.0f, rotateTime = 0.0f;
    bool translateAlign = false;
    std::vector<Point3D> curvePoints;
    std::vector<int> order;
    std::vector<std::string> models;
    std::vector<std::string> texFiles;
    std::vector<Material> modelMats;
    std::vector<Point3D> orbitPoints;
    bool hasOrbit = false;
};

namespace Engine {
    extern State state;
    extern Group* gpGroupRoot;
    extern std::map<std::string, ModelVBO> gModelCache;

    void drawAxes();
    void drawGroup(Group* g);
    Group* parseGroup(tinyxml2::XMLElement* elem);
    void initDevIL();
    GLuint loadTexture(const std::string& file);
    void collectModelFiles(Group* g, std::set<std::string>& s);
    void loadModelsAndCreateVBOs();
    void generateOrbits(Group* g, int tess = 64);
    int readConfig(const char* cfg);
    void initLights(tinyxml2::XMLDocument& xmlDoc);
    void renderScene();
    void changeSize(int w, int h);
    void processSpecialKeys(int key, int x, int y);
    void mouseMove(int x, int y);
}

#endif // ENGINE_CORE_H