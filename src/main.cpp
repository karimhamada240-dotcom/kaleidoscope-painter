#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <gl/gl.h>
#include <gl/glut.h>
#pragma warning(disable : 4996)   // so VS accepts sprintf and fopen
#define PI 3.14159265358979323846
#define MAX_POINTS 3000

// window: half width and half height (same idea as section 8)
double drawW = 400, drawH = 300;

// every point of the drawing is saved in these arrays
double pointX[MAX_POINTS], pointY[MAX_POINTS];
double pointR[MAX_POINTS], pointG[MAX_POINTS], pointB[MAX_POINTS];
double pointA[MAX_POINTS];      // opacity
double pointSize[MAX_POINTS];
int pointShape[MAX_POINTS];     // 0 square, 1 circle, 2 star
int pointStroke[MAX_POINTS];    // which stroke this point belongs to
int numPoints = 0;

int strokeCount = 0;   // strokes we see on screen
int maxStroke = 0;     // strokes we can get back with redo

// the pen
double penX = 100, penY = 50;
bool penDown = false;

// symmetry
int sectors = 8;
bool mirrorOn = true;

// brush
int colorIndex = 0;
int brushShape = 0;
double brushSize = 5;
double opacity = 0.8;
bool gradientOn = false;
double hue = 0;

// animation
double spin = 0;        // small shapes turn around themselves
double viewAngle = 0;   // the whole pattern turns
bool rotateOn = false;
bool autoDraw = false;
double autoT = 0;
bool paused = false;
bool showHelp = false;
bool saveRequest = false;

double palette[8][3] = {
    {1, 0, 0},       // 1 red
    {1, 0.5, 0},     // 2 orange
    {1, 1, 0},       // 3 yellow
    {0, 1, 0},       // 4 green
    {0, 1, 1},       // 5 cyan
    {0, 0.4, 1},     // 6 blue
    {1, 0, 1},       // 7 magenta
    {1, 1, 1}        // 8 white
};

void InitGraphics(int argc, char *argv[]);
void OnReshape(int width, int height);
void OnDisplay();
void OnTimer(int value);
void OnKeyPress(unsigned char key, int x, int y);
void OnSpecialKeyPress(int key, int x, int y);
void OnMouseClick(int button, int state, int x, int y);
void OnMouseDrag(int x, int y);

int main(int argc, char* argv[]) {
    InitGraphics(argc, argv);
    return 0;
}

void InitGraphics(int argc, char *argv[]) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(100, 100);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Kaleidoscope Painter");
    glutDisplayFunc(OnDisplay);
    glutReshapeFunc(OnReshape);
    glutKeyboardFunc(OnKeyPress);
    glutSpecialFunc(OnSpecialKeyPress);
    glutMouseFunc(OnMouseClick);
    glutMotionFunc(OnMouseDrag);
    // needed for opacity
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    OnTimer(0);
    glutMainLoop();
}

void OnReshape(int width, int height) {
    drawW = width / 2.0;
    drawH = height / 2.0;
    glViewport(0, 0, width, height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-drawW, drawW, -drawH, drawH);
    glMatrixMode(GL_MODELVIEW);
}

// h from 0 to 360, s and v from 0 to 1
void HsvToRgb(double h, double s, double v, double &r, double &g, double &b) {
    double c = v * s;
    double x = c * (1 - fabs(fmod(h / 60.0, 2) - 1));
    double m = v - c;

    if (h < 60)       { r = c; g = x; b = 0; }
    else if (h < 120) { r = x; g = c; b = 0; }
    else if (h < 180) { r = 0; g = c; b = x; }
    else if (h < 240) { r = 0; g = x; b = c; }
    else if (h < 300) { r = x; g = 0; b = c; }
    else              { r = c; g = 0; b = x; }

    r += m;
    g += m;
    b += m;
}

// color that the next point will take
void GetBrushColor(double &r, double &g, double &b) {
    if (gradientOn) {
        HsvToRgb(hue, 1, 1, r, g, b);
    } else {
        r = palette[colorIndex][0];
        g = palette[colorIndex][1];
        b = palette[colorIndex][2];
    }
}

