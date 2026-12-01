// **********************************************************************
// PUCRS/Escola Polit�cnica
// COMPUTA��O GR�FICA
//
// Programa b�sico para criar aplicacoes 3D em OpenGL
//
// Marcio Sarroglia Pinho
// pinho@pucrs.br
// **********************************************************************

#include <iostream>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <cstdio>
#include <cctype>

using namespace std;


#ifdef WIN32
#include <windows.h>
#include <glut.h>
#else
#include <sys/time.h>
#endif

#ifdef __APPLE__
#include <GLUT/glut.h>
#endif

#ifdef __linux__
#include <GL/glut.h>
#endif

#include "Temporizador.h"
#include "ListaDeCoresRGB.h"
#include "Ponto.h"
#include <vector>

Temporizador T;
double AccumDeltaT=0;

// Struct do cubo usuario
typedef struct {
    Ponto posicaoTranslate; // gltranslateF
    float corR, corG, corB; // glColor3f
    float tamanhoCubo; // glutSolidCube
} cuboUsuario;

// Situacao de um cubo PEDRA
enum {
    PEDRA_NO_PISO,
    PEDRA_CAINDO,
    PEDRA_NO_PORAO
};

// Struct do cubo pedra
typedef struct {
    Ponto posicaoTranslate; // gltranslateF
    float corR, corG, corB; // glColor3f
    float tamanhoCubo; // glutSolidCube
    int estado; // PEDRA_NO_PISO, PEDRA_CAINDO ou PEDRA_NO_PORAO
    float velocidadeQueda; // usada somente enquanto a PEDRA esta caindo
} cuboPedra;

// Struct do cubo que anda no PORAO
typedef struct {
    Ponto posicaoTranslate;
    float corR, corG, corB;
    float tamanhoCubo;
    float dirX, dirZ; // direcao atual do movimento
    float tempoDirecao; // segundos que faltam para sortear outra direcao
} cuboPorao;

// Struct do buraco do PISO (ocupa 2x2 ladrilhos)
typedef struct {
    float x, z; // centro do buraco
    bool aberto;
    float tempo; // segundos que faltam para abrir ou fechar
} buracoPiso;

cuboUsuario usuario;

vector<cuboPedra> pedras;
vector<cuboPorao> cubosPorao;
vector<buracoPiso> buracos;

// Dimensoes do cenario. O PISO e o PORAO vao de -LIMITE ate +LIMITE em X e Z
const int LIMITE = 10;
const float ALTURA_PISO = -1.0f;    // Y dos ladrilhos do PISO
const float ALTURA_PORAO = -9.0f;   // Y dos ladrilhos do PORAO
const float ALTURA_PAREDE = 1.5f;
const float ESPESSURA_PAREDE = 0.5f;

// Parametros do jogo
const int NRO_PEDRAS = 6;
const int NRO_CUBOS_PORAO = 4;
const int NRO_BURACOS = 4;
const float PASSO_TEMPO = 1.0f/30;  // tempo de cada atualizacao do jogo
const float GRAVIDADE = 15.0f;
const float VELOCIDADE_PORAO = 2.5f;

bool fimDeJogo = false;

GLfloat AspectRatio, angulo=0;

// Controle do modo de projecao
// 0: Projecao Paralela Ortografica; 1: Projecao Perspectiva
// A funcao "PosicUser" utiliza esta variavel. O valor dela eh alterado
// pela tecla 'p'
int ModoDeProjecao = 1;


// Controle do modo de projecao
// 0: Wireframe; 1: Faces preenchidas
// A funcao "Init" utiliza esta variavel. O valor dela eh alterado
// pela tecla 'e'
int ModoDeExibicao = 1;

double nFrames=0;
double TempoTotal=0;

// Posicao do observador, trocada pelas teclas 1 a 4
// 1: de frente, vendo o PISO e o PORAO
// 2: de cima
// 3: dentro do PORAO
// 4: seguindo o usuario
int posicaoObservador = 1;

// **********************************************************************
// void mudaPosicaoObservador()
//      Posiciona o observador de acordo com a tecla escolhida (1 a 4)
// **********************************************************************
void mudaPosicaoObservador(){

    Ponto obs, alvo;

    switch (posicaoObservador) {
        case 2: // De cima
            obs.set(0, 20, 4);
            alvo.set(0, 0, 0);
            break;
        case 3: // PORAO
            obs.set(0, -3, 16);
            alvo.set(0, -8, 0);
            break;
        case 4: // Atras e acima do usuario
            obs = usuario.posicaoTranslate + Ponto(0, 6, 8);
            alvo = usuario.posicaoTranslate;
            break;
        default: // De frente
            obs.set(0, 8, 17);
            alvo.set(0, -3, 0);
            break;
    }
    gluLookAt(obs.x, obs.y, obs.z,      // Posicao do Observador
              alvo.x, alvo.y, alvo.z,   // Posicao do Alvo
              0.0f,1.0f,0.0f);
}
// **********************************************************************
//  void formaCuboUsuario()
//        Forma o cubo que o usuario move
// **********************************************************************
void formaCuboUsuario(){
    // Cubo que o usuario move com as teclas arrow
    glPushMatrix();
		glTranslatef (usuario.posicaoTranslate.x, usuario.posicaoTranslate.y, usuario.posicaoTranslate.z);
		glColor3f(usuario.corR, usuario.corG, usuario.corB); // Cinza
        glutSolidCube(usuario.tamanhoCubo);
	glPopMatrix();
}

