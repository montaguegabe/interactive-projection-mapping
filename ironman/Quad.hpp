//
//  Quad.hpp
//  playground
//
//  Created by Gabe Montague on 6/1/18.
//

#ifndef Quad_hpp
#define Quad_hpp

#include <stdio.h>
#include <opencv2/core/types.hpp>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <common/Shader.hpp>

class Quad {


public:
    Quad() {
        m_topLeft  = {-1.0f, -0.9f};
        m_topRight = {1.0f, -0.9f};
        m_bottomLeft = {-1.0f, 0.9f};
        m_bottomRight = {1.0f, 0.9f};
    }
    
    void initGL();
    
    // Cleanup OpenGL objects
    void freeGL() {
        glDeleteBuffers(1, &m_quadVBPos);
        glDeleteBuffers(1, &m_quadVBUV);
        glDeleteVertexArrays(1, &m_vertexArrayID);
        glDeleteProgram(m_programID);
    }
    
    void draw(const GLuint depthTex);

    void addTopLeft(cv::Point2f tl) {
        m_topLeft += tl;
        updateVB();
    }
    void addTopRight(cv::Point2f tr) {
        m_topRight += tr;
        updateVB();
    }
    void addBottomLeft(cv::Point2f bl) {
        m_bottomLeft += bl;
        updateVB();
    }
    void addBottomRight(cv::Point2f br) {
        m_bottomRight += br;
        updateVB();
    }
    void setCorners(cv::Point2f tl, cv::Point2f tr, cv::Point2f bl, cv::Point2f br) {
        m_topLeft = tl;
        m_topRight = tr;
        m_bottomLeft = bl;
        m_bottomRight = br;
        updateVB();
    }
    
    // Zooms the corners in or out
    void zoomCorners(float mag) {
        
        cv::Point2f tlVec = m_topLeft - m_center;
        tlVec.y /= tlVec.x;
        tlVec.x = 1.0f;
        m_topLeft = m_topLeft + tlVec * mag;
        
        cv::Point2f trVec = m_topRight - m_center;
        trVec.y /= trVec.x;
        trVec.x = 1.0f;
        m_topRight = m_topRight + trVec * mag;
        
        cv::Point2f blVec = m_bottomLeft - m_center;
        blVec.y /= blVec.x;
        blVec.x = 1.0f;
        m_bottomLeft = m_bottomLeft + blVec * mag;
        
        cv::Point2f brVec = m_bottomRight - m_center;
        brVec.y /= brVec.x;
        brVec.x = 1.0f;
        m_bottomRight = m_bottomRight + brVec * mag;
        
        updateVB();
    }
    
private:
    cv::Point2f m_topLeft;
    cv::Point2f m_topRight;
    cv::Point2f m_bottomLeft;
    cv::Point2f m_bottomRight;

    // Calculated
    cv::Point2f m_center;
    
    GLuint m_vertexArrayID;
    GLuint m_quadVBPos;
    GLuint m_quadVBUV;
    
    GLuint m_programID;
    GLuint m_textureSamplerID;
    
    GLfloat m_quadVBDataPos[18] = {
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f,
    };
    const GLfloat m_quadVBDataUV[12] = {
        1.0f, 0.0f,
        0.0f, 0.0f,
        1.0f, 1.0f,
        0.0f, 1.0f,
        1.0f, 1.0f,
        0.0f, 0.0f
    };
    
    void updateVB();
};

#endif /* Quad_hpp */