void AddPoint(double x, double y) {
    if (paused || numPoints >= MAX_POINTS)
        return;

    // if the pattern is rotated, rotate the point back
    // so it appears exactly under the pen
    double a = -viewAngle * PI / 180;
    int i = numPoints;
    pointX[i] = x * cos(a) - y * sin(a);
    pointY[i] = x * sin(a) + y * cos(a);

    GetBrushColor(pointR[i], pointG[i], pointB[i]);
    pointA[i] = opacity;
    pointSize[i] = brushSize;
    pointShape[i] = brushShape;
    pointStroke[i] = strokeCount;
    numPoints++;

    if (gradientOn) {
        hue += 4;
        if (hue >= 360)
            hue -= 360;
    }
}

void StartStroke(double x, double y) {
    if (paused)
        return;
    // drawing after undo deletes the hidden strokes
    while (numPoints > 0 && pointStroke[numPoints - 1] > strokeCount)
        numPoints--;
    if (numPoints >= MAX_POINTS)
        return;

    strokeCount++;
    maxStroke = strokeCount;
    penDown = true;
    AddPoint(x, y);
}

void StopDrawing() {
    penDown = false;
    autoDraw = false;
}

void Undo() {
    StopDrawing();
    if (strokeCount > 0)
        strokeCount--;
}

void Redo() {
    StopDrawing();
    if (strokeCount < maxStroke)
        strokeCount++;
}

void ClearDrawing() {
    StopDrawing();
    numPoints = 0;
    strokeCount = 0;
    maxStroke = 0;
}

// back to the starting settings
void ResetAll() {
    ClearDrawing();
    penX = 100;
    penY = 50;
    sectors = 8;
    mirrorOn = true;
    colorIndex = 0;
    brushShape = 0;
    brushSize = 5;
    opacity = 0.8;
    gradientOn = false;
    rotateOn = false;
    viewAngle = 0;
    paused = false;
}

void drawCircle(double cx, double cy, double radius) {
    int steps = 16;
    double delta = 2 * PI / steps;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(cx, cy);
    double angle = 0;
    for (int i = 0; i <= steps; i++) {
        glVertex2d(cx + radius * cos(angle), cy + radius * sin(angle));
        angle += delta;
    }
    glEnd();
}

// 10 points around the center, one far and one near
void DrawStar(double radius) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2d(0, 0);
    for (int i = 0; i <= 10; i++) {
        double angle = i * PI / 5;
        double r = radius;
        if (i % 2 == 1)
            r = radius / 2;
        glVertex2d(r * cos(angle), r * sin(angle));
    }
    glEnd();
}

void DrawShape(int shape, double size) {
    if (shape == 0)
        glRectd(-size, -size, size, size);
    else if (shape == 1)
        drawCircle(0, 0, size);
    else
        DrawStar(size * 1.6);
}

// draws the original drawing once (without copies)
void DrawStrokes() {
    for (int i = 0; i < numPoints; i++) {
        if (pointStroke[i] > strokeCount)   // hidden by undo
            break;

        glColor4d(pointR[i], pointG[i], pointB[i], pointA[i]);

        // line from the previous point of the same stroke
        if (i > 0 && pointStroke[i] == pointStroke[i - 1]) {
            glBegin(GL_LINES);
            glVertex2d(pointX[i - 1], pointY[i - 1]);
            glVertex2d(pointX[i], pointY[i]);
            glEnd();
        }

        glPushMatrix();
        glTranslated(pointX[i], pointY[i], 0);
        glRotated(spin, 0, 0, 1);
        DrawShape(pointShape[i], pointSize[i]);
        glPopMatrix();
    }
}

// repeat the drawing around the center
void DrawKaleidoscope() {
    glLineWidth(2);
    for (int k = 0; k < sectors; k++) {
        glPushMatrix();
        glRotated(viewAngle + k * 360.0 / sectors, 0, 0, 1);
        DrawStrokes();
        if (mirrorOn) {
            glScaled(1, -1, 1);   // flip y = mirror
            DrawStrokes();
        }
        glPopMatrix();
    }
}

