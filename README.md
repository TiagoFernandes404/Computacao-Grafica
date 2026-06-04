#  Motor 3D — Computação Gráfica 2024/25

> Trabalho prático de **Computação Gráfica** · LCC · Universidade do Minho · 2024/25

Motor gráfico 3D desenvolvido em C++ com OpenGL, capaz de renderizar cenas 3D configuradas via ficheiros XML — incluindo um sistema solar animado com texturas, iluminação e transformações hierárquicas.

---

##  Arquitetura

O projeto é composto por dois executáveis independentes:

```
┌─────────────────────────────────┐     ┌──────────────────────────────────┐
│         generator               │     │            engine                │
│                                 │     │                                  │
│  Gera ficheiros .3d com         │────►│  Lê cenas XML, carrega modelos   │
│  vértices de primitivas:        │     │  e renderiza com OpenGL:         │
│  esfera, caixa, cone, plano,    │     │  VBOs, texturas, iluminação,     │
│  superfícies de Bézier          │     │  transformações hierárquicas     │
└─────────────────────────────────┘     └──────────────────────────────────┘
```

---

##  Estrutura

```
computacao-grafica/
├── src/
│   ├── main.cpp            ← Ponto de entrada do engine
│   ├── EngineCore.h        ← Estruturas de dados e declarações
│   ├── Enginecore.cpp      ← Renderização, câmara, texturas, iluminação
│   ├── generator.cpp       ← Gerador de primitivas 3D
│   ├── tinyxml2.cpp/.h     ← Parser XML (tinyxml2)
│   └── CMakeLists.txt
├── models/                 ← Ficheiros .3d gerados (vértices)
├── scenes/                 ← Cenas XML (sistema solar, config)
├── textures/               ← Texturas das primitivas e planetas
├── tests/                  ← Ficheiros de teste fase 2
├── docs/                   ← Enunciado do projeto
├── CMakeLists.txt
└── .gitignore
```

---

##  Como Compilar e Executar

**Pré-requisitos:** CMake ≥ 3.5, OpenGL, GLUT, GLEW, DevIL

```bash
mkdir build && cd build
cmake ..
make

# Gerar um modelo (exemplo: esfera com raio 1, 20 stacks, 20 slices)
./generator sphere 1 20 20 ../models/sphere.3d

# Arrancar o engine com uma cena
./engine ../scenes/Sistema_solar.xml
```

### Primitivas suportadas pelo generator

| Comando | Descrição |
|---------|-----------|
| `sphere r stacks slices` | Esfera |
| `box x y z divs` | Caixa |
| `cone r h stacks slices` | Cone |
| `plane size divs` | Plano |
| `bezier patch.txt levels` | Superfície de Bézier (teapot) |

---

##  Funcionalidades

- Renderização de primitivas 3D geradas proceduralmente
- Carregamento de cenas via XML com grupos hierárquicos
- Transformações: translação, rotação e escala (estáticas e animadas)
- Câmara interativa com rato e teclado
- VBOs para renderização eficiente
- Iluminação com luz ambiente, difusa e especular
- Texturas via DevIL (suporte a JPEG, PNG, etc.)
- Translação em curvas de Catmull-Rom
- Sistema solar animado com órbitas e texturas dos planetas

---
##  Autores

- [Tiago Fernandes](https://github.com/TiagoFernandes404)
- [Tomás Meireles](https://github.com/tomasmeireles22)

##  Contexto

| | |
|---|---|
| UC | Computação Gráfica |
| Curso | Licenciatura em Ciências da Computação (LCC) |
| Universidade | Universidade do Minho |
| Ano letivo | 2024/25 |