// Teclas para mover o cubo
bool teclaW = false;
bool teclaS = false;
bool teclaA = false;
bool teclaD = false;

// Velocidade definida
float velocidade = 0.2f;

// Variavel de controle para bloquear o movimento do usuario
// se tentar empurrar duas pedras juntas
bool usuarioBloqueado = false;

// **********************************************************************
//  bool colide(Ponto A, Ponto B)
//        Teste de colisao entre dois cubos de lado 2 (envelopes AABB).
//        Ha colisao quando a distancia entre os centros eh menor que 2
//        nos tres eixos. O 1.999 evita erro de arredondamento quando os
//        cubos estao apenas encostados.
// **********************************************************************
bool colide(Ponto A, Ponto B) {
    return fabs(A.x - B.x) < 1.999 &&
           fabs(A.y - B.y) < 1.999 &&
           fabs(A.z - B.z) < 1.999;
}

// **********************************************************************
//  bool bateNaParede(float x, float z)
//        Verifica se um cubo de lado 2, com centro em (x,z), passa dos
//        limites do tabuleiro. Serve para o PISO e para o PORAO.
// **********************************************************************
bool bateNaParede(float x, float z) {
    return fabs(x) > LIMITE - 0.999 || fabs(z) > LIMITE - 0.999;
}

// **********************************************************************
//  bool bateNoBuraco(Ponto P)
//        Verifica se um cubo de lado 2 fica em cima de um buraco aberto
// **********************************************************************
bool bateNoBuraco(Ponto P) {
    for (int i = 0; i < buracos.size(); i++) {
        if (buracos[i].aberto && fabs(P.x - buracos[i].x) < 1.999 &&
            fabs(P.z - buracos[i].z) < 1.999) {
            return true;
        }
    }
    return false;
}

// **********************************************************************
//  bool pedraColide(int i, float passoX, float passoZ)
//        Verifica se a PEDRA i, ao andar (passoX, passoZ), colide com
//        uma parede ou com outra PEDRA do PISO
//        (passoX = direita/esquerda,
//        passoZ = frente/atras)
// **********************************************************************
bool pedraColide(int i, float passoX, float passoZ) {

    // Posicao da PEDRA apos o movimento
    Ponto nova = pedras[i].posicaoTranslate + Ponto(passoX, 0, passoZ);

    if (bateNaParede(nova.x, nova.z)) {
        return true;
    }

    for (int j = 0; j < pedras.size(); j++) {

        // Nao compara a mesma PEDRA, nem as que ja cairam
        if (j == i || pedras[j].estado != PEDRA_NO_PISO){
            continue;
        }
        if (colide(nova, pedras[j].posicaoTranslate)) {
            return true;
        }
    }
    return false;
}

// **********************************************************************
//  void testeDeColisaoEntreCubos(float passoX, float passoZ)
//        Verifica o que o cubo USUARIO encontra ao andar (passoX, passoZ).
//        Se for uma PEDRA livre, ela eh empurrada. Se for parede, buraco,
//        duas PEDRAS ou uma PEDRA presa, o USUARIO fica bloqueado.
// **********************************************************************
void testeDeColisaoEntreCubos(float passoX, float passoZ) {

    Ponto novo = usuario.posicaoTranslate + Ponto(passoX, 0, passoZ);

    usuarioBloqueado = bateNaParede(novo.x, novo.z) || bateNoBuraco(novo);
    if (usuarioBloqueado) {
        return;
    }

    // Conta quantos cubos PEDRA o usuario vai tocar
    int countPedras = 0;
    int tocada = -1;

    for (int i = 0; i < pedras.size(); i++){
        if (pedras[i].estado == PEDRA_NO_PISO && colide(novo, pedras[i].posicaoTranslate)) {
            countPedras++;
            tocada = i;
        }
    }

    // Se tiver duas ou mais, nao tem como empurrar
    if (countPedras >= 2){
        usuarioBloqueado = true;
    }
    else if (countPedras == 1) {
        if (pedraColide(tocada, passoX, passoZ)) {
            // Jogador nao move duas pedras
            usuarioBloqueado = true;
        }
        else {
            pedras[tocada].posicaoTranslate.soma(passoX, 0, passoZ);
        }
    }
}

