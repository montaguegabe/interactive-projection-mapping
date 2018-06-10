
#pragma mark - Includes

#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <array>
#include <vector>
#include <iostream>

#include <opencv2/opencv.hpp>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/ext.hpp>
#include <OpenNI.h>

#include <common/Shader.hpp>
#include <common/Texture.hpp>

#include "util.h"
#include "Quad.hpp"
#include "Sensor.hpp"

using namespace glm;


#pragma mark - Globals

GLFWwindow* window;
cv::Size2i g_windowSize(800, 600);
bool g_pause = false;
cv::Point2d g_mouse;
cv::Point2d g_anchor; // anchor point of drag
bool g_dragging = false;
double g_dragSpeed = 0.05;

// Point selection globals
bool g_pointSelection = false;
int g_whichPointSelection = 0;
std::vector<cv::Point2f> g_calibPoints = {cv::Point2f(), cv::Point2f(), cv::Point2f(), cv::Point2f()};
bool g_calibPointSet[4] = {false, false, false, false};

// The MVP transformation
glm::mat4 g_homography;
glm::mat4 g_homographySave;

const std::string QUAD_CORNERS_FNAME = "quad.corners";
const std::string HOMOGRAPHY_FNAME = "homography.matrix";

// The main drawing quad
Quad g_quad;
cv::Mat g_depthMat;
cv::Mat g_depthMatBG;
bool g_saveNextAsBG = true;

#pragma mark - Homography

// Sets the projection matrix based on calibration points
void updateHomography() {
    const std::vector<cv::Point2f> basePoints = {
        cv::Point2f(-1.0f, 1.0f),
        cv::Point2f( 1.0f, 1.0f),
        cv::Point2f(-1.0f, -1.0f),
        cv::Point2f( 1.0f, -1.0f)
    };
    
    // Compute CV 2D homography projection
    const cv::Mat cvHomography2dD = cv::getPerspectiveTransform(g_calibPoints, basePoints);
    
    cv::Mat cvHomography2dF(cv::Size(3, 3), CV_32FC1);
    cvHomography2dD.convertTo(cvHomography2dF, CV_32FC1, 1.0, 0.0);
    
    // 2D to 3D
    cv::Mat cvHomography3dF(cv::Size(4, 4), CV_32FC1);
    proj3dTo4d(cvHomography2dF, cvHomography3dF);
    
    // Convert to GLM matrix
    fromCV2GLM(cvHomography3dF, &g_homography);
}

void saveHomography(std::string fname) {
    
    const float *src = (const float*)glm::value_ptr(g_homography);
    std::ofstream ofile;
    ofile.open(fname, std::ios::trunc);
    ofile << src[0] << " " << src[1] << " " << src[2] << " " << src[3] << std::endl;
    ofile << src[4] << " " << src[5] << " " << src[6] << " " << src[7] << std::endl;
    ofile << src[8] << " " << src[9] << " " << src[10] << " " << src[11] << std::endl;
    ofile << src[12] << " " << src[13] << " " << src[14] << " " << src[15] << std::endl;
    ofile.close();
}

void loadHomography(std::string fname) {
    
    std::fstream ifile(fname, std::ios_base::in);
    
    float *dst = (float*)glm::value_ptr(g_homography);
    
    ifile >> dst[0] >> dst[1] >> dst[2] >> dst[3]
    >> dst[4] >> dst[5] >> dst[6] >> dst[7]
    >> dst[8] >> dst[9] >> dst[10] >> dst[11]
    >> dst[12] >> dst[13] >> dst[14] >> dst[15];
    
    ifile.close();
}

#pragma mark - Callbacks

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    
    // Zooming
    const float zoomAmount = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) ? 0.005f : 0.08f;
    
    if (key == GLFW_KEY_EQUAL && action == GLFW_PRESS) {
        g_quad.zoomCorners(zoomAmount);
    } else if (key == GLFW_KEY_MINUS && action == GLFW_PRESS) {
        g_quad.zoomCorners(-zoomAmount);
    
    // Space bar to pause/unpause
    } else if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        g_pause = !g_pause;
        
    // B: background save
    } else if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        g_saveNextAsBG = true;
        
    // S: save quad
    } else if (key == GLFW_KEY_S && action == GLFW_PRESS) {
        printf("Saved corners to file.");
        g_quad.saveCorners(QUAD_CORNERS_FNAME);
        
    // 1-4: Set calib points
    } else if (action == GLFW_PRESS && (key == GLFW_KEY_1 || key == GLFW_KEY_2 || key == GLFW_KEY_3 || key == GLFW_KEY_4)) {
        g_whichPointSelection = key - GLFW_KEY_1;
        printf("Setting point %i..\n", g_whichPointSelection + 1);
        g_pointSelection = true;
        g_quad.setCornerMode(false);
        g_homographySave = g_homography;
        g_homography = glm::mat4();
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        g_dragging = false;
        
        if (g_pointSelection) {
            
            const double scalX = (g_mouse.x / g_windowSize.width);
            const double scalY = (g_mouse.y / g_windowSize.height);
            const float normX = scalX * 2.0 - 1.0;
            const float normY = -scalY * 2.0 + 1.0;
            
            g_calibPoints[g_whichPointSelection].x = normX;
            g_calibPoints[g_whichPointSelection].y = normY;
            g_calibPointSet[g_whichPointSelection] = true;
            printf("Set point %i at (%f, %f)\n", g_whichPointSelection, normX, normY);
            
            // Disable point selection mode
            g_pointSelection = false;
            g_quad.setCornerMode(true);
            g_homography = g_homographySave;
            
            // Calculate homography if we have enough points
            if (g_calibPointSet[0] && g_calibPointSet[1] && g_calibPointSet[2] && g_calibPointSet[3]) {
                
                updateHomography();
            }
        }
        
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && g_pointSelection == false) {
        g_anchor.x = g_mouse.x;
        g_anchor.y = g_mouse.y;
        g_dragging = true;
    }
}

