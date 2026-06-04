#ifdef _WIN32
#define GLUT_DISABLE_ATEXIT_HACK
#endif
#include <cstdlib>
#include <GL/glew.h>
#include <GL/glut.h>
#include <GL/glu.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstring>
#include <functional>
#include <IL/il.h>
#include "EngineCore.h"

using namespace std;
using namespace Engine;
using namespace tinyxml2;

// Globals
State Engine::state;
Group* Engine::gpGroupRoot = nullptr;
map<string, ModelVBO> Engine::gModelCache;

void Engine::initDevIL() {
    ilInit();
    ilEnable(IL_ORIGIN_SET);
    ilOriginFunc(IL_ORIGIN_LOWER_LEFT);
}

void Engine::drawAxes() {
    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);
    glColor3f(1, 0, 0); glVertex3f(-100, 0, 0); glVertex3f(100, 0, 0);
    glColor3f(0, 1, 0); glVertex3f(0, -100, 0); glVertex3f(0, 100, 0);
    glColor3f(0, 0, 1); glVertex3f(0, 0, -100); glVertex3f(0, 0, 100);
    glEnd();
    glEnable(GL_LIGHTING);
}

GLuint Engine::loadTexture(const string& file) {
    ILuint id;
    ilGenImages(1, &id);
    ilBindImage(id);
    if (!ilLoadImage((ILstring)file.c_str())) {
        cerr << "Erro ao carregar textura: " << file << endl;
        ilDeleteImages(1, &id);
        return 0;
    }
    ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE);
    int w = ilGetInteger(IL_IMAGE_WIDTH), h = ilGetInteger(IL_IMAGE_HEIGHT);
    unsigned char* imgData = ilGetData();
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgData);
    glBindTexture(GL_TEXTURE_2D, 0);
    ilDeleteImages(1, &id);
    return tex;
}

int Engine::readConfig(const char* cfg) {
    XMLDocument doc;
    if (doc.LoadFile(cfg) != XML_SUCCESS) return 1;

    auto* root = doc.FirstChildElement("world");
    if (!root) return 1;

    // Camera
    if (auto* cam = root->FirstChildElement("camera")) {
        if (auto* pos = cam->FirstChildElement("position")) {
            pos->QueryFloatAttribute("x", &state.camPos.x);
            pos->QueryFloatAttribute("y", &state.camPos.y);
            pos->QueryFloatAttribute("z", &state.camPos.z);
        }
        if (auto* la = cam->FirstChildElement("lookAt")) {
            la->QueryFloatAttribute("x", &state.lookAt.x);
            la->QueryFloatAttribute("y", &state.lookAt.y);
            la->QueryFloatAttribute("z", &state.lookAt.z);
        }
        if (auto* pr = cam->FirstChildElement("projection")) {
            pr->QueryDoubleAttribute("fov", &state.fov);
            pr->QueryDoubleAttribute("near", &state.near);
            pr->QueryDoubleAttribute("far", &state.far);
        }
    }

    // Parse luzes do XML
    initLights(doc);

    // Parse grupo raiz
    if (auto* g = root->FirstChildElement("group")) {
        gpGroupRoot = parseGroup(g);
    }

    return 0;
}
void Engine::drawGroup(Group* g) {
    glPushMatrix();
    for (int op : g->order) {
        switch (op) {
        case 1:
            if (g->translateTime == 0)
                glTranslatef(g->translate.x, g->translate.y, g->translate.z);
            break;
        case 2:
            glRotatef(g->angle, g->rotate.x, g->rotate.y, g->rotate.z);
            break;
        case 3:
            glScalef(g->scale.x, g->scale.y, g->scale.z);
            break;
        }
    }

    for (size_t i = 0; i < g->models.size(); ++i) {
        auto& fn = g->models[i];
        auto& vbo = gModelCache[fn];
        auto& mat = g->modelMats[i];

        glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat.amb);
        glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat.dif);
        glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat.spec);
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, mat.emi);
        glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, mat.shininess);

        glBindTexture(GL_TEXTURE_2D, vbo.texId);
        glBindBuffer(GL_ARRAY_BUFFER, vbo.vboId);

        glEnableClientState(GL_VERTEX_ARRAY);
        glEnableClientState(GL_NORMAL_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);

        glVertexPointer(3, GL_FLOAT, sizeof(Point3D), (void*)offsetof(Point3D, x));
        glNormalPointer(GL_FLOAT, sizeof(Point3D), (void*)offsetof(Point3D, nx));
        glTexCoordPointer(2, GL_FLOAT, sizeof(Point3D), (void*)offsetof(Point3D, u));

        glDrawArrays(GL_TRIANGLES, 0, vbo.vertexCount);

        glDisableClientState(GL_VERTEX_ARRAY);
        glDisableClientState(GL_NORMAL_ARRAY);
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    }

    if (g->hasOrbit) {
        glDisable(GL_LIGHTING);
        glBegin(GL_LINE_LOOP);
        for (auto& p : g->orbitPoints)
            glVertex3f(p.x, p.y, p.z);
        glEnd();
        glEnable(GL_LIGHTING);
    }

    for (auto& c : g->children)
        drawGroup(&c);

    glPopMatrix();
}


