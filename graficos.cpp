
#include "glad.h"
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath>
#include "juego.cpp"
using namespace std;

const unsigned int WINDOW_W = 800;
const unsigned int WINDOW_H = 800;

static const char* vertexShaderSrc = R"GLSL(
#version 330 core
layout(location = 0) in vec2 aPos;   // position in normalized device coords [-1,1]
layout(location = 1) in vec3 aColor; // vertex color
out vec3 vColor;
void main(){
    vColor = aColor;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)GLSL";

static const char* fragmentShaderSrc = R"GLSL(
#version 330 core
in vec3 vColor;
out vec4 FragColor;
void main(){
    FragColor = vec4(vColor, 1.0);
}
)GLSL";

GLuint compileShader(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){
        char buf[1024]; glGetShaderInfoLog(s, 1024, nullptr, buf);
        cerr << "Shader compile error: " << buf << endl;
    }
    return s;
}

GLuint createProgram(){
    GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSrc);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSrc);
    GLuint p = glCreateProgram();
    glAttachShader(p, vs); glAttachShader(p, fs);
    glLinkProgram(p);
    GLint ok; glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if(!ok){
        char buf[1024]; glGetProgramInfoLog(p, 1024, nullptr, buf);
        cerr << "Program link error: " << buf << endl;
    }
    glDeleteShader(vs); glDeleteShader(fs);
    return p;
}

void addQuad(vector<float>& verts, float x0, float y0, float x1, float y1, const float color[3]){
    verts.insert(verts.end(), {x0,y0, color[0],color[1],color[2]});
    verts.insert(verts.end(), {x1,y0, color[0],color[1],color[2]});
    verts.insert(verts.end(), {x1,y1, color[0],color[1],color[2]});
    verts.insert(verts.end(), {x0,y0, color[0],color[1],color[2]});
    verts.insert(verts.end(), {x1,y1, color[0],color[1],color[2]});
    verts.insert(verts.end(), {x0,y1, color[0],color[1],color[2]});
}

vector<float> makeCircle(float cx, float cy, float r, int segments, const float color[3]){
    vector<float> v;
    // center
    v.insert(v.end(), {cx, cy, color[0],color[1],color[2]});
    for(int i=0;i<=segments;i++){
        float a = (float)i / (float)segments * 2.0f * M_PI;
        float x = cx + cosf(a)*r;
        float y = cy + sinf(a)*r;
        v.insert(v.end(), {x,y, color[0],color[1],color[2]});
    }
    return v;
}


void boardToNDC(int bx, int by, float &cx, float &cy, float &sqSize){
    const float margin = 0.05f;
    const float half = 0.9f;
    sqSize = (half*2.0f - margin*2.0f) / 8.0f;
    float left = -half + margin;
    float bottom = -half + margin;
    cx = left + (bx + 0.5f) * sqSize;
    cy = bottom + (by + 0.5f) * sqSize;
}

Ficha* fichaSeleccionada = nullptr;
vector<tuple<int,int,int>> movimientosValidos;
DamasGame* pJuego = nullptr;
bool blancasIA = false;   
bool negrasIA  = true;   
int turnLogic = 0;      //0 white,  1 black