// **********************************************************************
//  void moveUsuario(float passoX, float passoZ)
//        Move o usuario em um eixo, se ele nao estiver bloqueado
// **********************************************************************
void moveUsuario(float passoX, float passoZ) {
    testeDeColisaoEntreCubos(passoX, passoZ);
    if (!usuarioBloqueado) {
        usuario.posicaoTranslate.soma(passoX, 0, passoZ);
    }
}

// **********************************************************************
//  bool podeAbrirBuraco(float x, float z)
//        Um buraco nao pode abrir embaixo do usuario ou de uma PEDRA,
//        nem junto de outro buraco
// **********************************************************************
bool podeAbrirBuraco(float x, float z) {

    if (fabs(usuario.posicaoTranslate.x - x) < 2.5 &&
        fabs(usuario.posicaoTranslate.z - z) < 2.5) {
        return false;
    }
    for (int i = 0; i < pedras.size(); i++) {
        // Vale tambem para as do PORAO, para uma PEDRA nao cair em cima de outra
        if (fabs(pedras[i].posicaoTranslate.x - x) < 2 &&
            fabs(pedras[i].posicaoTranslate.z - z) < 2) {
            return false;
        }
    }
    for (int i = 0; i < buracos.size(); i++) {
        if (buracos[i].aberto && fabs(buracos[i].x - x) < 3 && fabs(buracos[i].z - z) < 3) {
            return false;
        }
    }
    return true;
}

// **********************************************************************
//  float sorteia(float minimo, float maximo)
// **********************************************************************
float sorteia(float minimo, float maximo) {
    return minimo + (maximo - minimo) * rand() / RAND_MAX;
}

// **********************************************************************
//  void atualizaBuracos(float dt)
//        Abre e fecha os buracos em posicoes e tempos aleatorios
// **********************************************************************
void atualizaBuracos(float dt) {

    for (int i = 0; i < buracos.size(); i++) {
        buracos[i].tempo -= dt;
        if (buracos[i].tempo > 0) {
            continue;
        }

        if (buracos[i].aberto) {
            // Nao fecha enquanto tem PEDRA passando por ele
            bool ocupado = false;
            for (int j = 0; j < pedras.size(); j++) {
                if (pedras[j].estado == PEDRA_CAINDO &&
                    pedras[j].posicaoTranslate.x == buracos[i].x &&
                    pedras[j].posicaoTranslate.z == buracos[i].z) {
                    ocupado = true;
                }
            }
            if (!ocupado) {
                buracos[i].aberto = false;
                buracos[i].tempo = sorteia(1, 3);
            }
        }
        else {
            // Sorteia uma posicao par entre -8 e 8, para encaixar nos ladrilhos.
            // Se ela nao serve, tenta de novo na proxima atualizacao
            float x = (rand() % 9) * 2 - 8;
            float z = (rand() % 9) * 2 - 8;
            if (podeAbrirBuraco(x, z)) {
                buracos[i].x = x;
                buracos[i].z = z;
                buracos[i].aberto = true;
                buracos[i].tempo = sorteia(8, 15);
            }
        }
    }
}

// **********************************************************************
//  void atualizaPedras(float dt)
//        Faz cair as PEDRAS que chegaram a um buraco
// **********************************************************************
void atualizaPedras(float dt) {

    for (int i = 0; i < pedras.size(); i++) {

        if (pedras[i].estado == PEDRA_NO_PISO) {
            for (int j = 0; j < buracos.size(); j++) {
                // A PEDRA cai quando o centro dela passa da borda do buraco
                if (buracos[j].aberto && buracos[j].tempo > 0 &&
                    fabs(pedras[i].posicaoTranslate.x - buracos[j].x) < 1 &&
                    fabs(pedras[i].posicaoTranslate.z - buracos[j].z) < 1) {
                    // Alinha com o buraco para cair sem atravessar o PISO
                    pedras[i].posicaoTranslate.x = buracos[j].x;
                    pedras[i].posicaoTranslate.z = buracos[j].z;
                    pedras[i].estado = PEDRA_CAINDO;
                    pedras[i].velocidadeQueda = 0;
                    // O buraco fecha assim que esta PEDRA terminar de cair
                    buracos[j].tempo = 0;
                    break;
                }
            }
        }
        else if (pedras[i].estado == PEDRA_CAINDO) {
            pedras[i].velocidadeQueda += GRAVIDADE * dt;
            pedras[i].posicaoTranslate.y -= pedras[i].velocidadeQueda * dt;

            // Chegou no chao do PORAO
            if (pedras[i].posicaoTranslate.y <= ALTURA_PORAO + 1) {
                pedras[i].posicaoTranslate.y = ALTURA_PORAO + 1;
                pedras[i].estado = PEDRA_NO_PORAO;
            }
        }
    }
}

