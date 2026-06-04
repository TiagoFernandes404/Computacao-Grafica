#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>
#include <cstring>    // para strcmp
#include <iomanip>    // para std::fixed e std::setprecision (opcional, para output mais limpo)

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

struct Point3D {
    float x, y, z;
};

// ============================
// Mini‐Vector 3D para Normais e Cálculos Vetoriais
// ============================
struct Vec3 {
    float x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
    Vec3(const Point3D& p) : x(p.x), y(p.y), z(p.z) {} // Construtor a partir de Point3D

    Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
    Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
    Vec3 operator*(float s) const { return Vec3(x * s, y * s, z * s); }
    // Adicionar operador de atribuição a partir de Point3D se necessário, ou usar construtor
};

static Vec3 cross(const Vec3& a, const Vec3& b) {
    return Vec3(
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    );
}

static Vec3 normalize(const Vec3& v) {
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len < 1e-6) return Vec3(0, 0, 0); // Evita divisão por zero e retorna vetor nulo
    return Vec3(v.x / len, v.y / len, v.z / len);
}

// ==================================================
// Função auxiliar para escrever posição, normal e UV
// ==================================================
void writeVertex(ofstream& f,
    float x, float y, float z,
    float nx, float ny, float nz,
    float u, float v)
{
    // Opcional: para um output mais limpo no ficheiro .3d, pode usar manipulação de stream
    // f << std::fixed << std::setprecision(6) // Define 6 casas decimais
    f << x << " " << y << " " << z << " "
        << nx << " " << ny << " " << nz << " "
        << u << " " << v << "\n";
}

// ======================================
// Funções de geração de geometria (.3d) - SEM ALTERAÇÕES NESTAS
// ======================================

void gerPlano(float comprimento, int divisoes, const char* nomeficheiro) {
    ofstream f(nomeficheiro, ios::trunc);
    if (!f.is_open()) { cerr << "Erro ao criar " << nomeficheiro << endl; return; }
    float step = comprimento / divisoes;
    Vec3 N(0, 1, 0);
    for (int i = 0;i < divisoes;i++) {
        for (int j = 0;j < divisoes;j++) {
            float x0 = -comprimento / 2 + j * step;
            float x1 = x0 + step;
            float z0 = -comprimento / 2 + i * step;
            float z1 = z0 + step;
            float u0 = float(j) / divisoes, v0 = float(i) / divisoes;
            float u1 = float(j + 1) / divisoes, v1 = float(i + 1) / divisoes;
            // tri 1
            writeVertex(f, x0, 0, z0, N.x, N.y, N.z, u0, v0);
            writeVertex(f, x1, 0, z0, N.x, N.y, N.z, u1, v0);
            writeVertex(f, x0, 0, z1, N.x, N.y, N.z, u0, v1);
            // tri 2
            writeVertex(f, x1, 0, z0, N.x, N.y, N.z, u1, v0);
            writeVertex(f, x1, 0, z1, N.x, N.y, N.z, u1, v1);
            writeVertex(f, x0, 0, z1, N.x, N.y, N.z, u0, v1);
        }
    }
    f.close();
    cout << "Plano gerado com sucesso em " << nomeficheiro << endl;
}