static vector<Point3D> readModelFile(const string& path) {
    vector<Point3D> pts;
    ifstream f(path);
    if (!f) { cerr << "Erro ao abrir modelo: " << path << endl; return pts; }
    string line;
    while (getline(f, line)) {
        Point3D p;
        istringstream ss(line);
        if (ss >> p.x >> p.y >> p.z >> p.nx >> p.ny >> p.nz >> p.u >> p.v)
            pts.push_back(p);
    }
    cout << "Modelo " << path << " -> " << pts.size() << " vértices" << endl;
    return pts;
}

static ModelVBO createVBO(const vector<Point3D>& pts) {
    ModelVBO m;
    m.vertexCount = (int)pts.size();
    glGenBuffers(1, &m.vboId);
    glBindBuffer(GL_ARRAY_BUFFER, m.vboId);
    glBufferData(GL_ARRAY_BUFFER, sizeof(Point3D) * pts.size(), pts.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    return m;
}

void Engine::collectModelFiles(Group* g, set<string>& s) {
    if (!g) return;
    for (auto& fn : g->models) s.insert(fn);
    for (auto& c : g->children) collectModelFiles(&c, s);
}

void Engine::loadModelsAndCreateVBOs() {
    set<string> files;
    collectModelFiles(gpGroupRoot, files);
    for (auto& fn : files) {
        auto pts = readModelFile(fn);
        if (pts.empty()) continue;
        ModelVBO vbo = createVBO(pts);
        string tex;
        function<void(Group*)> findTex = [&](Group* grp) {
            for (size_t i = 0;i < grp->models.size();++i)
                if (grp->models[i] == fn && !grp->texFiles[i].empty()) { tex = grp->texFiles[i]; return; }
            for (auto& ch : grp->children) if (tex.empty()) findTex(&ch);
            };
        findTex(gpGroupRoot);
        if (tex.empty()) {
            auto pos = fn.rfind('.');
            tex = fn.substr(0, pos) + ".png";
        }
        vbo.texId = loadTexture(tex);
        gModelCache[fn] = vbo;
    }
}

static vector<Point3D> makeCircle(float r, int tess) {
    vector<Point3D> pts;
    for (int i = 0;i < tess;++i) { float a = 2 * M_PI * i / tess; pts.push_back({ r * cos(a),0,r * sin(a),0,0,0,0,0 }); }
    return pts;
}

void Engine::generateOrbits(Group* g, int tess) {
    if (!g) return;
    if (g->rotateTime > 0 && g->children.size() == 1 && g->children[0].translateTime == 0) {
        auto t = g->children[0].translate;
        float rad = sqrt(t.x * t.x + t.z * t.z);
        g->orbitPoints = makeCircle(rad, tess);
        g->hasOrbit = true;
    }
    for (auto& c : g->children) generateOrbits(&c, tess);
}

// ESTA É A VERSÃO ORIGINAL DE initLights que você tinha
void Engine::initLights(XMLDocument& xmlDoc) {
    // Encontra o elemento <light> no XML
    XMLElement* xLight = xmlDoc.FirstChildElement("world")
        ->FirstChildElement("lights")
        ->FirstChildElement("light");
    if (!xLight) {
        cerr << "Erro: <light> não encontrado\n";
        // Se não encontrar a luz no XML, a iluminação pode não funcionar como esperado
        // ou dependerá de padrões do OpenGL se GL_LIGHT0 for habilitada em outro lugar.
        // Para ser seguro, poderia desabilitar GL_LIGHT0 aqui ou configurar uma luz padrão.
        // Por agora, apenas retorna se não encontrar.
        return;
    }

    // 1) Lê e normaliza direção
    float dirx = xLight->FloatAttribute("dirx"),
        diry = xLight->FloatAttribute("diry"),
        dirz = xLight->FloatAttribute("dirz");
    float len = sqrt(dirx * dirx + diry * diry + dirz * dirz);
    if (len > 1e-6) { // Evitar divisão por zero
        dirx /= len;
        diry /= len;
        dirz /= len;
    }
    else { // Se for (0,0,0), define um padrão para evitar problemas
        dirx = 0.0f; diry = 1.0f; dirz = 0.0f; // Luz de cima
    }


    // 2) Guarda no State para usar em renderScene()
    state.lightDirX = dirx;
    state.lightDirY = diry;
    state.lightDirZ = dirz;

    // 3) Prepara parâmetros da luz (ESTES ERAM OS SEUS VALORES ORIGINAIS)
    GLfloat pos[4] = { dirx,  diry,  dirz,  0.0f };
    GLfloat amb[4] = { 50 / 255.f, 50 / 255.f, 0.0f, 1.0f };  // Amarelo ambiente escuro
    GLfloat dif[4] = { 200 / 255.f,200 / 255.f, 0.0f, 1.0f };// Amarelo difuso
    GLfloat spec[4] = { 1.0f,    1.0f,    1.0f, 1.0f };    // Especular branco

    // 4) Habilita iluminação e normalização de normais
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE);

    // 5) Tratamento de cor e texturas
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
    glEnable(GL_TEXTURE_2D); // Habilita texturas globalmente

    // 6) Aplica parâmetros na luz
    glLightfv(GL_LIGHT0, GL_POSITION, pos); // Posição/Direção da luz (definida em renderScene)
    glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, dif);
    glLightfv(GL_LIGHT0, GL_SPECULAR, spec);

    // Não havia definição de luz ambiente global aqui na sua versão original postada
    // GLfloat global_ambient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    // glLightfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);
}


