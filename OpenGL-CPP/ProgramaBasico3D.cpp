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
#include <glut.h>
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

// Struct do cubo pedra
typedef struct {
    Ponto posicaoTranslate; // gltranslateF
    float corR, corG, corB; // glColor3f
    float tamanhoCubo; // glutSolidCube
} cuboPedra;

cuboUsuario usuario;
cuboPedra pedra1, pedra2;

// Vector de pedras
vector<cuboPedra> pedras;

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
Ponto CantoEsquerdo = {-20,-1,-10};

// Mudanca de posicao do observador
// 1 posicao original
// 2 posicao acima
bool mudaPosicao = false;

// **********************************************************************
// void mudaPosicaoObservador()
//      Muda a posicao do observador pela tecla 1
// **********************************************************************
void mudaPosicaoObservador(){

    if (mudaPosicao){
        // Posicao de cima
            gluLookAt(0, 20, 4,   // Posicao do Observador
              0,0,0,     // Posicao do Alvo
              0.0f,1.0f,0.0f);
    }
    else {
        // Posicao original
            gluLookAt(0, 0, 10,   // Posicao do Observador
              0,0,0,     // Posicao do Alvo
              0.0f,1.0f,0.0f);
    }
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
float velocidade = 0.1f;

// Variavel de controle para bloquear o movimento do usuario
// se tentar empurrar duas pedras juntas
bool usuarioBloqueado = false;

// **********************************************************************
//  bool pedraColide(int i, float passoX, float passoY)
//        Esse teste verifica se os cubos PEDRA se colidem
//        Recebe como parametro um indice para comparar uma outra PEDRA
//        e a direcao de onde ela esta 
//        (passoX = direita/esquerda, 
//        passoZ = frente/atras)
// **********************************************************************
bool pedraColide(int i, float passoX, float passoZ) {

    // Posicao das PEDRAS a cada movimento
    float novoX = pedras[i].posicaoTranslate.x + passoX;
    float novoZ = pedras[i].posicaoTranslate.z + passoZ;

    for (int j = 0; j < pedras.size(); j++) {

        // Nao compara a mesma PEDRA
        if (j == i){
            continue;
        }

        // Se a distancia entre as PEDRAS estiverem a menos de 2.
        if (fabs(novoX - pedras[j].posicaoTranslate.x) < 1.999 && 
        fabs(novoZ - pedras[j].posicaoTranslate.z) < 1.999) {
            return true;
        }
    }
    return false;
}

// **********************************************************************
//  void testeDeColisaoEntreCubos()
//        Esse teste verifica se o cubo USUARIO colide com algum 
//        cubo PEDRA em um dos seus lados
// **********************************************************************
void testeDeColisaoEntreCubos() {

    // Conta quantos cubos PEDRA esta tocando
    int countPedras = 0;

    // Usuario nao fica bloqueado a cada frame
    usuarioBloqueado = false;

    for (int i = 0; i < pedras.size(); i++){

        // Calculo da distancia em X do cubo PEDRA em relacao ao cubo do USUARIO  
        float distanciaX = pedras[i].posicaoTranslate.x - usuario.posicaoTranslate.x;
        // Calculo da distancia em Z do cubo PEDRA em relacao ao cubo do USUARIO  
        float distanciaZ = pedras[i].posicaoTranslate.z - usuario.posicaoTranslate.z;

        // Se o cubo PEDRA estiver na frente, alinhado com o cubo do USUARIO 
        // e a distancia em Z estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        // Conta quantas PEDRAS esta tocando
        if (teclaW && distanciaZ < 0 && distanciaZ > -2.0001 && fabs(distanciaX) < 1.999){
            countPedras++;
        }

        // Se o cubo PEDRA estiver atras, alinhado com o cubo do USUARIO 
        // e a distancia em Z estiver entre os dois for 2 (tamanho dos cubos, significando contato)
         // Conta quantas PEDRAS esta tocando
        if (teclaS && distanciaZ > 0 && distanciaZ < 2.0001 && fabs(distanciaX) < 1.999){
            countPedras++;
        }

        // Se o cubo PEDRA estiver na esquerda, alinhado com o cubo do USUARIO 
        // e a distancia em X estiver entre os dois for 2 (tamanho dos cubos, significando contato)
         // Conta quantas PEDRAS esta tocando
        if (teclaA && distanciaX < 0 && distanciaX > -2.0001 && fabs(distanciaZ) < 1.999){
            countPedras++;
        }

        // Se o cubo PEDRA estiver na direita, alinhado com o cubo do USUARIO 
        // e a distancia em X estiver entre os dois for 2 (tamanho dos cubos, significando contato)
         // Conta quantas PEDRAS esta tocando
        if (teclaD && distanciaX > 0 && distanciaX < 2.0001 && fabs(distanciaZ) < 1.999){
            countPedras++;
        }
    }

    // Se tiver duas ou mais, nao tem como empurrar
    if (countPedras >= 2){
        usuarioBloqueado = true;
        return;
    }

    
    for (int i = 0; i < pedras.size(); i++){
        // Calculo da distancia em X do cubo PEDRA em relacao ao cubo do USUARIO  
        float distanciaX = pedras[i].posicaoTranslate.x - usuario.posicaoTranslate.x;
        // Calculo da distancia em Z do cubo PEDRA em relacao ao cubo do USUARIO  
        float distanciaZ = pedras[i].posicaoTranslate.z - usuario.posicaoTranslate.z;

        // Se o cubo PEDRA estiver na frente, alinhado com o cubo do USUARIO 
        // e a distancia em Z estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaW && distanciaZ < 0 && distanciaZ > -2.0001 && fabs(distanciaX) < 1.999){
            
            // Se houve colisao com PEDRA
            if (pedraColide(i, 0, -velocidade)){
                // Jogador nao move duas pedras
                usuarioBloqueado = true;
            }
            else {
                pedras[i].posicaoTranslate.z -= velocidade;
            }
            
        }

        // Se o cubo PEDRA estiver atras, alinhado com o cubo do USUARIO 
        // e a distancia em Z estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaS && distanciaZ > 0 && distanciaZ < 2.0001 && fabs(distanciaX) < 1.999){
            
            // Se houve colisao com PEDRA
            if (pedraColide(i, 0, +velocidade)){
                // Jogador nao move duas pedras
                usuarioBloqueado = true;
            }
            else {
                pedras[i].posicaoTranslate.z += velocidade;
            }
            
        }

        // Se o cubo PEDRA estiver na esquerda, alinhado com o cubo do USUARIO 
        // e a distancia em X estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaA && distanciaX < 0 && distanciaX > -2.0001 && fabs(distanciaZ) < 1.999){
            
            // Se houve colisao com PEDRA
            if (pedraColide(i, -velocidade, 0)){
                // Jogador nao move duas pedras
                usuarioBloqueado = true;
            }
            else {
                pedras[i].posicaoTranslate.x -= velocidade;
            }
            
        }

        // Se o cubo PEDRA estiver na direita, alinhado com o cubo do USUARIO 
        // e a distancia em X estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaD && distanciaX > 0 && distanciaX < 2.0001 && fabs(distanciaZ) < 1.999){
            
            // Se houve colisao com PEDRA
            if (pedraColide(i, +velocidade, 0)){
                // Jogador nao move duas pedras
                usuarioBloqueado = true;
            }
            else {
                pedras[i].posicaoTranslate.x += velocidade;
            }
            
        }
    }
}