void gerBox(float comprimento, int divisoes, const char* nomeficheiro) {
    ofstream f(nomeficheiro, ios::trunc);
    if (!f.is_open()) { cerr << "Erro ao criar " << nomeficheiro << endl; return; }
    float step = comprimento / divisoes, half = comprimento / 2;
    for (int face = 0;face < 6;face++) {
        Vec3 N;
        if (face == 0) N = Vec3(0, 1, 0);   // Top
        if (face == 1) N = Vec3(0, -1, 0);  // Bottom
        if (face == 2) N = Vec3(1, 0, 0);   // Right
        if (face == 3) N = Vec3(-1, 0, 0);  // Left
        if (face == 4) N = Vec3(0, 0, 1);   // Front
        if (face == 5) N = Vec3(0, 0, -1);  // Back

        for (int i = 0;i < divisoes;i++) {
            for (int j = 0;j < divisoes;j++) {
                float u_coord0 = -half + j * step; // U local da face
                float u_coord1 = u_coord0 + step;
                float v_coord0 = -half + i * step; // V local da face
                float v_coord1 = v_coord0 + step;

                float tex_u0 = float(j) / divisoes;
                float tex_v0 = float(i) / divisoes;
                float tex_u1 = float(j + 1) / divisoes;
                float tex_v1 = float(i + 1) / divisoes;

                Point3D p0, p1, p2, p3;

                if (face == 0) { // Top (Y+)
                    p0 = { u_coord0, half, v_coord0 }; p1 = { u_coord1, half, v_coord0 };
                    p2 = { u_coord0, half, v_coord1 }; p3 = { u_coord1, half, v_coord1 };
                }
                else if (face == 1) { // Bottom (Y-)
                    p0 = { u_coord0, -half, v_coord1 }; p1 = { u_coord1, -half, v_coord1 }; // Invert v for bottom face UVs
                    p2 = { u_coord0, -half, v_coord0 }; p3 = { u_coord1, -half, v_coord0 };
                }
                else if (face == 2) { // Right (X+)
                    p0 = { half, v_coord0, u_coord1 }; p1 = { half, v_coord0, u_coord0 }; // Invert u for right face UVs
                    p2 = { half, v_coord1, u_coord1 }; p3 = { half, v_coord1, u_coord0 };
                }
                else if (face == 3) { // Left (X-)
                    p0 = { -half, v_coord0, u_coord0 }; p1 = { -half, v_coord0, u_coord1 };
                    p2 = { -half, v_coord1, u_coord0 }; p3 = { -half, v_coord1, u_coord1 };
                }
                else if (face == 4) { // Front (Z+)
                    p0 = { u_coord0, v_coord0, half }; p1 = { u_coord1, v_coord0, half };
                    p2 = { u_coord0, v_coord1, half }; p3 = { u_coord1, v_coord1, half };
                }
                else { // Back (Z-)
                    p0 = { u_coord1, v_coord0, -half }; p1 = { u_coord0, v_coord0, -half }; // Invert u for back face UVs
                    p2 = { u_coord1, v_coord1, -half }; p3 = { u_coord0, v_coord1, -half };
                }

                // Triângulo 1: p0, p1, p2 (ou p0,p2,p1 dependendo da orientação da face)
                // A ordem dos vértices importa para a direção da normal implícita se não for fornecida
                // e para culling. Com normal explícita, a ordem dos pontos define o triângulo.

                // Corrigindo a ordem para a face de baixo (Y-) para que as normais e UVs fiquem consistentes
                // e para as faces laterais, se necessário.
                // A lógica atual para faces da caixa é um pouco complexa devido à orientação das UVs.
                // Simplificando para este exemplo, mas uma revisão completa da geração da caixa seria boa.
                // Para a caixa, cada face é um plano, então a normal é constante por face.
                // Os triângulos são: (p0,p1,p2) e (p1,p3,p2) para um quad p0-p1-p3-p2

                if (face == 1) { // Bottom face, adjust winding
                    writeVertex(f, p0.x, p0.y, p0.z, N.x, N.y, N.z, tex_u0, tex_v1);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u0, tex_v0);
                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u1, tex_v1);

                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u1, tex_v1);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u0, tex_v0);
                    writeVertex(f, p3.x, p3.y, p3.z, N.x, N.y, N.z, tex_u1, tex_v0);
                }
                else if (face == 2) { // Right face
                    writeVertex(f, p0.x, p0.y, p0.z, N.x, N.y, N.z, tex_u1, tex_v0);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u1, tex_v1);
                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u0, tex_v0);

                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u0, tex_v0);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u1, tex_v1);
                    writeVertex(f, p3.x, p3.y, p3.z, N.x, N.y, N.z, tex_u0, tex_v1);
                }
                else if (face == 5) { // Back face
                    writeVertex(f, p0.x, p0.y, p0.z, N.x, N.y, N.z, tex_u1, tex_v0);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u1, tex_v1);
                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u0, tex_v0);

                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u0, tex_v0);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u1, tex_v1);
                    writeVertex(f, p3.x, p3.y, p3.z, N.x, N.y, N.z, tex_u0, tex_v1);
                }
                else { // Top, Left, Front
                    writeVertex(f, p0.x, p0.y, p0.z, N.x, N.y, N.z, tex_u0, tex_v0);
                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u1, tex_v0);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u0, tex_v1);

                    writeVertex(f, p1.x, p1.y, p1.z, N.x, N.y, N.z, tex_u1, tex_v0);
                    writeVertex(f, p3.x, p3.y, p3.z, N.x, N.y, N.z, tex_u1, tex_v1);
                    writeVertex(f, p2.x, p2.y, p2.z, N.x, N.y, N.z, tex_u0, tex_v1);
                }
            }
        }
    }
    f.close();
    cout << "Caixa gerada com sucesso em " << nomeficheiro << endl;
}


