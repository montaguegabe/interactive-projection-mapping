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
#include <string>

class Quad {


public:
    Quad();
    
    // WARNING: Overwrites existing corners
    void setCornersToRatio(float windowAR, float imageAR);
    
    // Create OpenGL objects
    void initGL();
    
    // Cleanup OpenGL objects
    void freeGL();
    
    void draw(const GLuint depthTex, const GLuint depthTexBG, const glm::mat4 mvp);

    void moveTopLeft(cv::Point2f tl) {
        m_topLeft += tl;
        updateVB();
    }
    void moveTopRight(cv::Point2f tr) {
        m_topRight += tr;
        updateVB();
    }
    void moveBottomLeft(cv::Point2f bl) {
        m_bottomLeft += bl;
        updateVB();
    }
    void moveBottomRight(cv::Point2f br) {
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
    void zoomCorners(float mag);
    
    // Move corners by an offset vector
    void moveAllCorners(cv::Point2f offset);
    
    void setCornerMode(bool useCustomCorners);
    bool getCornerMode();
    
    void saveCorners(std::string fname);
    void loadCorners(std::string fname);
    
private:
    bool isInit;
    
    cv::Point2f m_topLeft;
    cv::Point2f m_topRight;
    cv::Point2f m_bottomLeft;
    cv::Point2f m_bottomRight;
    const float m_zCoord = 0.0f;
    bool m_customCorners = true;
    
    GLuint m_vertexArrayID;
    GLuint m_quadVBPos;
    GLuint m_quadVBUV;
    
    GLuint m_programID;
    GLuint m_mvpUniform;
    GLuint m_textureSamplerUniform1;
    GLuint m_textureSamplerUniform2;
    
    GLfloat m_quadVBDataPos[18] = {
        -1.0f, 1.0f, m_zCoord,
        1.0f, 1.0f, m_zCoord,
        -1.0f, -1.0f, m_zCoord,
        1.0f, -1.0f, m_zCoord,
        -1.0f, -1.0f, m_zCoord,
        1.0f, 1.0f, m_zCoord,
    };
    
    const GLfloat m_quadVBDataPosWindow[18] = {
        -1.0f, 1.0f, m_zCoord,
        1.0f, 1.0f, m_zCoord,
        -1.0f, -1.0f, m_zCoord,
        1.0f, -1.0f, m_zCoord,
        -1.0f, -1.0f, m_zCoord,
        1.0f, 1.0f, m_zCoord,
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