// **********************************************************************
//  void sorteiaDirecao(cuboPorao &c)
//        Escolhe uma das 4 direcoes para o cubo do PORAO
// **********************************************************************
void sorteiaDirecao(cuboPorao &c) {
    c.dirX = 0;
    c.dirZ = 0;
    switch (rand() % 4) {
        case 0: c.dirX =  1; break;
        case 1: c.dirX = -1; break;
        case 2: c.dirZ =  1; break;
        case 3: c.dirZ = -1; break;
    }
    c.tempoDirecao = sorteia(1, 3);
}

// **********************************************************************
//  void atualizaCubosPorao(float dt)
//        Anda com os cubos do PORAO de forma aleatoria. Se um cubo vai bater
//        na parede ou em outro cubo, ele fica parado e sorteia outra direcao
// **********************************************************************
void atualizaCubosPorao(float dt) {

    for (int i = 0; i < cubosPorao.size(); i++) {

        cubosPorao[i].tempoDirecao -= dt;
        if (cubosPorao[i].tempoDirecao <= 0) {
            sorteiaDirecao(cubosPorao[i]);
        }

        float passo = VELOCIDADE_PORAO * dt;
        Ponto nova = cubosPorao[i].posicaoTranslate +
                     Ponto(cubosPorao[i].dirX * passo, 0, cubosPorao[i].dirZ * passo);

        bool bloqueado = bateNaParede(nova.x, nova.z);
        for (int j = 0; j < cubosPorao.size(); j++) {
            if (j != i && colide(nova, cubosPorao[j].posicaoTranslate)) {
                bloqueado = true;
            }
        }

        if (bloqueado) {
            sorteiaDirecao(cubosPorao[i]);
        }
        else {
            cubosPorao[i].posicaoTranslate = nova;
        }
    }
}

// **********************************************************************
//  void testeDeColisaoNoPorao()
//        Se um cubo do PORAO colide com uma PEDRA, os dois desaparecem.
//        O jogo termina quando nao ha mais cubos no PORAO.
// **********************************************************************
void testeDeColisaoNoPorao() {

    // Percorre de tras para frente porque remove elementos do vector
    for (int i = (int)cubosPorao.size() - 1; i >= 0; i--) {
        for (int j = 0; j < pedras.size(); j++) {
            if (pedras[j].estado != PEDRA_NO_PISO &&
                colide(cubosPorao[i].posicaoTranslate, pedras[j].posicaoTranslate)) {
                cubosPorao.erase(cubosPorao.begin() + i);
                pedras.erase(pedras.begin() + j);
                break;
            }
        }
    }
    fimDeJogo = cubosPorao.empty();
}

// **********************************************************************
//  void iniciaJogo()
//        Coloca todos os personagens na posicao inicial
// **********************************************************************
void iniciaJogo()
{
    fimDeJogo = false;
    pedras.clear();
    cubosPorao.clear();
    buracos.clear();

    // Definindo cubo do usuario
    usuario.posicaoTranslate.set(0, ALTURA_PISO + 1, 8);
    usuario.corR = 0.0f;
    usuario.corG = 0.7f;
    usuario.corB = 1.0f;
    usuario.tamanhoCubo = 2.0f;

    // Definindo as PEDRAS. Nenhuma comeca encostada na parede,
    // senao nao daria para empurrar em todas as direcoes
    float posPedras[NRO_PEDRAS][2] = { {5,3}, {-4,2}, {0,-1}, {5,-5}, {-5,-5}, {-5,6} };

    for (int i = 0; i < NRO_PEDRAS; i++) {
        cuboPedra p;
        p.posicaoTranslate.set(posPedras[i][0], ALTURA_PISO + 1, posPedras[i][1]);
        p.corR = p.corG = p.corB = 0.3f; // Cinza escuro
        p.tamanhoCubo = 2;
        p.estado = PEDRA_NO_PISO;
        p.velocidadeQueda = 0;
        pedras.push_back(p);
    }

    // Definindo os cubos do PORAO
    float posPorao[NRO_CUBOS_PORAO][2] = { {-6,-6}, {6,-6}, {-6,6}, {6,6} };

    for (int i = 0; i < NRO_CUBOS_PORAO; i++) {
        cuboPorao c;
        c.posicaoTranslate.set(posPorao[i][0], ALTURA_PORAO + 1, posPorao[i][1]);
        c.corR = 0.8f; // Vermelho
        c.corG = 0.1f;
        c.corB = 0.1f;
        c.tamanhoCubo = 2;
        sorteiaDirecao(c);
        cubosPorao.push_back(c);
    }

    // Os buracos comecam fechados e abrem em tempos diferentes
    for (int i = 0; i < NRO_BURACOS; i++) {
        buracoPiso b;
        b.x = b.z = 0;
        b.aberto = false;
        b.tempo = sorteia(0.5, 3);
        buracos.push_back(b);
    }
}