void gerCone(float raio, float altura, int slices, int stacks, const char* nomeficheiro) {
    ofstream f(nomeficheiro, ios::trunc);
    if (!f.is_open()) { cerr << "Erro ao criar " << nomeficheiro << endl; return; }
    float angle_step = 2 * M_PI / slices;

    // Base
    for (int i = 0; i < slices; i++) {
        float a0 = i * angle_step;
        float a1 = (i + 1) * angle_step;
        // Coordenadas de textura para a base (mapeamento polar)
        float u_center = 0.5f, v_center = 0.5f;
        float u0_base = 0.5f + 0.5f * cos(a0); float v0_base = 0.5f + 0.5f * sin(a0);
        float u1_base = 0.5f + 0.5f * cos(a1); float v1_base = 0.5f + 0.5f * sin(a1);

        writeVertex(f, 0, 0, 0, 0, -1, 0, u_center, v_center);
        writeVertex(f, raio * cos(a1), 0, raio * sin(a1), 0, -1, 0, u1_base, v1_base);
        writeVertex(f, raio * cos(a0), 0, raio * sin(a0), 0, -1, 0, u0_base, v0_base);
    }

    // Lateral
    for (int j = 0; j < stacks; j++) { // Iterar sobre as stacks
        float h0 = j * (altura / stacks);
        float h1 = (j + 1) * (altura / stacks);
        float r0 = raio * (1.0f - (float)j / stacks);
        float r1 = raio * (1.0f - (float)(j + 1) / stacks);

        for (int i = 0; i < slices; i++) { // Iterar sobre as slices
            float a0 = i * angle_step;
            float a1 = (i + 1) * angle_step;

            Point3D p0 = { r0 * cos(a0), h0, r0 * sin(a0) }; // Ponto inferior esquerdo do quad
            Point3D p1 = { r0 * cos(a1), h0, r0 * sin(a1) }; // Ponto inferior direito
            Point3D p2 = { r1 * cos(a0), h1, r1 * sin(a0) }; // Ponto superior esquerdo
            Point3D p3 = { r1 * cos(a1), h1, r1 * sin(a1) }; // Ponto superior direito

            // Coordenadas de textura para a lateral
            float u0_side = (float)i / slices;
            float u1_side = (float)(i + 1) / slices;
            float v0_side = (float)j / stacks;
            float v1_side = (float)(j + 1) / stacks;

            // Normais para a lateral do cone
            // A normal em P(r*cos(a), h, r*sin(a)) é (altura*cos(a), raio, altura*sin(a)) normalizada
            Vec3 n0 = normalize(Vec3(altura * cos(a0), raio, altura * sin(a0)));
            Vec3 n1 = normalize(Vec3(altura * cos(a1), raio, altura * sin(a1)));
            // Para r1=0 (ponta do cone), a normal é a mesma da base do segmento.

            Vec3 n2 = (r1 < 1e-6) ? n0 : normalize(Vec3(altura * cos(a0), raio, altura * sin(a0)));
            Vec3 n3 = (r1 < 1e-6) ? n1 : normalize(Vec3(altura * cos(a1), raio, altura * sin(a1)));


            // Triângulo 1: p0, p1, p2
            writeVertex(f, p0.x, p0.y, p0.z, n0.x, n0.y, n0.z, u0_side, v0_side);
            writeVertex(f, p1.x, p1.y, p1.z, n1.x, n1.y, n1.z, u1_side, v0_side);
            writeVertex(f, p2.x, p2.y, p2.z, n2.x, n2.y, n2.z, u0_side, v1_side);

            // Triângulo 2: p1, p3, p2
            writeVertex(f, p1.x, p1.y, p1.z, n1.x, n1.y, n1.z, u1_side, v0_side);
            writeVertex(f, p3.x, p3.y, p3.z, n3.x, n3.y, n3.z, u1_side, v1_side);
            writeVertex(f, p2.x, p2.y, p2.z, n2.x, n2.y, n2.z, u0_side, v1_side);
        }
    }
    f.close();
    cout << "Cone gerado com sucesso em " << nomeficheiro << endl;
}