// + in the middle and a small circle for the pen
void DrawGuides() {
    glLineWidth(1);
    glColor3d(1, 1, 1);
    glBegin(GL_LINES);
    glVertex2d(-10, 0);
    glVertex2d(10, 0);
    glVertex2d(0, -10);
    glVertex2d(0, 10);
    glEnd();

    if (penDown)
        glColor3d(0, 1, 0);
    else
        glColor3d(0.6, 0.6, 0.6);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 16; i++) {
        double angle = i * 2 * PI / 16;
        glVertex2d(penX + 8 * cos(angle), penY + 8 * sin(angle));
    }
    glEnd();
}

void DrawString(double x, double y, const char *text) {
    glRasterPos2d(x, y);
    for (int i = 0; text[i] != '\0'; i++)
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13, text[i]);
}

// top line that shows the current settings
void DrawInfo() {
    const char *shapes[3] = {"Square", "Circle", "Star"};
    char text[200];

    sprintf(text, "Symmetry: %d  Mirror: %s  Color: %d%s  Brush: %s  Size: %d  Opacity: %d%%",
            sectors, mirrorOn ? "ON" : "OFF", colorIndex + 1,
            gradientOn ? " (gradient)" : "", shapes[brushShape],
            (int)brushSize, (int)(opacity * 100 + 0.5));
    glColor3d(1, 1, 1);
    DrawString(-drawW + 10, drawH - 20, text);

    sprintf(text, "H: help%s%s", paused ? "   PAUSED" : "",
            numPoints >= MAX_POINTS ? "   CANVAS FULL (press C)" : "");
    DrawString(-drawW + 10, drawH - 38, text);

    // small box with the current color
    double r, g, b;
    GetBrushColor(r, g, b);
    glColor3d(r, g, b);
    glRectd(drawW - 30, drawH - 30, drawW - 10, drawH - 10);
}

void DrawHelp() {
    const char *lines[] = {
        "Arrows : move the pen",
        "Mouse  : drag to draw",
        "Space  : pen on / off",
        "1 - 8  : color",
        "G      : gradient mode",
        "[  ]   : symmetry (4 - 16)",
        "M      : mirror",
        "B      : brush shape",
        "-  +   : brush size",
        ",  .   : opacity",
        "Z / Y  : undo / redo",
        "C      : clear",
        "T      : rotate pattern",
        "A      : auto draw",
        "P      : pause",
        "R      : reset",
        "S      : save image",
        "H      : hide help",
        "Esc    : exit"
    };
    int count = 19;
    double left = -drawW + 10;
    double top = drawH - 55;

    glColor4d(0.2, 0.2, 0.2, 0.85);
    glRectd(left, top, left + 250, top - count * 16 - 10);

    glColor3d(1, 1, 1);
    for (int i = 0; i < count; i++)
        DrawString(left + 10, top - 18 - i * 16, lines[i]);
}

// save the window as a BMP file
void SaveImage() {
    int width = (int)(drawW * 2);
    int height = (int)(drawH * 2);
    int rowSize = (width * 3 + 3) / 4 * 4;   // BMP rows are multiple of 4 bytes
    int dataSize = rowSize * height;

    unsigned char* pixels = (unsigned char*)malloc(dataSize);
    if (pixels == NULL)
        return;   // not enough memory, so we don't save

    // BMP stores colors as blue, green, red
    glReadPixels(0, 0, width, height, GL_BGR_EXT, GL_UNSIGNED_BYTE, pixels);

    BITMAPFILEHEADER fileHeader = { 0 };
    BITMAPINFOHEADER infoHeader = { 0 };
    fileHeader.bfType = 0x4D42;   // "BM"
    fileHeader.bfOffBits = sizeof(fileHeader) + sizeof(infoHeader);
    fileHeader.bfSize = fileHeader.bfOffBits + dataSize;
    infoHeader.biSize = sizeof(infoHeader);
    infoHeader.biWidth = width;
    infoHeader.biHeight = height;
    infoHeader.biPlanes = 1;
    infoHeader.biBitCount = 24;

    FILE* file = fopen("kaleidoscope.bmp", "wb");
    if (file != NULL) {
        fwrite(&fileHeader, sizeof(fileHeader), 1, file);
        fwrite(&infoHeader, sizeof(infoHeader), 1, file);
        fwrite(pixels, 1, dataSize, file);
        fclose(file);
        glutSetWindowTitle("Kaleidoscope Painter - saved kaleidoscope.bmp");
    }
    free(pixels);
}