// **********************************************************************
//  void atualizaJogo(float dt)
//        Executa um passo do jogo
// **********************************************************************
void atualizaJogo(float dt)
{
    if (fimDeJogo) {
        return;
    }

    // Cada eixo eh testado separado. Assim, na diagonal, o usuario
    // ainda anda em um eixo quando o outro esta bloqueado
    if (teclaW) moveUsuario(0, -velocidade);
    if (teclaS) moveUsuario(0, velocidade);
    if (teclaA) moveUsuario(-velocidade, 0);
    if (teclaD) moveUsuario(velocidade, 0);

    atualizaBuracos(dt);
    atualizaPedras(dt);
    atualizaCubosPorao(dt);
    testeDeColisaoNoPorao();
}

// **********************************************************************
//  void init(void)
//        Inicializa os parametros globais de OpenGL
// **********************************************************************
void init(void)
{
    glClearColor(1.0f, 1.0f, 0.0f, 1.0f); // Fundo de tela preto

    glClearDepth(1.0);
    glDepthFunc(GL_LESS);
    glEnable(GL_DEPTH_TEST);
    glEnable (GL_CULL_FACE );
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    //glShadeModel(GL_FLAT);

    glColorMaterial ( GL_FRONT, GL_AMBIENT_AND_DIFFUSE );
    if (ModoDeExibicao) // Faces Preenchidas??
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    else
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
}

// **********************************************************************
//
// **********************************************************************
void animate()
{
    double dt;
    dt = T.getDeltaT();
    AccumDeltaT += dt;
    TempoTotal += dt;
    nFrames++;

    if (AccumDeltaT > 1.0/30) // fixa a atualiza��o da tela em 30
    {
        AccumDeltaT = 0;
        angulo+= 1;
        atualizaJogo(PASSO_TEMPO);
        glutPostRedisplay();
    }
    if (TempoTotal > 5.0)
    {
        cout << "Tempo Acumulado: "  << TempoTotal << " segundos. " ;
        cout << "Nros de Frames sem desenho: " << nFrames << endl;
        cout << "FPS(sem desenho): " << nFrames/TempoTotal << endl;
        TempoTotal = 0;
        nFrames = 0;
    }
}


// **********************************************************************
//  void DesenhaCubo()
// **********************************************************************
void DesenhaCubo(float tamAresta)
{
    glBegin ( GL_QUADS );
    // Front Face
    glNormal3f(0,0,1);
    glVertex3f(-tamAresta/2, -tamAresta/2,  tamAresta/2);
    glVertex3f( tamAresta/2, -tamAresta/2,  tamAresta/2);
    glVertex3f( tamAresta/2,  tamAresta/2,  tamAresta/2);
    glVertex3f(-tamAresta/2,  tamAresta/2,  tamAresta/2);
    // Back Face
    glNormal3f(0,0,-1);
    glVertex3f(-tamAresta/2, -tamAresta/2, -tamAresta/2);
    glVertex3f(-tamAresta/2,  tamAresta/2, -tamAresta/2);
    glVertex3f( tamAresta/2,  tamAresta/2, -tamAresta/2);
    glVertex3f( tamAresta/2, -tamAresta/2, -tamAresta/2);
    // Top Face
    glNormal3f(0,1,0);
    glVertex3f(-tamAresta/2,  tamAresta/2, -tamAresta/2);
    glVertex3f(-tamAresta/2,  tamAresta/2,  tamAresta/2);
    glVertex3f( tamAresta/2,  tamAresta/2,  tamAresta/2);
    glVertex3f( tamAresta/2,  tamAresta/2, -tamAresta/2);
    // Bottom Face
    glNormal3f(0,-1,0);
    glVertex3f(-tamAresta/2, -tamAresta/2, -tamAresta/2);
    glVertex3f( tamAresta/2, -tamAresta/2, -tamAresta/2);
    glVertex3f( tamAresta/2, -tamAresta/2,  tamAresta/2);
    glVertex3f(-tamAresta/2, -tamAresta/2,  tamAresta/2);
    // Right face
    glNormal3f(1,0,0);
    glVertex3f( tamAresta/2, -tamAresta/2, -tamAresta/2);
    glVertex3f( tamAresta/2,  tamAresta/2, -tamAresta/2);
    glVertex3f( tamAresta/2,  tamAresta/2,  tamAresta/2);
    glVertex3f( tamAresta/2, -tamAresta/2,  tamAresta/2);
    // Left Face
    glNormal3f(-1,0,0);
    glVertex3f(-tamAresta/2, -tamAresta/2, -tamAresta/2);
    glVertex3f(-tamAresta/2, -tamAresta/2,  tamAresta/2);
    glVertex3f(-tamAresta/2,  tamAresta/2,  tamAresta/2);
    glVertex3f(-tamAresta/2,  tamAresta/2, -tamAresta/2);
    glEnd();

}
void DesenhaParalelepipedo()
{
    glPushMatrix();
        glTranslatef(0,0,-1);
        glScalef(1,1,2);
        glutSolidCube(2);
        //DesenhaCubo(1);
    glPopMatrix();
}

