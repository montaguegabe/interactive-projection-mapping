
#pragma mark - Includes

#include <stdio.h>
#include <stdlib.h>
#include <string>

#include <opencv2/opencv.hpp>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <OpenNI.h>

#include <common/Shader.hpp>
#include <common/Texture.hpp>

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
bool g_pause = false;

const std::string QUAD_CORNERS_FNAME = "quad.corners";

// The main drawing quad
Quad g_quad;

GLuint matToTexture(cv::Mat &mat, GLenum minFilter, GLenum magFilter, GLenum wrapFilter)
{
    // Generate a number for our textureID's unique handle
    GLuint textureID;
    glGenTextures(1, &textureID);
    
    // Bind to our texture handle
    glBindTexture(GL_TEXTURE_2D, textureID);
    
    // Catch silly-mistake texture interpolation method for magnification
    if (magFilter == GL_LINEAR_MIPMAP_LINEAR  ||
        magFilter == GL_LINEAR_MIPMAP_NEAREST ||
        magFilter == GL_NEAREST_MIPMAP_LINEAR ||
        magFilter == GL_NEAREST_MIPMAP_NEAREST) {
        
        fprintf(stderr, "You can't use MIPMAPs for magnification - setting filter to GL_LINEAR\n");
        magFilter = GL_LINEAR;
    }
    
    // Set texture interpolation methods for minification and magnification
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
    
    // Set texture clamping method
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapFilter);
    
    const GLenum inputColourFormat = GL_RED;
    glTexImage2D(GL_TEXTURE_2D,     // Type of texture
                 0,                 // Pyramid level (for mip-mapping) - 0 is the top level
                 GL_R16, //GL_RGB,            // Internal colour format to convert to
                 mat.cols,          // Image width  i.e. 640 for Kinect in standard mode
                 mat.rows,          // Image height i.e. 480 for Kinect in standard mode
                 0,                 // Border width in pixels (can either be 1 or 0)
                 inputColourFormat, // Input image format (i.e. GL_RGB, GL_RGBA, GL_BGR etc.)
                 GL_UNSIGNED_SHORT,  // Image data type
                 mat.ptr());        // The actual image data itself
    
    // If we're using mipmaps then generate them. Note: This requires OpenGL 3.0 or higher
    if (minFilter == GL_LINEAR_MIPMAP_LINEAR  ||
        minFilter == GL_LINEAR_MIPMAP_NEAREST ||
        minFilter == GL_NEAREST_MIPMAP_LINEAR ||
        minFilter == GL_NEAREST_MIPMAP_NEAREST) {
        
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    
    return textureID;
}

#pragma mark - Callbacks

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    
    // Zooming
    const float zoomAmount = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) || glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) ? 0.01f : 0.002f;
    
    if (key == GLFW_KEY_EQUAL && action == GLFW_PRESS) {
        g_quad.zoomCorners(zoomAmount);
    } else if (key == GLFW_KEY_MINUS && action == GLFW_PRESS) {
        g_quad.zoomCorners(-zoomAmount);
    
    // Space bar to pause/unpause
    } else if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
        g_pause = !g_pause;
    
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
        
    } else if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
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
    
    cv::Mat depthMat(cv::Size(sensor.WIDTH, sensor.HEIGHT), CV_16UC1);
    g_quad.initGL();
    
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
        if (g_dragging) {
            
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
        glClear(GL_COLOR_BUFFER_BIT);
        g_quad.draw(depthTex);
        
        // Swap buffers
        glfwSwapBuffers(window);
        glfwPollEvents();
        
        glDeleteTextures(1, &depthTex);
     
    
    // Check if the ESC key was pressed or the window was closed
    } while (glfwGetKey(window, GLFW_KEY_ESCAPE) != GLFW_PRESS &&
          glfwWindowShouldClose(window) == 0 && sensor.isValid());
    
    // Save quad corners
    g_quad.saveCorners(QUAD_CORNERS_FNAME);
    
    // Debug write to file
    cv::Mat depthMatScaled(cv::Size(512, 424), CV_16U); // CV_8UC1
    depthMat.convertTo(depthMatScaled, CV_16U, 0.1, 0.0);
    cv::imwrite("Debug.jpg", depthMatScaled);
    
    g_quad.freeGL();
    
    // Clean up OpenNI
    sensor.shutDown();
    
    // Close OpenGL window and terminate GLFW
    glfwTerminate();
    
    return 0;
}