void cursorToBoard(GLFWwindow* window, double xpos, double ypos, int &bx, int &by){

    float ndcX = (float)(xpos / WINDOW_W)*2.0f - 1.0f;
    float ndcY = 1.0f - (float)(ypos / WINDOW_H)*2.0f; 

    const float margin = 0.05f;
    const float half = 0.9f;
    float left = -half + margin;
    float bottom = -half + margin;
    float boardSize = (half*2.0f - margin*2.0f);
    float sqSize = boardSize / 8.0f;

    float relX = ndcX - left;
    float relY = ndcY - bottom;

    bx = (int)(relX / sqSize);
    by = (int)(relY / sqSize);

    if(bx < 0) bx = -1;
    if(bx > 7) bx = -1;
    if(by < 0) by = -1;
    if(by > 7) by = -1;
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods){
    if(button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS){
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        int bx, by;
        cursorToBoard(window, xpos, ypos, bx, by);
        if(bx == -1 || by == -1) return; // fuera del tablero

        int fila = 7 - by;
        int col = bx;

        if(pJuego == nullptr) return;

        if(fichaSeleccionada == nullptr){
            Ficha* f = nullptr;
            if(turnLogic == 0){
                for(Ficha* wf : pJuego->tablero.whites){
                    if(wf->alive && wf->x == fila && wf->y == col){
                        f = wf;
                        break;
                    }
                }
            } else {
                for(Ficha* bf : pJuego->tablero.blacks){
                    if(bf->alive && bf->x == fila && bf->y == col){
                        f = bf;
                        break;
                    }
                }
            }
            if(f != nullptr){
                fichaSeleccionada = f;
                movimientosValidos = fichaSeleccionada->posiblesMovimientos(pJuego->tablero);
            }
        } else {
            // verifica si movimiento valido
            bool movValido = false;
            tuple<int,int,int> movSeleccionado;
            for(auto &m : movimientosValidos){
                int dx = std::get<0>(m);
                int dy = std::get<1>(m);
                if(dx == fila && dy == col){
                    movValido = true;
                    movSeleccionado = m;
                    break;
                }
            }
            if(movValido){
                pJuego->tablero.aplicarMovimiento(fichaSeleccionada,
                                                 std::get<0>(movSeleccionado), std::get<1>(movSeleccionado),
                                                 std::get<2>(movSeleccionado));
                turnLogic = !turnLogic;
                fichaSeleccionada = nullptr;
                movimientosValidos.clear();
            } else {
                fichaSeleccionada = nullptr;
                movimientosValidos.clear();
            }
        }
    }
}

