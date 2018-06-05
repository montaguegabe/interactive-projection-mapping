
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
cv::Point2d g_mouse;
cv::Point2d g_anchor; // anchor point of drag
bool g_dragging = false;
double g_dragSpeed = 0.05;

bool g_pointSelection = false;
int g_whichPointSelection = 0;
std::array<cv::Point3f, 4> g_calibPoints;
bool g_calibPointSet[4] = {false, false, false, false};

bool g_pause = false;

// The MVP transformation
glm::mat4 g_homography;
glm::mat4 g_homographySave;

const std::string QUAD_CORNERS_FNAME = "quad.corners";

// The main drawing quad
Quad g_quad;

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
    
    // R: Corrects ratio
    } else if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        const float windowAR = static_cast<float>(g_windowSize.width) / static_cast<float>(g_windowSize.height);
        const float imageAR = static_cast<float>(Sensor::WIDTH) / static_cast<float>(Sensor::HEIGHT);
        g_quad.setCornersToRatio(windowAR, imageAR);
    }
}

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_RELEASE) {
        g_dragging = false;
        
        if (g_pointSelection) {
            
            const double scalX = (g_mouse.x / g_windowSize.width);
            const double scalY = (g_mouse.y / g_windowSize.height);
            const float normX = scalX * 2.0 - 1.0;
            const float normY = scalY * 2.0 - 1.0;
            
            g_calibPoints[g_whichPointSelection].x = normX;
            g_calibPoints[g_whichPointSelection].y = normY;
            g_calibPoints[g_whichPointSelection].z = 0.0f;
            g_calibPointSet[g_whichPointSelection] = true;
            printf("Set point %i at (%f, %f)\n", g_whichPointSelection, normX, normY);
            
            // Disable point selection mode
            g_pointSelection = false;
            g_quad.setCornerMode(true);
            g_homography = g_homographySave;
            
            // Calculate homography if we have enough points
            if (g_calibPointSet[0] && g_calibPointSet[1] && g_calibPointSet[2] && g_calibPointSet[3]) {
                
                const std::array<cv::Point3f, 4> basePoints = {
                    cv::Point3f(-1.0f, -1.0f, 0.0f),
                    cv::Point3f( 1.0f, -1.0f, 0.0f),
                    cv::Point3f(-1.0f,  1.0f, 0.0f),
                    cv::Point3f( 1.0f,  1.0f, 0.0f)
                };
                
                // Compute CV 2D homography projection
                const cv::Mat cvHomography2dD = cv::findHomography(g_calibPoints, basePoints);
                
                cv::Mat cvHomography2dF(cv::Size(4, 4), CV_32FC1);
                cvHomography2dD.convertTo(cvHomography2dF, CV_32FC1, 1.0, 0.0);
                
                // 2D to 3D
                cv::Mat cvHomography3dF(cv::Size(4, 4), CV_32FC1);
                mat3dTo4d(cvHomography2dF, cvHomography3dF);
                std::cout << cvHomography3dF << std::endl;
                
                // Convert to GLM matrix
                fromCV2GLM(cvHomography3dF, &g_homography);
                std::cout << glm::to_string(g_homography) << std::endl;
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
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    
    // Enable depth test
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    
    cv::Mat depthMat(cv::Size(sensor.WIDTH, sensor.HEIGHT), CV_16UC1);
    g_quad.initGL();
    
    // Set default perspective
    g_homography = glm::mat4(); // identity
    //glm::mat4 projection = glm::perspective(glm::radians(45.0f), 4.0f / 3.0f, 0.1f, 100.0f);
    //glm::mat4 view = glm::lookAt(glm::vec3(4,3,-3), glm::vec3(0,0,0), glm::vec3(0,1,0));
    //glm::mat4 model = glm::mat4(1.0f);
    //g_homography = projection * view * model;
    
    // Load corners from file
    g_quad.loadCorners(QUAD_CORNERS_FNAME);
    
    // MAIN LOOP
    do {
        
        // Update image
        if (!g_pause) {
            sensor.waitForImage(depthMat);
        }
        GLuint depthTex = matToTexture(depthMat, GL_NEAREST, GL_NEAREST, GL_CLAMP);
        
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
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        g_quad.draw(depthTex, g_homography);
        
        // Draw calib points
        
        
        // Swap buffers
        glfwSwapBuffers(window);
        glfwPollEvents();
        
        glDeleteTextures(1, &depthTex);
     
    
    // Check if the ESC key was pressed or the window was closed
    } while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
          glfwWindowShouldClose(window) == 0 && sensor.isValid());
    
    // Debug write to file
    cv::Mat depthMatScaled(cv::Size(512, 424), CV_16U); // CV_8UC1
    depthMat.convertTo(depthMatScaled, CV_16U, 0.1, 0.0);
    cv::imwrite("debug.jpg", depthMatScaled);
    
    g_quad.freeGL();
    
    // Clean up OpenNI
    sensor.shutDown();
    
    // Close OpenGL window and terminate GLFW
    glfwTerminate();
    
    return 0;
}