Group* Engine::parseGroup(XMLElement* elem) {
    Group* g = new Group();
    // transforms
    if (auto* tf = elem->FirstChildElement("transform")) {
        for (XMLElement* t = tf->FirstChildElement(); t; t = t->NextSiblingElement()) {
            string nm = t->Value(); // Usar Value() em vez de Name() para o nome da tag
            if (nm == "translate") { g->order.push_back(1); if (t->QueryFloatAttribute("time", &g->translateTime) == XML_SUCCESS) { g->translateAlign = t->BoolAttribute("align"); for (XMLElement* p = t->FirstChildElement("point");p;p = p->NextSiblingElement("point")) { Point3D P{}; p->QueryFloatAttribute("x", &P.x);p->QueryFloatAttribute("y", &P.y);p->QueryFloatAttribute("z", &P.z); g->curvePoints.push_back(P); } } else { t->QueryFloatAttribute("x", &g->translate.x); t->QueryFloatAttribute("y", &g->translate.y); t->QueryFloatAttribute("z", &g->translate.z); } }
            else if (nm == "rotate") { g->order.push_back(2); if (t->QueryFloatAttribute("time", &g->rotateTime) != XML_SUCCESS) t->QueryFloatAttribute("angle", &g->angle); t->QueryFloatAttribute("x", &g->rotate.x);t->QueryFloatAttribute("y", &g->rotate.y);t->QueryFloatAttribute("z", &g->rotate.z); }
            else if (nm == "scale") { g->order.push_back(3); t->QueryFloatAttribute("x", &g->scale.x); t->QueryFloatAttribute("y", &g->scale.y); t->QueryFloatAttribute("z", &g->scale.z); }
        }
    }
    // models
    if (auto* ms = elem->FirstChildElement("models")) {
        for (XMLElement* m = ms->FirstChildElement("model");m;m = m->NextSiblingElement("model")) {
            const char* f = m->Attribute("file"); if (!f) continue;
            g->models.emplace_back(f);
            string tx;
            if (auto* txe = m->FirstChildElement("texture")) if (auto* ff = txe->Attribute("file")) tx = ff;
            g->texFiles.push_back(tx);
            Material mat; memcpy(mat.amb, state.matAmbient, sizeof(mat.amb)); memcpy(mat.dif, state.matDiffuse, sizeof(mat.dif)); memcpy(mat.spec, state.matSpecular, sizeof(mat.spec)); memcpy(mat.emi, state.matEmissive, sizeof(mat.emi)); mat.shininess = state.shininess;
            if (tx.empty() && m->FirstChildElement("color")) {
                auto readRGB = [&](XMLElement* e, GLfloat out[4]) {int R, G_val, B; e->QueryIntAttribute("R", &R);e->QueryIntAttribute("G", &G_val);e->QueryIntAttribute("B", &B); out[0] = R / 255.f; out[1] = G_val / 255.f; out[2] = B / 255.f; out[3] = 1.f;}; // Renomeado G para G_val
                XMLElement* c = m->FirstChildElement("color"); if (auto* d = c->FirstChildElement("diffuse")) readRGB(d, mat.dif); if (auto* a = c->FirstChildElement("ambient")) readRGB(a, mat.amb); if (auto* s = c->FirstChildElement("specular")) readRGB(s, mat.spec); if (auto* e = c->FirstChildElement("emissive")) readRGB(e, mat.emi); if (auto* sh = c->FirstChildElement("shininess")) sh->QueryFloatAttribute("value", &mat.shininess);
            }
            g->modelMats.push_back(mat);
        }
    }
    // children
    for (XMLElement* c = elem->FirstChildElement("group");c;c = c->NextSiblingElement("group")) {
        // Corrigindo o memory leak que existia na sua versão original e que eu corrigi antes:
        Group* parsedChild = parseGroup(c);
        if (parsedChild) {
            g->children.push_back(*parsedChild);
            delete parsedChild; // Essencial para evitar leak
        }
    }
    return g;
}