void OnDisplay() {
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    DrawKaleidoscope();

    // save before drawing the text, so the image has the pattern only
    if (saveRequest) {
        SaveImage();
        saveRequest = false;
    }

    DrawGuides();
    DrawInfo();
    if (showHelp)
        DrawHelp();
    glutSwapBuffers();
}

// runs about 33 times every second
void OnTimer(int value) {
    if (!paused) {
        spin += 3;
        if (rotateOn)
            viewAngle += 0.5;

        if (autoDraw) {
            // circle whose radius grows and shrinks
            autoT += 0.08;
            double radius = 130 + 100 * sin(autoT * 0.35);
            penX = radius * cos(autoT);
            penY = radius * sin(autoT);
            AddPoint(penX, penY);
        }
    }
    glutPostRedisplay();
    glutTimerFunc(30, OnTimer, 0);
}

void OnKeyPress(unsigned char key, int x, int y) {
    if (key == 27)
        exit(0);

    // keys 1 to 8 choose a color
    if (key >= '1' && key <= '8') {
        colorIndex = key - '1';
        gradientOn = false;
    }

    switch (key) {
    case ' ':
        if (penDown)
            StopDrawing();
        else
            StartStroke(penX, penY);
        break;
    case '[': if (sectors > 4)  sectors--; break;
    case ']': if (sectors < 16) sectors++; break;
    case 'm': case 'M': mirrorOn = !mirrorOn; break;
    case 'g': case 'G': gradientOn = !gradientOn; break;
    case 'b': case 'B': brushShape = (brushShape + 1) % 3; break;
    case '-':           if (brushSize > 1)  brushSize--; break;
    case '+': case '=': if (brushSize < 15) brushSize++; break;
    case ',': if (opacity > 0.15) opacity -= 0.1; break;
    case '.': if (opacity < 0.95) opacity += 0.1; break;
    case 'z': case 'Z': Undo(); break;
    case 'y': case 'Y': Redo(); break;
    case 'c': case 'C': ClearDrawing(); break;
    case 't': case 'T': rotateOn = !rotateOn; break;
    case 'a': case 'A':
        if (autoDraw) {
            StopDrawing();
        } else {
            autoT = 0;
            penX = 130;
            penY = 0;
            StartStroke(penX, penY);
            autoDraw = penDown;
        }
        break;
    case 'p': case 'P': paused = !paused; break;
    case 'r': case 'R': ResetAll(); break;
    case 's': case 'S': saveRequest = true; break;
    case 'h': case 'H': showHelp = !showHelp; break;
    }
    glutPostRedisplay();
}

void OnSpecialKeyPress(int key, int x, int y) {
    if (paused)
        return;
    if (autoDraw)
        StopDrawing();

    switch (key) {
    case GLUT_KEY_LEFT:  if (penX > -drawW) penX -= 6; break;
    case GLUT_KEY_RIGHT: if (penX < drawW)  penX += 6; break;
    case GLUT_KEY_UP:    if (penY < drawH)  penY += 6; break;
    case GLUT_KEY_DOWN:  if (penY > -drawH) penY -= 6; break;
    default: return;
    }

    if (penDown)
        AddPoint(penX, penY);
    glutPostRedisplay();
}

void OnMouseClick(int button, int state, int x, int y) {
    if (button != GLUT_LEFT_BUTTON)
        return;

    if (state == GLUT_DOWN) {
        autoDraw = false;
        // window pixels to world (center is 0,0 and y goes up)
        penX = x - drawW;
        penY = drawH - y;
        StartStroke(penX, penY);
    } else {
        StopDrawing();
    }
}

void OnMouseDrag(int x, int y) {
    // penDown is false if the drag didn't start with the left button
    if (!penDown)
        return;
    penX = x - drawW;
    penY = drawH - y;
    AddPoint(penX, penY);
    glutPostRedisplay();
}