// **********************************************************************
// void DesenhaLadrilho(int corBorda, int corDentro)
// Desenha uma c�lula do piso.
// Eh possivel definir a cor da borda e do interior do piso
// O ladrilho tem largula 1, centro no (0,0,0) e est� sobre o plano XZ
// **********************************************************************
void DesenhaLadrilho(int corBorda, int corDentro)
{
    defineCor(corDentro);// desenha QUAD preenchido
    //glColor3f(1,1,1);
    glBegin ( GL_QUADS );
        glNormal3f(0,1,0);
        glVertex3f(-0.5f,  0.0f, -0.5f);
        glVertex3f(-0.5f,  0.0f,  0.5f);
        glVertex3f( 0.5f,  0.0f,  0.5f);
        glVertex3f( 0.5f,  0.0f, -0.5f);
    glEnd();

    defineCor(corBorda);
    //glColor3f(0,1,0);

    glBegin ( GL_LINE_STRIP );
        glNormal3f(0,1,0);
        glVertex3f(-0.5f,  0.0f, -0.5f);
        glVertex3f(-0.5f,  0.0f,  0.5f);
        glVertex3f( 0.5f,  0.0f,  0.5f);
        glVertex3f( 0.5f,  0.0f, -0.5f);
    glEnd();


}

// **********************************************************************
//  bool ladrilhoAberto(float x, float z)
//        Verifica se o ladrilho com centro em (x,z) faz parte de um buraco
// **********************************************************************
bool ladrilhoAberto(float x, float z)
{
    for (int i = 0; i < buracos.size(); i++) {
        if (buracos[i].aberto && fabs(x - buracos[i].x) < 1 && fabs(z - buracos[i].z) < 1) {
            return true;
        }
    }
    return false;
}

// **********************************************************************
//  void DesenhaTabuleiro(float altura, int cor1, int cor2, bool temBuracos)
//        Desenha os ladrilhos do PISO ou do PORAO, em xadrez.
//        Os ladrilhos que fazem parte de um buraco nao sao desenhados.
// **********************************************************************
void DesenhaTabuleiro(float altura, int cor1, int cor2, bool temBuracos)
{
    // O PISO tambem eh visto por baixo, pela camera do PORAO
    glDisable(GL_CULL_FACE);
    for (int x = -LIMITE; x < LIMITE; x++)
    {
        for (int z = -LIMITE; z < LIMITE; z++)
        {
            if (temBuracos && ladrilhoAberto(x + 0.5f, z + 0.5f)) {
                continue;
            }
            glPushMatrix();
                glTranslatef(x + 0.5f, altura, z + 0.5f);
                // x+z pode ser negativo, por isso o teste com != 0
                DesenhaLadrilho(MediumGoldenrod, ((x + z) % 2 != 0) ? cor1 : cor2);
            glPopMatrix();
        }
    }
    glEnable(GL_CULL_FACE);
}

// **********************************************************************
//  void DesenhaParede(float x, float y, float z, float tamX, float tamY, float tamZ)
//        Desenha um paralelepipedo com centro em (x,y,z)
// **********************************************************************
void DesenhaParede(float x, float y, float z, float tamX, float tamY, float tamZ)
{
    glPushMatrix();
        glTranslatef(x, y, z);
        glScalef(tamX, tamY, tamZ);
        glutSolidCube(1);
    glPopMatrix();
}

// **********************************************************************
//  void DesenhaParedes(float altura)
//        Desenha as 4 paredes em volta de um tabuleiro
// **********************************************************************
void DesenhaParedes(float altura)
{
    float y = altura + ALTURA_PAREDE/2;
    float dist = LIMITE + ESPESSURA_PAREDE/2;
    float comprimento = 2*LIMITE + 2*ESPESSURA_PAREDE;

    DesenhaParede( dist, y, 0, ESPESSURA_PAREDE, ALTURA_PAREDE, comprimento);
    DesenhaParede(-dist, y, 0, ESPESSURA_PAREDE, ALTURA_PAREDE, comprimento);
    DesenhaParede(0, y,  dist, comprimento, ALTURA_PAREDE, ESPESSURA_PAREDE);
    DesenhaParede(0, y, -dist, comprimento, ALTURA_PAREDE, ESPESSURA_PAREDE);
}