void gerSphere(float raio, int slices, int stacks, const char* nomeficheiro) {
    ofstream f(nomeficheiro, ios::trunc);
    if (!f.is_open()) { cerr << "Erro ao criar " << nomeficheiro << endl; return; }

    for (int i = 0; i <= stacks; ++i) {
        float v_angle = M_PI * (float)i / stacks; // phi
        float y = raio * cos(v_angle);
        float current_radius = raio * sin(v_angle);

        for (int j = 0; j <= slices; ++j) {
            float h_angle = 2 * M_PI * (float)j / slices; // theta
            float x = current_radius * cos(h_angle);
            float z = current_radius * sin(h_angle);

            Vec3 pos(x, y, z);
            Vec3 normal = normalize(pos); // Para uma esfera centrada na origem, a normal é a posição normalizada
            float u = (float)j / slices;
            float v_tex = (float)i / stacks; // v da textura

            // Guardar este ponto (não escrever diretamente ainda, para formar triângulos depois)
            // Mas para este exemplo, vamos escrever como no original, formando triângulos no loop abaixo
        }
    }

    // Emite triângulos com normal (posição normalizada) e UV
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            // Vértices do quad atual
            // Ponto (i, j)
            float v_angle0 = M_PI * (float)i / stacks;
            float h_angle0 = 2 * M_PI * (float)j / slices;
            Point3D p0 = {
                raio * sinf(v_angle0) * cosf(h_angle0),
                raio * cosf(v_angle0),
                raio * sinf(v_angle0) * sinf(h_angle0)
            };
            Vec3 n0 = normalize(Vec3(p0));
            float u0 = (float)j / slices;
            float v0_tex = (float)i / stacks;

            // Ponto (i+1, j)
            float v_angle1 = M_PI * (float)(i + 1) / stacks;
            // h_angle0 é o mesmo
            Point3D p1 = {
                raio * sinf(v_angle1) * cosf(h_angle0),
                raio * cosf(v_angle1),
                raio * sinf(v_angle1) * sinf(h_angle0)
            };
            Vec3 n1 = normalize(Vec3(p1));
            // u0 é o mesmo
            float v1_tex = (float)(i + 1) / stacks;

            // Ponto (i, j+1)
            // v_angle0 é o mesmo
            float h_angle1 = 2 * M_PI * (float)(j + 1) / slices;
            Point3D p2 = {
                raio * sinf(v_angle0) * cosf(h_angle1),
                raio * cosf(v_angle0),
                raio * sinf(v_angle0) * sinf(h_angle1)
            };
            Vec3 n2 = normalize(Vec3(p2));
            float u1 = (float)(j + 1) / slices;
            // v0_tex é o mesmo

            // Ponto (i+1, j+1)
            // v_angle1 é o mesmo
            // h_angle1 é o mesmo
            Point3D p3 = {
                raio * sinf(v_angle1) * cosf(h_angle1),
                raio * cosf(v_angle1),
                raio * sinf(v_angle1) * sinf(h_angle1)
            };
            Vec3 n3 = normalize(Vec3(p3));
            // u1 é o mesmo
            // v1_tex é o mesmo

            // Primeiro triângulo: p0, p1, p2
            writeVertex(f, p0.x, p0.y, p0.z, n0.x, n0.y, n0.z, u0, v0_tex);
            writeVertex(f, p1.x, p1.y, p1.z, n1.x, n1.y, n1.z, u0, v1_tex);
            writeVertex(f, p2.x, p2.y, p2.z, n2.x, n2.y, n2.z, u1, v0_tex);

            // Segundo triângulo: p2, p1, p3
            writeVertex(f, p2.x, p2.y, p2.z, n2.x, n2.y, n2.z, u1, v0_tex);
            writeVertex(f, p1.x, p1.y, p1.z, n1.x, n1.y, n1.z, u0, v1_tex);
            writeVertex(f, p3.x, p3.y, p3.z, n3.x, n3.y, n3.z, u1, v1_tex);
        }
    }
    f.close();
    cout << "Esfera gerada com sucesso em " << nomeficheiro << endl;
}