void Engine::renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 1) Configura a câmera
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(
        state.camPos.x, state.camPos.y, state.camPos.z,
        state.camPos.x + state.lookAt.x,
        state.camPos.y + state.lookAt.y,
        state.camPos.z + state.lookAt.z,
        state.up.x, state.up.y, state.up.z
    );

    // 2) Atualiza posição da luz direcional NO ESPAÇO DA CÂMERA
    GLfloat lightDir[4] = {
     state.lightDirX,
     state.lightDirY,
     state.lightDirZ,
     0.0f // w = 0.0f para luz direcional
    };
    glLightfv(GL_LIGHT0, GL_POSITION, lightDir); // Define a posição/direção da luz

    // 3) Desenha eixos
    drawAxes();

    // 4) Reset de cor para branco antes dos modelos
    // Esta cor é usada por GL_COLOR_MATERIAL se ativo para ambiente/difuso
    glColor3f(1.0f, 1.0f, 1.0f);

    // 5) Desenha sua cena
    if (gpGroupRoot)
        drawGroup(gpGroupRoot);

    glutSwapBuffers();
}



void Engine::changeSize(int w, int h) {
    if (!h) h = 1;
    float r = (float)w / h;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(state.fov, r, state.near, state.far); glMatrixMode(GL_MODELVIEW);
}

// ESTA É A VERSÃO ORIGINAL DE processSpecialKeys que você tinha
void Engine::processSpecialKeys(int key, int x, int y) {
    float rx = -state.lookAt.z, rz = state.lookAt.x; // Vetor "direita" simplificado (bom para câmara nivelada)
    switch (key) {
    case GLUT_KEY_UP:    state.camPos.x += state.lookAt.x * state.speed; state.camPos.y += state.lookAt.y * state.speed; state.camPos.z += state.lookAt.z * state.speed; break;
    case GLUT_KEY_DOWN:  state.camPos.x -= state.lookAt.x * state.speed; state.camPos.y -= state.lookAt.y * state.speed; state.camPos.z -= state.lookAt.z * state.speed; break;
    case GLUT_KEY_LEFT:  state.camPos.x -= rx * state.speed; state.camPos.z -= rz * state.speed; break;
    case GLUT_KEY_RIGHT: state.camPos.x += rx * state.speed; state.camPos.z += rz * state.speed; break;
    case GLUT_KEY_PAGE_UP:   state.camPos.y += state.speed; break;
    case GLUT_KEY_PAGE_DOWN: state.camPos.y -= state.speed; break;
    }
    glutPostRedisplay();
}

// ESTA É A VERSÃO ORIGINAL DE mouseMove que você tinha
void Engine::mouseMove(int x, int y) {
    static bool warp = false; // Esta variável é local estática, não state.warp
    if (!warp) {
        int cx = state.winWidth / 2, cy = state.winHeight / 2;
        int dx = x - cx, dy = y - cy;
        state.angle += dx * state.rotSpeed;
        state.angle1 -= dy * state.rotSpeed; // Note o -= para dy
        float lim = 89.0f * (float)M_PI / 180.0f;
        state.angle1 = fmaxf(-lim, fminf(lim, state.angle1));
        state.lookAt.x = cos(state.angle1) * sin(state.angle);
        state.lookAt.y = sin(state.angle1);
        state.lookAt.z = cos(state.angle1) * -cos(state.angle); // O seu original
        glutWarpPointer(cx, cy);
        warp = true;
    }
    else {
        warp = false;
    }
    glutPostRedisplay();
}