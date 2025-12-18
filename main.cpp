#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <ctime>
#include <cstdio>

struct Vehicle {
    float x, y;
    float angle;      // movement direction in degrees
    float speed;      // relative speed
    float wheelAngle; // for visual wheel rotation
    int type;         // 0 = Car, 1 = Bus, 2 = Rickshaw
};

std::vector<Vehicle> vehicles;

bool animRunning = true;

// traffic light timer (seconds in current cycle)
float lightTimer = 0.0f;
// used only for display text
bool lightGreen = false;

float speedMul = 1.0f;
clock_t lastTime;

// ----------------- Basic Algorithms -----------------
void drawDDA(float x1, float y1, float x2, float y2) {
    float dx = x2 - x1, dy = y2 - y1;
    int steps = (int)std::max(std::fabs(dx), std::fabs(dy));
    if (steps <= 0) return;
    float xInc = dx / steps, yInc = dy / steps;
    float x = x1, y = y1;
    glBegin(GL_POINTS);
    for (int i = 0; i <= steps; ++i) {
        glVertex2f(x, y);
        x += xInc;
        y += yInc;
    }
    glEnd();
}

void drawBresenham(int x1, int y1, int x2, int y2) {
    int dx = std::abs(x2 - x1), dy = std::abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    glBegin(GL_POINTS);
    int x = x1, y = y1;
    while (true) {
        glVertex2i(x, y);
        if (x == x2 && y == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x += sx; }
        if (e2 < dx) { err += dx; y += sy; }
    }
    glEnd();
}

void drawCircleMidpoint(int xc, int yc, int r) {
    int x = 0, y = r;
    int d = 3 - 2 * r;

    auto plot = [&](int px, int py) {
        glVertex2i(xc + px, yc + py);
    };

    glBegin(GL_POINTS);
    plot(x, y);  plot(x, -y);  plot(-x, y);  plot(-x, -y);
    plot(y, x);  plot(-y, x);  plot(y, -x);  plot(-y, -x);

    while (y >= x) {
        x++;
        if (d > 0) {
            y--;
            d += 4 * (x - y) + 10;
        } else {
            d += 4 * x + 6;
        }
        plot(x, y);  plot(x, -y);  plot(-x, y);  plot(-x, -y);
        plot(y, x);  plot(-y, x);  plot(y, -x);  plot(-y, -x);
    }
    glEnd();
}

// ----------------- Scene Drawing -----------------
void drawBackground() {
    // Grass
    glColor3f(0.10f, 0.50f, 0.20f);
    glBegin(GL_QUADS);
    glVertex2f(-500, -500); glVertex2f(500, -500);
    glVertex2f(500, 500);   glVertex2f(-500, 500);
    glEnd();

    // Sky strip at top
    glColor3f(0.45f, 0.70f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(-500, 500); glVertex2f(500, 500);
    glVertex2f(500, 260);  glVertex2f(-500, 260);
    glEnd();

    // Buildings
    for (int i = 0; i < 5; ++i) {
        float x = -350 + i * 150;
        glColor3f(0.75f, 0.75f, 0.80f);
        glBegin(GL_QUADS);
        glVertex2f(x - 40, 260);
        glVertex2f(x + 40, 260);
        glVertex2f(x + 40, 340);
        glVertex2f(x - 40, 340);
        glEnd();

        // Windows made with DDA
        glColor3f(1.0f, 0.95f, 0.2f);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                float wx1 = x - 30 + c * 20;
                float wy1 = 270 + r * 20;
                float wx2 = wx1 + 12;
                float wy2 = wy1 + 12;
                drawDDA(wx1, wy1, wx2, wy1);
                drawDDA(wx2, wy1, wx2, wy2);
                drawDDA(wx2, wy2, wx1, wy2);
                drawDDA(wx1, wy2, wx1, wy1);
            }
        }
    }

    // Simple trees at four corners
    float treePos[4][2] = { {-420,-420},{420,-420},{-420,420},{420,420} };
    for (int i = 0; i < 4; ++i) {
        float tx = treePos[i][0], ty = treePos[i][1];
        glColor3f(0.40f,0.25f,0.10f);
        glBegin(GL_QUADS);
        glVertex2f(tx-5, ty); glVertex2f(tx+5, ty);
        glVertex2f(tx+5, ty+30); glVertex2f(tx-5, ty+30);
        glEnd();
        glColor3f(0.10f,0.60f,0.10f);
        glBegin(GL_TRIANGLES);
        glVertex2f(tx-25, ty+30); glVertex2f(tx+25, ty+30); glVertex2f(tx, ty+70);
        glEnd();
    }
}