///////////////////////////////////////////
// Funções para Patches Bézier (MODIFICADAS)
///////////////////////////////////////////

// Função de base de Bernstein (grau 3)
float bernstein(int i, float t) {
    switch (i) {
    case 0: return (1.0f - t) * (1.0f - t) * (1.0f - t);
    case 1: return 3.0f * t * (1.0f - t) * (1.0f - t);
    case 2: return 3.0f * t * t * (1.0f - t);
    case 3: return t * t * t;
    }
    return 0.0f;
}

// Derivada da função de base de Bernstein (grau 3)
// B'_i,n(t) = n * (B_i-1,n-1(t) - B_i,n-1(t))
// Para n=3:
// B'_0,3(t) = -3(1-t)^2
// B'_1,3(t) = 3(1-t)^2 - 6t(1-t)
// B'_2,3(t) = 6t(1-t) - 3t^2
// B'_3,3(t) = 3t^2
float bernstein_derivative(int i, float t) {
    switch (i) {
    case 0: return -3.0f * (1.0f - t) * (1.0f - t);
    case 1: return 3.0f * (1.0f - t) * (1.0f - t) - 6.0f * t * (1.0f - t);
    case 2: return 6.0f * t * (1.0f - t) - 3.0f * t * t;
    case 3: return 3.0f * t * t;
    }
    return 0.0f;
}

// Avalia a posição num patch Bézier
Point3D evalBezierPatch(const vector<Point3D>& patch_control_points, float u, float v) {
    Point3D P{ 0,0,0 };
    for (int i = 0; i < 4; i++) {
        float bu = bernstein(i, u);
        for (int j = 0; j < 4; j++) {
            float bv = bernstein(j, v);
            Point3D C = patch_control_points[i * 4 + j]; // Acede aos 16 pontos de controlo do patch atual
            P.x += C.x * bu * bv;
            P.y += C.y * bu * bv;
            P.z += C.z * bu * bv;
        }
    }
    return P;
}

// Avalia a derivada parcial em relação a U
Point3D evalBezierPatchDerivativeU(const vector<Point3D>& patch_control_points, float u, float v) {
    Point3D dPdu{ 0,0,0 };
    for (int i = 0; i < 4; i++) {
        float bu_prime = bernstein_derivative(i, u);
        for (int j = 0; j < 4; j++) {
            float bv = bernstein(j, v);
            Point3D C = patch_control_points[i * 4 + j];
            dPdu.x += C.x * bu_prime * bv;
            dPdu.y += C.y * bu_prime * bv;
            dPdu.z += C.z * bu_prime * bv;
        }
    }
    return dPdu;
}

// Avalia a derivada parcial em relação a V
Point3D evalBezierPatchDerivativeV(const vector<Point3D>& patch_control_points, float u, float v) {
    Point3D dPdv{ 0,0,0 };
    for (int i = 0; i < 4; i++) {
        float bu = bernstein(i, u);
        for (int j = 0; j < 4; j++) {
            float bv_prime = bernstein_derivative(j, v);
            Point3D C = patch_control_points[i * 4 + j];
            dPdv.x += C.x * bu * bv_prime;
            dPdv.y += C.y * bu * bv_prime;
            dPdv.z += C.z * bu * bv_prime;
        }
    }
    return dPdv;
}

// Calcula a normal num ponto (u,v) do patch Bézier
Vec3 calculateBezierNormal(const vector<Point3D>& patch_control_points, float u, float v) {
    Point3D dPdu_pt = evalBezierPatchDerivativeU(patch_control_points, u, v);
    Point3D dPdv_pt = evalBezierPatchDerivativeV(patch_control_points, u, v);

    Vec3 dPdu_vec(dPdu_pt.x, dPdu_pt.y, dPdu_pt.z);
    Vec3 dPdv_vec(dPdv_pt.x, dPdv_pt.y, dPdv_pt.z);

    // A ordem do cross product afeta a direção da normal.
    // cross(dPdu, dPdv) é comum. Se as normais estiverem invertidas, troque a ordem ou negue o resultado.
    Vec3 normal = cross(dPdu_vec, dPdv_vec);
    return normalize(normal);
}

