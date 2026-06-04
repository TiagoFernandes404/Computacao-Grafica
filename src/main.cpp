
#ifdef _WIN32
#define GLUT_DISABLE_ATEXIT_HACK
#endif
#include <cstdlib>
#include <GL/glew.h>
#include <GL/glut.h>
#include <GL/glu.h>
#include <iostream>
#include "EngineCore.h"

using namespace std;
using namespace Engine;
void processNormalKeys(unsigned char key, int x, int y) {
    if (key == 27)  // tecla ESC
        exit(0);    // termina o programa
}

int main(int argc, char** argv) {
    if (argc < 2) { cerr << "Uso: " << argv[0] << " cena.xml\n"; return 1; }
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DEPTH | GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowSize(state.winWidth, state.winHeight);
    glutCreateWindow("Engine");
#ifndef __APPLE__
    if (glewInit() != GLEW_OK) { cerr << "Erro GLEW\n"; return 1; }
#endif
    initDevIL();
    glutDisplayFunc(renderScene);
    glutIdleFunc(renderScene);
    glutReshapeFunc(changeSize);
    glutSpecialFunc(processSpecialKeys);
    glutKeyboardFunc(processNormalKeys);

    glutPassiveMotionFunc(mouseMove);
    if (readConfig(argv[1]) != 0) { cerr << "Falha em readConfig\n"; return 1; }
    loadModelsAndCreateVBOs();
    generateOrbits(gpGroupRoot);
    glEnable(GL_DEPTH_TEST);
    glutMainLoop();
    return 0;
}