void drawRoads() {
    // Main cross roads
    glColor3f(0.15f, 0.15f, 0.16f);
    glBegin(GL_QUADS);
    glVertex2f(-450, -45); glVertex2f(450, -45);
    glVertex2f(450, 45);   glVertex2f(-450, 45);
    glVertex2f(-45, -450); glVertex2f(45, -450);
    glVertex2f(45, 450);   glVertex2f(-45, 450);
    glEnd();

    // Dashed lane markings (horizontal) – DDA
    glColor3f(0.90f, 0.90f, 0.90f);
    glPointSize(2.5f);
    for (int lane = -1; lane <= 1; lane += 2) {
        float y = lane * 20.0f;
        for (float x = -430; x < 430; x += 60) {
            drawDDA(x, y, x + 30, y);
        }
    }

    // Dashed lane markings (vertical) – Bresenham
    for (int lane = -1; lane <= 1; lane += 2) {
        int x = lane * 20;
        for (int y = -430; y < 430; y += 60) {
            drawBresenham(x, y, x, y + 30);
        }
    }
}

// state used only inside drawTrafficLights
void drawSingleTrafficLight(float cx, float cy,
                            bool redOn, bool yellowOn, bool greenOn) {
    // Pole
    glColor3f(0.05f,0.05f,0.05f);
    glBegin(GL_QUADS);
    glVertex2f(cx-3, cy-60); glVertex2f(cx+3, cy-60);
    glVertex2f(cx+3, cy+25); glVertex2f(cx-3, cy+25);
    glEnd();

    // Box
    glColor3f(0.22f,0.22f,0.25f);
    glBegin(GL_QUADS);
    glVertex2f(cx-15, cy+25); glVertex2f(cx+15, cy+25);
    glVertex2f(cx+15, cy+75); glVertex2f(cx-15, cy+75);
    glEnd();

    glPointSize(7);

    // Red (top)
    glColor3f(redOn ? 1.0f : 0.3f, 0.0f, 0.0f);
    drawCircleMidpoint((int)cx, (int)(cy+68), 6);

    // Yellow (middle)
    glColor3f(yellowOn ? 1.0f : 0.4f, yellowOn ? 0.8f : 0.4f, 0.0f);
    drawCircleMidpoint((int)cx, (int)(cy+52), 6);

    // Green (bottom)
    glColor3f(0.0f, greenOn ? 1.0f : 0.3f, 0.0f);
    drawCircleMidpoint((int)cx, (int)(cy+36), 6);

    glPointSize(1);
}

void drawTrafficLights() {
    // Determine phases based on lightTimer
    float t = lightTimer;
    bool mainRed, mainGreen, mainYellow;
    bool crossRed, crossGreen, crossYellow;

    // Simple 3-phase cycle:
    // 0–4s: main RED, cross GREEN
    // 4–7.5s: main GREEN, cross RED
    // 7.5–9s: both YELLOW (transition)
    if (t < 4.0f) {
        mainRed = true;  mainGreen = false; mainYellow = false;
        crossRed = false; crossGreen = true; crossYellow = false;
    } else if (t < 7.5f) {
        mainRed = false; mainGreen = true;  mainYellow = false;
        crossRed = true;  crossGreen = false; crossYellow = false;
    } else {
        mainRed = false; mainGreen = false; mainYellow = true;
        crossRed = false; crossGreen = false; crossYellow = true;
    }

    // Horizontal (main) lights at bottom-right & top-left
    drawSingleTrafficLight( 80, -80, mainRed,  mainYellow,  mainGreen);
    drawSingleTrafficLight(-80,  80, mainRed,  mainYellow,  mainGreen);

    // Vertical (cross) lights at bottom-left & top-right
    drawSingleTrafficLight(-80, -80, crossRed, crossYellow, crossGreen);
    drawSingleTrafficLight( 80,  80, crossRed, crossYellow, crossGreen);
}