// **********************************************************************
//  void DesenhaCubos()
//        Desenha as PEDRAS e os cubos do PORAO
// **********************************************************************
void DesenhaCubos()
{
    for (int i = 0; i < pedras.size(); i++){
        glPushMatrix();
            glTranslatef (pedras[i].posicaoTranslate.x, pedras[i].posicaoTranslate.y, pedras[i].posicaoTranslate.z);
            glColor3f(pedras[i].corR, pedras[i].corG, pedras[i].corB);
            glutSolidCube(pedras[i].tamanhoCubo);
        glPopMatrix();
    }
    for (int i = 0; i < cubosPorao.size(); i++){
        glPushMatrix();
            glTranslatef (cubosPorao[i].posicaoTranslate.x, cubosPorao[i].posicaoTranslate.y, cubosPorao[i].posicaoTranslate.z);
            glColor3f(cubosPorao[i].corR, cubosPorao[i].corG, cubosPorao[i].corB);
            glutSolidCube(cubosPorao[i].tamanhoCubo);
        glPopMatrix();
    }
}

// **********************************************************************
//  void EscreveTexto(float x, float y, const char *texto)
//        Escreve na tela, com x e y entre 0 e 100
// **********************************************************************
void EscreveTexto(float x, float y, const char *texto)
{
    // Troca para uma projecao 2D e guarda a projecao 3D
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, 100, 0, 100, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glColor3f(0, 0, 0);
    glRasterPos2f(x, y);
    for (int i = 0; texto[i] != '\0'; i++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, texto[i]);
    }
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// **********************************************************************
//  void DefineLuz(void)
// **********************************************************************
void DefineLuz(void)
{
  // Define cores para um objeto dourado
  GLfloat LuzAmbiente[]   = {0.4, 0.4, 0.4, 1.0 } ;
  GLfloat LuzDifusa[]   = {0.7, 0.7, 0.7, 1.0};
  GLfloat LuzEspecular[] = {0.9f, 0.9f, 0.9f, 1.0f };
  GLfloat PosicaoLuz0[]  = {0.0f, 15.0f, 15.0f, 1.0f };  // Posi��o da Luz
  GLfloat Especularidade[] = {1.0f, 1.0f, 1.0f, 1.0f};

   // ****************  Fonte de Luz 0

 glEnable ( GL_COLOR_MATERIAL );

   // Habilita o uso de ilumina��o
  glEnable(GL_LIGHTING);

  // Ativa o uso da luz ambiente
  glLightModelfv(GL_LIGHT_MODEL_AMBIENT, LuzAmbiente);
  // Define os parametros da luz n�mero Zero
  glLightfv(GL_LIGHT0, GL_AMBIENT, LuzAmbiente);
  glLightfv(GL_LIGHT0, GL_DIFFUSE, LuzDifusa  );
  glLightfv(GL_LIGHT0, GL_SPECULAR, LuzEspecular  );
  glLightfv(GL_LIGHT0, GL_POSITION, PosicaoLuz0 );
  glEnable(GL_LIGHT0);

  // Ativa o "Color Tracking"
  glEnable(GL_COLOR_MATERIAL);

  // Define a reflectancia do material
  glMaterialfv(GL_FRONT,GL_SPECULAR, Especularidade);

  // Define a concentra��oo do brilho.
  // Quanto maior o valor do Segundo parametro, mais
  // concentrado ser� o brilho. (Valores v�lidos: de 0 a 128)
  glMateriali(GL_FRONT,GL_SHININESS,51);

}
// **********************************************************************

void MygluPerspective(float fieldOfView, float aspect, float zNear, float zFar )
{
    //https://stackoverflow.com/questions/2417697/gluperspective-was-removed-in-opengl-3-1-any-replacements/2417756#2417756
    // The following code is a fancy bit of math that is equivilant to calling:
    // gluPerspective( fieldOfView/2.0f, width/height , 0.1f, 255.0f )
    // We do it this way simply to avoid requiring glu.h
    //GLfloat zNear = 0.1f;
    //GLfloat zFar = 255.0f;
    //GLfloat aspect = float(width)/float(height);
    GLfloat fH = tan( float(fieldOfView / 360.0f * 3.14159f) ) * zNear;
    GLfloat fW = fH * aspect;
    glFrustum( -fW, fW, -fH, fH, zNear, zFar );
}
// **********************************************************************
//  void PosicUser()
// **********************************************************************
void PosicUser()
{

    // Define os par�metros da proje��o Perspectiva
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    // Define o volume de visualiza��o sempre a partir da posicao do
    // observador
    if (ModoDeProjecao == 0)
        glOrtho(-14, 14, -14, 14, 0, 60); // Projecao paralela Orthografica
    else MygluPerspective(90,AspectRatio,0.1,60); // Projecao perspectiva

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    mudaPosicaoObservador();
    
    /*
    gluLookAt(0, 0, 10,   // Posi��o do Observador
              0,0,0,     // Posi��o do Alvo
              0.0f,1.0f,0.0f);
    */

}
// **********************************************************************
//  void reshape( int w, int h )
//		trata o redimensionamento da janela OpenGL
//
// **********************************************************************
void reshape( int w, int h )
{

	// Evita divis�o por zero, no caso de uam janela com largura 0.
	if(h == 0) h = 1;
    // Ajusta a rela��o entre largura e altura para evitar distor��o na imagem.
    // Veja fun��o "PosicUser".
	AspectRatio = 1.0f * w / h;
	// Reset the coordinate system before modifying
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	// Seta a viewport para ocupar toda a janela
    glViewport(0, 0, w, h);
    //cout << "Largura" << w << endl;

	PosicUser();

}

