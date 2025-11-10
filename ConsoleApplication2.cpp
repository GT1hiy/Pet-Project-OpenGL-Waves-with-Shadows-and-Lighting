#include <Windows.h>
#include <GL/freeglut.h>
#include <GL/glu.h>
#include <cmath>
#include <vector>
#include <iostream>

// Настройки окна
const int WINDOW_WIDTH = 1200;
const int WINDOW_HEIGHT = 800;

// Параметры волн
struct Wave {
    float amplitude;    // Амплитуда
    float frequency;    // Частота
    float speed;        // Скорость
    float phase;        // Фаза
    float directionX;   // Направление X
    float directionY;   // Направление Y
};

std::vector<Wave> waves;
float waveTime = 0.0f;

// Параметры освещения
GLfloat lightPosition[] = { 5.0f, 10.0f, 5.0f, 1.0f };
GLfloat lightAmbient[] = { 0.2f, 0.2f, 0.3f, 1.0f };
GLfloat lightDiffuse[] = { 0.8f, 0.8f, 1.0f, 1.0f };
GLfloat lightSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

// Инициализация волн
void initializeWaves() {
    waves = {
        {0.3f, 0.5f, 1.0f, 0.0f, 1.0f, 0.0f},
        {0.2f, 1.2f, 1.5f, 1.57f, 0.7f, 0.7f},
        {0.15f, 2.0f, 2.0f, 3.14f, 0.3f, 0.9f},
        {0.1f, 3.0f, 2.5f, 0.78f, 0.9f, 0.2f}
    };
}

// Вычисление высоты волны в точке (x, z)
float getWaveHeight(float x, float z) {
    float height = 0.0f;

    for (const auto& wave : waves) {
        float dotProduct = x * wave.directionX + z * wave.directionY;
        height += wave.amplitude * sin(dotProduct * wave.frequency + waveTime * wave.speed + wave.phase);
    }

    return height;
}

// Вычисление нормали в точке (x, z)
void calculateNormal(float x, float z, float* normal) {
    float delta = 0.1f;

    // Вычисляем производные для нахождения нормали
    float h1 = getWaveHeight(x - delta, z);
    float h2 = getWaveHeight(x + delta, z);
    float h3 = getWaveHeight(x, z - delta);
    float h4 = getWaveHeight(x, z + delta);

    normal[0] = h1 - h2;  // X компонент
    normal[1] = 2.0f * delta; // Y компонент
    normal[2] = h3 - h4;  // Z компонент

    // Нормализуем вектор
    float length = sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
    if (length > 0) {
        normal[0] /= length;
        normal[1] /= length;
        normal[2] /= length;
    }
}

// Настройка освещения
void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE);

    GLfloat materialSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat materialShininess[] = { 50.0f };
    glMaterialfv(GL_FRONT, GL_SPECULAR, materialSpecular);
    glMaterialfv(GL_FRONT, GL_SHININESS, materialShininess);
}

// Инициализация OpenGL
void initialize() {
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    setupLighting();
    initializeWaves();

    glClearColor(0.1f, 0.1f, 0.2f, 1.0f); // Темно-синий фон
}

// Отрисовка поверхности воды
void drawWaterSurface() {
    const int GRID_SIZE = 50; // Уменьшено для производительности
    const float SCALE = 0.3f;

    glBegin(GL_QUADS);

    for (int i = 0; i < GRID_SIZE - 1; ++i) {
        for (int j = 0; j < GRID_SIZE - 1; ++j) {
            float x1 = (i - GRID_SIZE / 2) * SCALE;
            float z1 = (j - GRID_SIZE / 2) * SCALE;
            float x2 = (i + 1 - GRID_SIZE / 2) * SCALE;
            float z2 = (j + 1 - GRID_SIZE / 2) * SCALE;

            // Вершины квада
            float vertices[4][3] = {
                {x1, getWaveHeight(x1, z1), z1},
                {x2, getWaveHeight(x2, z1), z1},
                {x2, getWaveHeight(x2, z2), z2},
                {x1, getWaveHeight(x1, z2), z2}
            };

            // Вычисляем нормаль для каждого квада
            float normal[3];
            calculateNormal((x1 + x2) * 0.5f, (z1 + z2) * 0.5f, normal);
            glNormal3fv(normal);

            // Цвет в зависимости от высоты
            float height = vertices[0][1];
            float blue = 0.3f + height * 0.3f;
            float green = 0.2f + height * 0.2f;
            glColor4f(0.1f, green, blue, 0.8f);

            // Рисуем квад
            for (int k = 0; k < 4; ++k) {
                glVertex3fv(vertices[k]);
            }
        }
    }

    glEnd();
}

// Отрисовка дна (для теней)
void drawSeaBottom() {
    glColor3f(0.0f, 0.1f, 0.2f);
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glVertex3f(-10.0f, -2.0f, -10.0f);
    glVertex3f(10.0f, -2.0f, -10.0f);
    glVertex3f(10.0f, -2.0f, 10.0f);
    glVertex3f(-10.0f, -2.0f, 10.0f);
    glEnd();
}

// Функция отрисовки
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Позиция камеры
    gluLookAt(8.0f, 6.0f, 8.0f,  // позиция камеры
        0.0f, 0.0f, 0.0f,  // точка наблюдения
        0.0f, 1.0f, 0.0f); // вектор "вверх"

    // Обновляем позицию источника света
    lightPosition[0] = 5.0f * cos(waveTime * 0.3f);
    lightPosition[2] = 5.0f * sin(waveTime * 0.3f);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

    // Включаем смешивание для прозрачности
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Рисуем сцену
    drawSeaBottom();
    drawWaterSurface();

    glDisable(GL_BLEND);

    glutSwapBuffers();
}

// Функция обновления анимации
void update(int value) {
    waveTime += 0.05f;

    glutPostRedisplay();
    glutTimerFunc(16, update, 0); // ~60 FPS
}

// Обработка изменения размера окна
void reshape(int width, int height) {
    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)width / height, 0.1f, 100.0f);

    glMatrixMode(GL_MODELVIEW);
}

// Обработка клавиш
void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case 27: // ESC
        exit(0);
        break;
    case ' ':
        // Сброс времени
        waveTime = 0.0f;
        break;
    }
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("OpenGL Waves with Shadows and Lighting");

    initialize();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutTimerFunc(0, update, 0);

    std::cout << "Controls:\n";
    std::cout << "ESC - Exit\n";
    std::cout << "SPACE - Reset animation\n";

    glutMainLoop();

    return 0;
}