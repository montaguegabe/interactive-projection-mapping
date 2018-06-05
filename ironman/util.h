//
//  util.h
//  Ironman
//
//  Created by Gabe Montague on 6/3/18.
//

#ifndef util_h
#define util_h

// Various utilities to convert between data types

#include <stdio.h>
#include <string>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <opencv2/opencv.hpp>

bool fromCV2GLM(const cv::Mat& cvmat, glm::mat4* glmmat) {
    if (cvmat.cols != 4 || cvmat.rows != 4 || cvmat.type() != CV_32FC1) {
        fprintf(stderr, "Mat_CV2GLM Matrix conversion error!");
        return false;
    }
    memcpy(glm::value_ptr(*glmmat), cvmat.data, 16 * sizeof(float));
    *glmmat = glm::transpose(*glmmat);
    return true;
}

bool fromGLM2CV(const glm::mat4& glmmat, cv::Mat* cvmat) {
    if (cvmat->cols != 4 || cvmat->rows != 4) {
        (*cvmat) = cv::Mat(4, 4, CV_32F);
    }
    memcpy(cvmat->data, glm::value_ptr(glmmat), 16 * sizeof(float));
    *cvmat = cvmat->t();
    return true;
}

// Translates a 2D projection into a 3D projection, leaving Z as is.
void proj3dTo4d(const cv::Mat& src, cv::Mat& dst) {
    assert(src.type() == CV_32F);
    assert(dst.type() == CV_32F);
    
    dst.at<float>(0, 0) = src.at<float>(0, 0);
    dst.at<float>(0, 1) = src.at<float>(0, 1);
    dst.at<float>(0, 2) = 0.0f;
    dst.at<float>(0, 3) = src.at<float>(0, 2);
    
    dst.at<float>(1, 0) = src.at<float>(1, 0);
    dst.at<float>(1, 1) = src.at<float>(1, 1);
    dst.at<float>(1, 2) = 0.0f;
    dst.at<float>(1, 3) = src.at<float>(1, 2);
    
    dst.at<float>(2, 0) = 0.0f;
    dst.at<float>(2, 1) = 0.0f;
    dst.at<float>(2, 2) = 1.0f;
    dst.at<float>(2, 3) = 0.0f;
    
    dst.at<float>(3, 0) = src.at<float>(2, 0);
    dst.at<float>(3, 1) = src.at<float>(2, 1);
    dst.at<float>(3, 2) = 0.0f;
    dst.at<float>(3, 3) = src.at<float>(2, 2);
}

std::string type2str(int type) {
    std::string r;
    
    uchar depth = type & CV_MAT_DEPTH_MASK;
    uchar chans = 1 + (type >> CV_CN_SHIFT);
    
    switch (depth) {
        case CV_8U:  r = "8U"; break;
        case CV_8S:  r = "8S"; break;
        case CV_16U: r = "16U"; break;
        case CV_16S: r = "16S"; break;
        case CV_32S: r = "32S"; break;
        case CV_32F: r = "32F"; break;
        case CV_64F: r = "64F"; break;
        default:     r = "User"; break;
    }
    
    r += "C";
    r += (chans+'0');
    
    return r;
}

GLuint matToTexture(cv::Mat &mat, GLenum minFilter, GLenum magFilter, GLenum wrapFilter) {
    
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

#endif /* util_h */