int main(){
    if(!glfwInit()){
        cerr<<"Failed to init GLFW"<<endl; return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(WINDOW_W, WINDOW_H, "Tablero de Damas", nullptr, nullptr);
    if(!window){ cerr<<"Failed to create window"<<endl; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        cerr<<"Failed to init GLAD"<<endl; return -1;
    }

    glfwSetMouseButtonCallback(window, mouse_button_callback);

    GLuint program = createProgram();
    glUseProgram(program);

    vector<float> boardVerts;
    float white[3] = {0.95f, 0.95f, 0.9f};
    float dark[3]  = {0.2f, 0.3f, 0.2f};
    for(int y=0;y<8;y++){
        for(int x=0;x<8;x++){
            float cx,cy,sq;
            boardToNDC(x,y,cx,cy,sq);
            float x0 = cx - sq*0.5f; float x1 = cx + sq*0.5f;
            float y0 = cy - sq*0.5f; float y1 = cy + sq*0.5f;
            bool isDark = ((x+y)&1)==0;
            addQuad(boardVerts, x0,y0,x1,y1, isDark?dark:white);
        }
    }

    GLuint boardVAO, boardVBO;
    glGenVertexArrays(1, &boardVAO);
    glGenBuffers(1, &boardVBO);
    glBindVertexArray(boardVAO);
    glBindBuffer(GL_ARRAY_BUFFER, boardVBO);
    glBufferData(GL_ARRAY_BUFFER, boardVerts.size()*sizeof(float), boardVerts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(2*sizeof(float)));
    glBindVertexArray(0);

    GLuint circleVAO, circleVBO;
    glGenVertexArrays(1,&circleVAO);
    glGenBuffers(1,&circleVBO);
    glBindVertexArray(circleVAO);
    glBindBuffer(GL_ARRAY_BUFFER, circleVBO);
    glBufferData(GL_ARRAY_BUFFER, 1024*5*sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(2*sizeof(float)));
    glBindVertexArray(0);

    DamasGame juego;
    juego.tablero.inicializar();
    pJuego = &juego;

    int profundidad = 3; // AQUI HAY QUE CAMBIAR PARA QUE SE PUEDA COLOCAR DE MANERA DINAMICA CUANTO DE PROFUNIDAD O QUE NIVEL SERA
    double lastMove = glfwGetTime();
    double moveDelay = 4; 

    glClearColor(0.1f,0.1f,0.1f,1.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    while(!glfwWindowShouldClose(window)){
        glfwPollEvents();
        glClear(GL_COLOR_BUFFER_BIT);
        if (pJuego->juegoTerminado()) {
            Resultado r = pJuego->determinarGanador();
            string titulo;
            if (r == whiteWin) titulo = "Ganan blancas!";
            else if (r == blackWin) titulo = "Ganan negras!";
            else titulo = "Empate!";

            glfwSetWindowTitle(window, titulo.c_str());
        }

        // Evitar que la IA realice un movimiento rapido
        if (glfwGetTime() - lastMove > moveDelay) {
            bool iaToca = (turnLogic == 0 ? blancasIA : negrasIA);
            if (iaToca) {
                AI ia(turnLogic, profundidad);
                auto movs = juego.tablero.generarMovimientos(turnLogic);
                if (!movs.empty()) {
                    auto mov = ia.mejorMovimiento(juego.tablero);
                    juego.tablero.aplicarMovimiento(std::get<0>(mov), std::get<1>(mov), std::get<2>(mov), std::get<3>(mov));
                }
                turnLogic = !turnLogic;
                lastMove = glfwGetTime();
            }
        }
        glBindVertexArray(boardVAO);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(boardVerts.size()/5));
        glBindVertexArray(0);

        //dibujar movimientos validos
        if(fichaSeleccionada != nullptr){
            glBindVertexArray(circleVAO);
            float highlightColor[3] = {0.2f, 0.7f, 0.2f};
            for(auto &m : movimientosValidos){
                int dx = std::get<0>(m);
                int dy = std::get<1>(m);
                float cx, cy, sq;
                boardToNDC(dy, 7 - dx, cx, cy, sq);
                float radius = sq * 0.3f; 
                float color[3] = {highlightColor[0], highlightColor[1], highlightColor[2]};
                vector<float> circ = makeCircle(cx, cy, radius, 40, color);
                glBindBuffer(GL_ARRAY_BUFFER, circleVBO);
                glBufferSubData(GL_ARRAY_BUFFER, 0, circ.size()*sizeof(float), circ.data());
                glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)(circ.size()/5));
            }
            glBindVertexArray(0);
        }

        glBindVertexArray(circleVAO);
        for(Ficha* f : juego.tablero.whites){
            if(f->alive){
                float cx,cy,sq;
                boardToNDC(f->y, 7 - f->x, cx, cy, sq);
                float radius = sq * 0.38f; 
                float color[3];
                if(f->color==0) { color[0]=0.95f; color[1]=0.9f; color[2]=0.6f; } // light pieces
                else            { color[0]=0.15f; color[1]=0.05f; color[2]=0.15f; } // dark pieces

                vector<float> circ = makeCircle(cx, cy, radius, 40, color);
                glBindBuffer(GL_ARRAY_BUFFER, circleVBO);
                glBufferSubData(GL_ARRAY_BUFFER, 0, circ.size()*sizeof(float), circ.data());
                glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)(circ.size()/5));
                float outlineColor[3] = {color[0]*0.6f, color[1]*0.6f, color[2]*0.6f};
                vector<float> ring = makeCircle(cx, cy, radius*0.98f, 40, outlineColor);
                glBufferSubData(GL_ARRAY_BUFFER, 0, ring.size()*sizeof(float), ring.data());
                glDrawArrays(GL_LINE_LOOP, 1, (GLsizei)(ring.size()/5 - 1));
            }
        }
        for(Ficha* f : juego.tablero.blacks){
            if(f->alive){
                float cx,cy,sq;
                boardToNDC(f->y, 7 - f->x, cx, cy, sq);
                float radius = sq * 0.38f; 
                float color[3];
                if(f->color==0) { color[0]=0.95f; color[1]=0.9f; color[2]=0.6f; } // white
                else            { color[0]=0.15f; color[1]=0.05f; color[2]=0.15f; } // black

                vector<float> circ = makeCircle(cx, cy, radius, 40, color);
                glBindBuffer(GL_ARRAY_BUFFER, circleVBO);
                glBufferSubData(GL_ARRAY_BUFFER, 0, circ.size()*sizeof(float), circ.data());
                glDrawArrays(GL_TRIANGLE_FAN, 0, (GLsizei)(circ.size()/5));
                float outlineColor[3] = {color[0]*0.6f, color[1]*0.6f, color[2]*0.6f};
                vector<float> ring = makeCircle(cx, cy, radius*0.98f, 40, outlineColor);
                glBufferSubData(GL_ARRAY_BUFFER, 0, ring.size()*sizeof(float), ring.data());
                glDrawArrays(GL_LINE_LOOP, 1, (GLsizei)(ring.size()/5 - 1));
            }
        }
        glBindVertexArray(0);

        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1,&boardVAO);
    glDeleteBuffers(1,&boardVBO);
    glDeleteVertexArrays(1,&circleVAO);
    glDeleteBuffers(1,&circleVBO);
    glDeleteProgram(program);

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