void gerBezierPatch(const char* patchFile, int tessellationLevel, const char* outputFile) {
    ifstream infile(patchFile);
    if (!infile.is_open()) {
        cerr << "Erro: não consegui abrir o ficheiro de patch " << patchFile << "\n";
        return;
    }

    string line;

    // 1) Lê o número de patches
    if (!getline(infile, line)) { cerr << "Erro ao ler o número de patches\n"; infile.close(); return; }
    int numPatches = 0;
    try { numPatches = stoi(line); }
    catch (const std::exception& e) { cerr << "Erro ao converter numero de patches: " << e.what() << endl; infile.close(); return; }


    // 2) Lê os índices de cada patch (16 por patch)
    vector<vector<int>> patchIndices(numPatches, vector<int>(16));
    for (int i = 0; i < numPatches; ++i) {
        if (!getline(infile, line)) { cerr << "Erro ao ler a linha de índices para o patch " << i << "\n"; infile.close(); return; }
        for (char& c : line) if (c == ',') c = ' '; // Substitui vírgulas por espaços

        stringstream ss(line);
        for (int k = 0; k < 16; ++k) {
            if (!(ss >> patchIndices[i][k])) {
                cerr << "Erro ao extrair indice [" << i << "][" << k << "]\n";
                infile.close(); return;
            }
        }
    }

    // 3) Lê o número de pontos de controlo
    if (!getline(infile, line)) { cerr << "Erro ao ler o número de pontos de controlo\n"; infile.close(); return; }
    int numControlPoints = 0;
    try { numControlPoints = stoi(line); }
    catch (const std::exception& e) { cerr << "Erro ao converter numero de pontos de controlo: " << e.what() << endl; infile.close(); return; }


    // 4) Lê as coordenadas de cada ponto de controlo
    vector<Point3D> allControlPoints(numControlPoints);
    for (int i = 0; i < numControlPoints; ++i) {
        if (!getline(infile, line)) { cerr << "Erro ao ler o ponto de controlo " << i << "\n"; infile.close(); return; }
        for (char& c : line) if (c == ',') c = ' '; // Substitui vírgulas por espaços

        stringstream ss(line);
        if (!(ss >> allControlPoints[i].x >> allControlPoints[i].y >> allControlPoints[i].z)) {
            cerr << "Erro ao extrair coordenadas do ponto de controlo [" << i << "]\n";
            infile.close(); return;
        }
    }
    infile.close(); // Fechar ficheiro de entrada assim que terminar de ler

    // 5) Abre o ficheiro de saída e executa a tesselação
    ofstream fout(outputFile, ios::trunc);
    if (!fout.is_open()) {
        cerr << "Erro: não consegui criar o ficheiro de saída " << outputFile << "\n";
        return;
    }

    for (const auto& currentPatchIndices : patchIndices) {
        // Monta a lista de 16 pontos de controlo para ESTE patch específico
        vector<Point3D> currentPatchControlPoints(16);
        for (int k = 0; k < 16; ++k) {
            if (currentPatchIndices[k] < 0 || currentPatchIndices[k] >= numControlPoints) {
                cerr << "Erro: Indice de ponto de controlo (" << currentPatchIndices[k] << ") fora dos limites para o patch.\n";
                fout.close(); // Fechar ficheiro de saída em caso de erro
                return;
            }
            currentPatchControlPoints[k] = allControlPoints[currentPatchIndices[k]];
        }

        // Tesselação do patch atual
        for (int iu = 0; iu < tessellationLevel; ++iu) {
            float u0 = (float)iu / tessellationLevel;
            float u1 = (float)(iu + 1) / tessellationLevel;
            for (int iv = 0; iv < tessellationLevel; ++iv) {
                float v0 = (float)iv / tessellationLevel;
                float v1 = (float)(iv + 1) / tessellationLevel;

                // Avalia as posições dos quatro cantos da célula (quad) no patch
                Point3D p0_pos = evalBezierPatch(currentPatchControlPoints, u0, v0);
                Point3D p1_pos = evalBezierPatch(currentPatchControlPoints, u1, v0);
                Point3D p2_pos = evalBezierPatch(currentPatchControlPoints, u0, v1);
                Point3D p3_pos = evalBezierPatch(currentPatchControlPoints, u1, v1);

                // Calcula as normais para cada um desses quatro pontos
                Vec3 p0_norm = calculateBezierNormal(currentPatchControlPoints, u0, v0);
                Vec3 p1_norm = calculateBezierNormal(currentPatchControlPoints, u1, v0);
                Vec3 p2_norm = calculateBezierNormal(currentPatchControlPoints, u0, v1);
                Vec3 p3_norm = calculateBezierNormal(currentPatchControlPoints, u1, v1);

                // Coordenadas de textura são simplesmente (u,v) do parâmetro do patch
                // p0_uv = (u0, v0)
                // p1_uv = (u1, v0)
                // p2_uv = (u0, v1)
                // p3_uv = (u1, v1)

                // Escreve os dois triângulos que formam o quad, usando writeVertex
                // Triângulo 1: (p0, p1, p2)
                writeVertex(fout, p0_pos.x, p0_pos.y, p0_pos.z, p0_norm.x, p0_norm.y, p0_norm.z, u0, v0);
                writeVertex(fout, p1_pos.x, p1_pos.y, p1_pos.z, p1_norm.x, p1_norm.y, p1_norm.z, u1, v0);
                writeVertex(fout, p2_pos.x, p2_pos.y, p2_pos.z, p2_norm.x, p2_norm.y, p2_norm.z, u0, v1);

                // Triângulo 2: (p1, p3, p2) - Cuidado com a ordem para consistência da normal implícita se usada
                // Mas como estamos a fornecer normais explícitas, a ordem dos vértices define apenas a forma.
                // A ordem p1,p3,p2 é comum para um quad p0-p1-p3-p2
                writeVertex(fout, p1_pos.x, p1_pos.y, p1_pos.z, p1_norm.x, p1_norm.y, p1_norm.z, u1, v0);
                writeVertex(fout, p3_pos.x, p3_pos.y, p3_pos.z, p3_norm.x, p3_norm.y, p3_norm.z, u1, v1);
                writeVertex(fout, p2_pos.x, p2_pos.y, p2_pos.z, p2_norm.x, p2_norm.y, p2_norm.z, u0, v1);
            }
        }
    }

    fout.close();
    cout << "Patch(es) Bézier gerado(s) com sucesso (com normais e UVs) em " << outputFile << "\n";
}