// **********************************************************************
//  void display( void )
// **********************************************************************
float PosicaoZ = -30;
void display( void )
{

	glClear( GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT );

	PosicUser();

	glMatrixMode(GL_MODELVIEW);

    // A luz eh definida depois da camera para ficar fixa no cenario
    DefineLuz();

    DesenhaCubos();
    formaCuboUsuario();

    DesenhaTabuleiro(ALTURA_PISO, Khaki, Wheat, true);
    DesenhaTabuleiro(ALTURA_PORAO, SteelBlue, LightSteelBlue, false);

    glColor3f(0.5f, 0.25f, 0.1f); // Marrom
    DesenhaParedes(ALTURA_PISO);
    glColor3f(0.2f, 0.2f, 0.4f); // Azul escuro
    DesenhaParedes(ALTURA_PORAO);

    char texto[100];
    sprintf(texto, "Cubos no porao: %d", (int)cubosPorao.size());
    EscreveTexto(3, 94, texto);
    if (fimDeJogo) {
        EscreveTexto(25, 55, "VOCE VENCEU! Tecle R para jogar de novo");
    }

	glutSwapBuffers();
}


// **********************************************************************
//  void keyboard ( unsigned char key, int x, int y )
//
//
// **********************************************************************
void keyboard ( unsigned char key, int x, int y )
{
	key = tolower(key); // funciona tambem com o Caps Lock ligado
	switch ( key )
	{
    case 27:        // Termina o programa qdo
      exit ( 0 );   // a tecla ESC for pressionada
      break;
    case 'p':
            ModoDeProjecao = !ModoDeProjecao;
            glutPostRedisplay();
            break;
    case 'e':
            ModoDeExibicao = !ModoDeExibicao;
            init();
            glutPostRedisplay();
            break;

    case '1': // Troca a posicao do observador
    case '2':
    case '3':
    case '4':
            posicaoObservador = key - '0';
            glutPostRedisplay();
            break;

    case 'r': // Reinicia o jogo
            iniciaJogo();
            glutPostRedisplay();
            break;

            
    case 'w':
            teclaW = true;
            break;

    case 's':
            teclaS = true;
            break;

    case 'a':
            teclaA = true;
            break;

    case 'd':
            teclaD = true;
            break;
            
    default:
            cout << key;
    break;
  }
}

void keyboardUp (unsigned char key, int x, int y )
{
    key = tolower(key);
    switch (key) {
        case 'w':
            teclaW = false;
            break;

        case 's':
            teclaS = false;
            break;

        case 'a':
            teclaA = false;
            break;

        case 'd':
            teclaD = false;
            break;
            
    default:
    break;
    }
}

// **********************************************************************
//  void arrow_keys ( int a_keys, int x, int y )
//
//
// **********************************************************************
void arrow_keys ( int a_keys, int x, int y )
{
	switch ( a_keys )
	{
		case GLUT_KEY_UP:       // When Up Arrow Is Pressed...
			glutFullScreen ( ); // Go Into Full Screen Mode
			break;
	    case GLUT_KEY_DOWN:     // When Down Arrow Is Pressed...
			glutInitWindowSize  ( 700, 500 );
			break;
		default:
			break;
	}
}

// **********************************************************************
//  void main ( int argc, char** argv )
//
//
// **********************************************************************
int main ( int argc, char** argv )
{
	glutInit            ( &argc, argv );
	glutInitDisplayMode (GLUT_DOUBLE | GLUT_DEPTH | GLUT_RGB );
	glutInitWindowPosition (0,0);
	glutInitWindowSize  ( 700, 700 );
	glutCreateWindow    ( "Computacao Grafica - Exemplo Basico 3D" );

	init ();
    srand(time(NULL)); // para o jogo ser diferente a cada execucao
    iniciaJogo();
    //system("pwd");

	glutDisplayFunc ( display );
	glutReshapeFunc ( reshape );
    glutIgnoreKeyRepeat(1);
	glutKeyboardFunc ( keyboard );
    glutKeyboardUpFunc ( keyboardUp );
	glutSpecialFunc ( arrow_keys );
	glutIdleFunc ( animate );

	glutMainLoop ( );
	return 0;
}