void windowSizeCallback(GLFWwindow* window, int width, int height)
{
    g_windowSize.width = width;
    g_windowSize.height = height;
    
    printf("Window resized to (%i, %i)\n", width, height);
}

#pragma mark - Main

int main(void)
{
    using openni::STATUS_OK;
    using openni::OpenNI;
    
    // Create sensor
    Sensor sensor;
    sensor.initialize();
    printf("Finished initializing.  Press 'q' to quit.\n");
    
    // Initialise GLFW
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW\n");
        getchar();
        return -1;
    }
    
    glfwWindowHint(GLFW_SAMPLES, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // To make MacOS happy; should not be needed
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    
    // Open a window and create its OpenGL context
    window = glfwCreateWindow(g_windowSize.width, g_windowSize.height, "Ironman OpenGL", NULL, NULL);
    if( window == NULL ){
        fprintf(stderr, "Failed to open GLFW window. If you have an Intel GPU, they are not 3.3 compatible.\n");
        getchar();
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    
    // Initialize GLEW
    glewExperimental = true; // Needed for core profile
    if (glewInit() != GLEW_OK) {
        fprintf(stderr, "Failed to initialize GLEW\n");
        getchar();
        glfwTerminate();
        return -1;
    }
    
    // Ensure we can capture the escape key being pressed below
    glfwSetInputMode(window, GLFW_STICKY_KEYS, GL_TRUE);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetWindowSizeCallback(window, windowSizeCallback);
    glfwSetKeyCallback(window, keyboardCallback);
    
    // Background
    //glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    // Images
    g_depthMat = cv::Mat(cv::Size(sensor.WIDTH, sensor.HEIGHT), CV_16UC1);
    g_depthMatBG = cv::Mat(cv::Size(sensor.WIDTH, sensor.HEIGHT), CV_16UC1);
    
    // Quad, homography
    g_quad.initGL();
    g_homography = glm::mat4();
    loadHomography(HOMOGRAPHY_FNAME);
    g_quad.loadCorners(QUAD_CORNERS_FNAME);
    
    // MAIN LOOP
    do {
        
        // Update image
        if (!g_pause) {
            sensor.waitForImage(g_depthMat);
        }
        
        // TODO: Check if matToTexture is a 1 time thing
        GLuint depthTex = matToTexture(g_depthMat, GL_LINEAR, GL_LINEAR, GL_CLAMP);
        if (g_saveNextAsBG) {
            g_depthMatBG = g_depthMat.clone();
            g_saveNextAsBG = false;
            printf("Set background image\n");
        }
        GLuint depthTexBG = matToTexture(g_depthMatBG, GL_LINEAR, GL_LINEAR, GL_CLAMP); // GL_NEAREST
        
        // Dragging behaviour
        glfwGetCursorPos(window, &(g_mouse.x), &(g_mouse.y));
        if (g_dragging && !g_pointSelection) {
            
            // Get normalized click coordinates
            const double scalX = (g_mouse.x / g_windowSize.width);
            const double scalY = (g_mouse.y / g_windowSize.height);
            cv::Point2d delta = (g_mouse - g_anchor) / 2000.0;
            delta.x *= g_dragSpeed;
            delta.y *= -g_dragSpeed;
            
            if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT)) {
                g_quad.moveAllCorners(delta);
            } else if (scalX < 0.5 && scalY > 0.5) {
                g_quad.moveTopLeft(delta);
            } else if (scalX > 0.5 && scalY > 0.5) {
                g_quad.moveTopRight(delta);
            } else if (scalX < 0.5 && scalY < 0.5) {
                g_quad.moveBottomLeft(delta);
            } else {
                g_quad.moveBottomRight(delta);
            }
        }
        
        // Draw
        //glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        g_quad.draw(depthTex, depthTexBG, g_homography);
        
        // Swap buffers
        glfwSwapBuffers(window);
        glfwPollEvents();
        
        glDeleteTextures(1, &depthTex);
        glDeleteTextures(1, &depthTexBG);
     
    
    // Check if the ESC key was pressed or the window was closed
    } while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
          glfwWindowShouldClose(window) == 0 && sensor.isValid());
    
    // Save homography
    saveHomography(HOMOGRAPHY_FNAME);
    
    // Debug write to file
    cv::Mat depthMatScaled(cv::Size(512, 424), CV_16U); // CV_8UC1
    g_depthMat.convertTo(depthMatScaled, CV_16U, 0.1, 0.0);
    cv::imwrite("debug.jpg", depthMatScaled);
    
    g_quad.freeGL();
    
    // Clean up OpenNI
    sensor.shutDown();
    
    // Close OpenGL window and terminate GLFW
    glfwTerminate();
    
    return 0;
}
