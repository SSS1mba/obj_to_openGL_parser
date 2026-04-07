#include "parse.h"


static float angleX = 30.0f;
static float angleY = 45.0f;
static int lastX = 0, lastY = 0;
static bool mousePressed = false;

//ƒл€ примера - хочу сделать у модели поворот на -90 и уменьшение в 10 раз
void transformation_proicedure()
{
    float scale = 0.1f;
    glScalef(scale, scale, scale);
    glRotatef(-90, 1.0, 0.0, 0.0);
}

//—юда вставить draw
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

   
    gluLookAt(3.0f, 2.5f, 4.0f, 
        0.0f, 0.0f, 0.0f,  
        0.0f, 1.0f, 0.0f); 

   
    glRotatef(angleX, 1.0f, 0.0f, 0.0f);
    glRotatef(angleY, 0.0f, 1.0f, 0.0f);

    
    glColor3f(0.5f, 0.5f, 0.5f);
    glBegin(GL_LINES);
    for (float i = -2.5f; i <= 2.5f; i += 0.5f) {
        glVertex3f(i, -0.9f, -2.5f);
        glVertex3f(i, -0.9f, 2.5f);
        glVertex3f(-2.5f, -0.9f, i);
        glVertex3f(2.5f, -0.9f, i);
    }
    glEnd();

    
    draw_OBJmodel("small_model_of_cat.obj", transformation_proicedure, 175251);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)w / (float)h, 0.1f, 100.0f);
    glMatrixMode(GL_MODELVIEW);
}

void mouse(int button, int state, int x, int y) {
    std::cout << "mouse" << '\t' << x << '\t' << y << '\t' << state << '\t' << button << '\n';
    if (button == GLUT_LEFT_BUTTON) {
        if (state == GLUT_DOWN) {
            mousePressed = true;
            lastX = x;
            lastY = y;
        }
        else {
            mousePressed = false;
        }
    }
}


void motion(int x, int y) {
    std::cout << "motion" << '\t' << x << '\t' << y << '\t' << '\n';
    if (mousePressed) {
        angleY += (x - lastX) * 0.5f;
        angleX += (y - lastY) * 0.5f;

        if (angleX > 90) angleX = 90;
        if (angleX < -90) angleX = -90;

        lastX = x;
        lastY = y;
        glutPostRedisplay();
    }
}

void init() {
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.6f, 0.8f, 1.0f, 1.0f);

}


int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("example_window");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);

    glutMainLoop();
    return 0;
}