void drawVehicleShape(int type, float wheelAngle) {
    if (type == 0) { // Car
        glColor3f(0.9f,0.20f,0.20f);
        glBegin(GL_QUADS);
        glVertex2f(-18,-6); glVertex2f(18,-6);
        glVertex2f(18, 6);  glVertex2f(-18, 6);
        glEnd();
        glColor3f(0.05f,0.05f,0.05f);
        glPushMatrix(); glTranslatef(-12,-8,0); glRotatef(wheelAngle*50,0,0,1);
        drawCircleMidpoint(0,0,3); glPopMatrix();
        glPushMatrix(); glTranslatef(12,-8,0);  glRotatef(wheelAngle*50,0,0,1);
        drawCircleMidpoint(0,0,3); glPopMatrix();
    }
    else if (type == 1) { // Bus
        glColor3f(0.25f,0.40f,1.0f);
        glBegin(GL_QUADS);
        glVertex2f(-28,-8); glVertex2f(28,-8);
        glVertex2f(28, 8);  glVertex2f(-28, 8);
        glEnd();
        glColor3f(0.05f,0.05f,0.05f);
        glPushMatrix(); glTranslatef(-18,-10,0); glRotatef(wheelAngle*40,0,0,1);
        drawCircleMidpoint(0,0,4); glPopMatrix();
        glPushMatrix(); glTranslatef(18,-10,0);  glRotatef(wheelAngle*40,0,0,1);
        drawCircleMidpoint(0,0,4); glPopMatrix();
    }
    else { // Rickshaw
        glColor3f(0.15f,0.85f,0.25f);
        glBegin(GL_QUADS);
        glVertex2f(-15,-8); glVertex2f(15,-8);
        glVertex2f(15, 8);  glVertex2f(-15, 8);
        glEnd();
        glColor3f(0.05f,0.05f,0.05f);
        glPushMatrix(); glTranslatef(-10,-10,0); glRotatef(wheelAngle*60,0,0,1);
        drawCircleMidpoint(0,0,3); glPopMatrix();
        glPushMatrix(); glTranslatef(10,-10,0);  glRotatef(wheelAngle*60,0,0,1);
        drawCircleMidpoint(0,0,3); glPopMatrix();
    }
}

void drawVehicles() {
    for (const auto& v : vehicles) {
        glPushMatrix();
        glTranslatef(v.x, v.y, 0);
        glRotatef(v.angle, 0, 0, 1);
        drawVehicleShape(v.type, v.wheelAngle);
        glPopMatrix();
    }
}