int main(int argc, char* argv[]) {
    if (argc < 2) {
        cout << "Uso:\n";
        cout << "  generator plane <comprimento> <divisoes> <nomeficheiro.3d>\n";
        cout << "  generator box <comprimento> <divisoes_por_face> <nomeficheiro.3d>\n";
        cout << "  generator cone <raio_base> <altura> <slices> <stacks> <nomeficheiro.3d>\n";
        cout << "  generator sphere <raio> <slices> <stacks> <nomeficheiro.3d>\n";
        cout << "  generator patch <ficheiro_patch.patch> <nivel_tesselacao> <nomeficheiro_saida.3d>\n";
        return 1;
    }

    string primitive = argv[1];

    try {
        if (primitive == "plane" && argc == 5) {
            gerPlano(stof(argv[2]), stoi(argv[3]), argv[4]);
        }
        else if (primitive == "box" && argc == 5) {
            gerBox(stof(argv[2]), stoi(argv[3]), argv[4]);
        }
        else if (primitive == "cone" && argc == 7) {
            gerCone(stof(argv[2]), stof(argv[3]), stoi(argv[4]), stoi(argv[5]), argv[6]);
        }
        else if (primitive == "sphere" && argc == 6) {
            gerSphere(stof(argv[2]), stoi(argv[3]), stoi(argv[4]), argv[5]);
        }
        else if (primitive == "patch" && argc == 5) {
            gerBezierPatch(argv[2], stoi(argv[3]), argv[4]);
        }
        else {
            cerr << "Argumentos inválidos ou tipo de primitiva desconhecido: " << primitive << "\n";
            cout << "Use " << argv[0] << " sem argumentos para ver as opções.\n";
            return 1;
        }
    }
    catch (const std::invalid_argument& ia) {
        cerr << "Argumento inválido: " << ia.what() << '\n';
        return 1;
    }
    catch (const std::out_of_range& oor) {
        cerr << "Argumento fora do intervalo: " << oor.what() << '\n';
        return 1;
    }

    return 0;
}