// Vou manter esse metodo original para precaucao

/*
// **********************************************************************
//  void testeDeColisaoEntreCubos()
//        Esse teste verifica se o cubo USUARIO colide com algum 
//        cubo PEDRA em um dos seus lados
// **********************************************************************
void testeDeColisaoEntreCubos() {
    for (int i = 0; i < pedras.size(); i++){

        // Calculo da distancia em X do cubo PEDRA em relacao ao cubo do USUARIO  
        float distanciaX = pedras[i].posicaoTranslate.x - usuario.posicaoTranslate.x;
        // Calculo da distancia em Z do cubo PEDRA em relacao ao cubo do USUARIO  
        float distanciaZ = pedras[i].posicaoTranslate.z - usuario.posicaoTranslate.z;

        // Se o cubo PEDRA estiver na frente, alinhado com o cubo do USUARIO 
        // e a distancia em Z estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaW && distanciaZ < 0 && distanciaZ > -2.0001 && fabs(distanciaX) < 1.999){
            pedras[i].posicaoTranslate.z -= velocidade;
        }

        // Se o cubo PEDRA estiver atras, alinhado com o cubo do USUARIO 
        // e a distancia em Z estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaS && distanciaZ > 0 && distanciaZ < 2.0001 && fabs(distanciaX) < 1.999){
            pedras[i].posicaoTranslate.z += velocidade;
        }

        // Se o cubo PEDRA estiver na esquerda, alinhado com o cubo do USUARIO 
        // e a distancia em X estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaA && distanciaX < 0 && distanciaX > -2.0001 && fabs(distanciaZ) < 1.999){
            pedras[i].posicaoTranslate.x -= velocidade;
        }

        // Se o cubo PEDRA estiver na direita, alinhado com o cubo do USUARIO 
        // e a distancia em X estiver entre os dois for 2 (tamanho dos cubos, significando contato)
        if (teclaD && distanciaX > 0 && distanciaX < 2.0001 && fabs(distanciaZ) < 1.999){
            pedras[i].posicaoTranslate.x += velocidade;
        }
        
    }
}
*/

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

    // Definindo cubo do usuario
    usuario.posicaoTranslate.x = -2.0f;
    usuario.posicaoTranslate.y = 0.0f;
    usuario.posicaoTranslate.z = -2.0f;

    usuario.corR = 0.0f;
    usuario.corG = 7.0f;
    usuario.corB = 1.0f;

    usuario.tamanhoCubo = 2.0f;

    // Definindo pedra 1
    pedra1.posicaoTranslate.x = 5.0f;
    pedra1.posicaoTranslate.y = 0.0f;
    pedra1.posicaoTranslate.z = 3.0f;

    pedra1.corR = 0.1f;
    pedra1.corG = 0.1f;
    pedra1.corB = 0.1f;

    pedra1.tamanhoCubo = 2;

    // Definindo pedra 2
    pedra2.posicaoTranslate.x = -4.0f;
    pedra2.posicaoTranslate.y = 0.0f;
    pedra2.posicaoTranslate.z = 2.0f;

    pedra2.corR = 0.1f;
    pedra2.corG = 0.1f;
    pedra2.corB = 0.1f;

    pedra2.tamanhoCubo = 2;

    pedras.push_back(pedra1);
    pedras.push_back(pedra2);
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

    // Realiza o teste de colisao entre cubos a cada frame
    testeDeColisaoEntreCubos();

    // Ir para frente e se o USUARIO nao estiver bloqueado
    if (teclaW && !usuarioBloqueado) {
        usuario.posicaoTranslate.z -= velocidade;
    }

    // Ir para atras e se o USUARIO nao estiver bloqueado
    if (teclaS && !usuarioBloqueado) {
        usuario.posicaoTranslate.z += velocidade;
    }

    // Ir para a esquerda e se o USUARIO nao estiver bloqueado
    if (teclaA && !usuarioBloqueado) {
        usuario.posicaoTranslate.x -= velocidade;
    }

    // // Ir para direita e se o USUARIO nao estiver bloqueado
    if (teclaD && !usuarioBloqueado) {
        usuario.posicaoTranslate.x += velocidade;
    }
    glutPostRedisplay();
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
//
//
// **********************************************************************
void DesenhaPiso()
{
    srand(100); // usa uma semente fixa para gerar sempre as mesma cores no piso
    glPushMatrix();
    glTranslated(CantoEsquerdo.x, CantoEsquerdo.y, CantoEsquerdo.z);
    for(int x=-20; x<20;x++)
    {
        glPushMatrix();
        for(int z=-20; z<20;z++)
        {
            DesenhaLadrilho(MediumGoldenrod, rand()%40);
            glTranslated(0, 0, 1);
        }
        glPopMatrix();
        glTranslated(1, 0, 0);
    }
    glPopMatrix();
}
// **********************************************************************
//  void DefineLuz(void)
// **********************************************************************
void DefineLuz(void)
{
  // Define cores para um objeto dourado
  GLfloat LuzAmbiente[]   = {0.4, 0.4, 0.4 } ;
  GLfloat LuzDifusa[]   = {0.7, 0.7, 0.7};
  GLfloat LuzEspecular[] = {0.9f, 0.9f, 0.9 };
  GLfloat PosicaoLuz0[]  = {0.0f, 3.0f, 5.0f };  // Posi��o da Luz
  GLfloat Especularidade[] = {1.0f, 1.0f, 1.0f};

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
        glOrtho(-10, 10, -10, 10, 0, 7); // Projecao paralela Orthografica
    else MygluPerspective(90,AspectRatio,0.01,50); // Projecao perspectiva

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

	DefineLuz();

	PosicUser();

	glMatrixMode(GL_MODELVIEW);

    for (int i = 0; i < pedras.size(); i++){
        glPushMatrix();
            glTranslatef (pedras[i].posicaoTranslate.x, pedras[i].posicaoTranslate.y, pedras[i].posicaoTranslate.z);
		    glColor3f(pedras[i].corR, pedras[i].corG, pedras[i].corB); // Cinza escuro
            glutSolidCube(pedras[i].tamanhoCubo);
        glPopMatrix();
    }

    formaCuboUsuario();

    DesenhaPiso();

	glutSwapBuffers();
}


// **********************************************************************
//  void keyboard ( unsigned char key, int x, int y )
//
//
// **********************************************************************
void keyboard ( unsigned char key, int x, int y )
{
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

    case '1':
            mudaPosicao = !mudaPosicao;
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
            cout << key;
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