// ----------------- HUD Panels -----------------
void drawHUD() {
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 1200, 0, 1000);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // Left top panel (title & status)
    glColor3f(0.05f,0.05f,0.08f);
    glBegin(GL_QUADS);
    glVertex2f(40, 760); glVertex2f(420, 760);
    glVertex2f(420, 960); glVertex2f(40, 960);
    glEnd();

    glColor3f(1,1,1);
    void* fontBig = GLUT_BITMAP_HELVETICA_18;
    void* fontSmall = GLUT_BITMAP_HELVETICA_12;

    glRasterPos2f(60, 930);
    const char* t1 = "Dhaka Traffic Simulation";
    for (int i=0; t1[i]; ++i) glutBitmapCharacter(fontBig, t1[i]);

    glRasterPos2f(60, 905);
    const char* t2 = "Computer Graphics Algorithms Demo";
    for (int i=0; t2[i]; ++i) glutBitmapCharacter(fontSmall, t2[i]);

    // Determine light state text
    bool isRed    = (lightTimer < 4.0f);
    bool isGreen  = (lightTimer >= 4.0f && lightTimer < 7.5f);
    bool isYellow = (lightTimer >= 7.5f && lightTimer < 9.0f);

    char line[80];
    glRasterPos2f(60, 875);
    sprintf(line, "Status: %s", animRunning ? "Running" : "Paused");
    for (int i=0; line[i]; ++i) glutBitmapCharacter(fontSmall, line[i]);

    glRasterPos2f(60, 855);
    sprintf(line, "Traffic Light: %s",
            isRed ? "RED" : (isGreen ? "GREEN" : "YELLOW"));
    for (int i=0; line[i]; ++i) glutBitmapCharacter(fontSmall, line[i]);

    glRasterPos2f(60, 835);
    sprintf(line, "Speed: %.1fx", speedMul);
    for (int i=0; line[i]; ++i) glutBitmapCharacter(fontSmall, line[i]);

    // Right top panel (algorithms list)
    glColor3f(0.05f,0.05f,0.08f);
    glBegin(GL_QUADS);
    glVertex2f(780, 760); glVertex2f(1160, 760);
    glVertex2f(1160, 960); glVertex2f(780, 960);
    glEnd();

    glColor3f(1,1,1);
    glRasterPos2f(800, 930);
    const char* algTitle = "Algorithms Used";
    for (int i=0; algTitle[i]; ++i) glutBitmapCharacter(fontBig, algTitle[i]);

    glRasterPos2f(815, 900);
    const char* a1 = "DDA: Horizontal Lane Markings";
    for (int i=0; a1[i]; ++i) glutBitmapCharacter(fontSmall, a1[i]);
    glRasterPos2f(815, 880);
    const char* a2 = "Bresenham: Vertical Road Lines";
    for (int i=0; a2[i]; ++i) glutBitmapCharacter(fontSmall, a2[i]);
    glRasterPos2f(815, 860);
    const char* a3 = "Midpoint Circle: Wheels & Lights";
    for (int i=0; a3[i]; ++i) glutBitmapCharacter(fontSmall, a3[i]);

    // Bottom-left controls panel
    glColor3f(0.05f,0.05f,0.08f);
    glBegin(GL_QUADS);
    glVertex2f(40, 40); glVertex2f(420, 40);
    glVertex2f(420, 230); glVertex2f(40, 230);
    glEnd();

    glColor3f(1,1,1);
    glRasterPos2f(60, 205);
    const char* cTitle = "Controls";
    for (int i=0; cTitle[i]; ++i) glutBitmapCharacter(fontBig, cTitle[i]);

    glRasterPos2f(70, 180);
    const char* c1 = "S - Start / Stop";
    for (int i=0; c1[i]; ++i) glutBitmapCharacter(fontSmall, c1[i]);
    glRasterPos2f(70, 160);
    const char* c2 = "R - Reset";
    for (int i=0; c2[i]; ++i) glutBitmapCharacter(fontSmall, c2[i]);
    glRasterPos2f(70, 140);
    const char* c3 = "+ / - - Speed Up / Down";
    for (int i=0; c3[i]; ++i) glutBitmapCharacter(fontSmall, c3[i]);
    glRasterPos2f(70, 120);
    const char* c4 = "ESC - Exit";
    for (int i=0; c4[i]; ++i) glutBitmapCharacter(fontSmall, c4[i]);

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}

// ----------------- Animation -----------------
void updateAnimation() {
    if (!animRunning) return;

    clock_t now = clock();
    float dt = (now - lastTime) / 1000.0f;
    lastTime = now;
    if (dt > 0.1f) dt = 0.1f;

    // Light timer cycle: 0–4 RED, 4–7.5 GREEN, 7.5–9 YELLOW
    lightTimer += dt * speedMul;
    if (lightTimer >= 9.0f) lightTimer = 0.0f;

    bool isRed    = (lightTimer < 4.0f);
    bool isGreen  = (lightTimer >= 4.0f && lightTimer < 7.5f);
    bool isYellow = (lightTimer >= 7.5f && lightTimer < 9.0f);
    lightGreen = isGreen;

    const float BASE_SPEED = 80.0f;
    const float MIN_GAP = 60.0f;

    for (size_t i = 0; i < vehicles.size(); ++i) {
        Vehicle &v = vehicles[i];

        bool canMove = true;

        // Stop near intersection when RED or YELLOW
        if (isRed || isYellow) {
            if (v.angle == 0.0f && v.x > -120 && v.x < -40 && std::fabs(v.y) < 25)
                canMove = false;
            if (v.angle == 90.0f && v.y > -120 && v.y < -40 && std::fabs(v.x) < 25)
                canMove = false;
        }

        // Simple spacing to avoid overlap (same lane, same direction)
        for (size_t j = 0; j < vehicles.size(); ++j) {
            if (i == j) continue;
            Vehicle &front = vehicles[j];

            if (std::fabs(front.angle - v.angle) < 1.0f) {
                if (v.angle == 0.0f && std::fabs(front.y - v.y) < 5.0f) {
                    float gap = front.x - v.x;
                    if (gap > 0 && gap < MIN_GAP) canMove = false;
                }
                if (v.angle == 90.0f && std::fabs(front.x - v.x) < 5.0f) {
                    float gap = front.y - v.y;
                    if (gap > 0 && gap < MIN_GAP) canMove = false;
                }
            }
        }

        if (canMove) {
            v.x += std::cos(v.angle * 3.14159f / 180.0f) * v.speed * BASE_SPEED * dt * speedMul;
            v.y += std::sin(v.angle * 3.14159f / 180.0f) * v.speed * BASE_SPEED * dt * speedMul;
            v.wheelAngle += v.speed * dt;
        }

        // Wrap around screen
        if (v.x > 520)  v.x = -520;
        if (v.x < -520) v.x = 520;
        if (v.y > 520)  v.y = -520;
        if (v.y < -520) v.y = 520;
    }

    glutPostRedisplay();
}

// ----------------- Display -----------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-500, 500, -500, 500);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    drawBackground();
    drawRoads();
    drawTrafficLights();
    drawVehicles();
    drawHUD();

    glutSwapBuffers();
}

// ----------------- Input -----------------
void keyboard(unsigned char key, int, int) {
    switch (key) {
        case 's':
        case 'S':
            animRunning = !animRunning;
            break;
        case 'r':
        case 'R':
            vehicles.clear();
            vehicles.push_back({-450,  10,   0, 1.2f, 0, 1});
            vehicles.push_back({-410, -10,   0, 1.0f, 0, 0});
            vehicles.push_back({  10,-450,  90, 1.1f, 0, 2});
            vehicles.push_back({ -10, 450, -90, 1.3f, 0, 0});
            lightTimer = 0.0f;
            lightGreen = false;
            break;
        case '+':
        case '=':
            speedMul += 0.3f;
            break;
        case '-':
            if (speedMul > 0.4f) speedMul -= 0.3f;
            break;
        case 27: // ESC
            std::exit(0);
            break;
    }
    glutPostRedisplay();
}

// ----------------- Init & Main -----------------
void init() {
    glClearColor(0.15f,0.35f,0.65f,1.0f); // background (unused, roads/grass overdraw)
    glPointSize(2.0f);

    vehicles.clear();
    vehicles.push_back({-450,  10,   0, 1.2f, 0, 1}); // bus
    vehicles.push_back({-410, -10,   0, 1.0f, 0, 0}); // car
    vehicles.push_back({  10,-450,  90, 1.1f, 0, 2}); // rickshaw
    vehicles.push_back({ -10, 450, -90, 1.3f, 0, 0}); // car

    lightTimer = 0.0f;
    lightGreen = false;
    lastTime = clock();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(1200, 1000);
    glutCreateWindow("Dhaka Traffic Simulation - CG Algorithms");

    init();
    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(updateAnimation);

    glutMainLoop();
    return 0;
}
