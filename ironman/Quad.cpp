//
//  Quad.cpp
//  playground
//
//  Created by Gabe Montague on 6/1/18.
//

#include "Quad.hpp"

#include <iostream>
#include <fstream>

Quad::Quad() {
    m_topLeft  = {-1.0f, -1.0f};
    m_topRight = {1.0f, -1.0f};
    m_bottomLeft = {-1.0f, 1.0f};
    m_bottomRight = {1.0f, 1.0f};
    isInit = false;
}

void Quad::initGL() {
    
    // Do not understand what this is
    glGenVertexArrays(1, &m_vertexArrayID);
    glBindVertexArray(m_vertexArrayID);
    
    // Create and compile our GLSL program from the shaders
    m_programID = LoadShaders("Quad.vertexshader", "Quad.fragmentshader");
    m_mvpUniform = glGetUniformLocation(m_programID, "MVP");
    m_textureSamplerUniform1 = glGetUniformLocation(m_programID, "depthTextureSampler");
    m_textureSamplerUniform2 = glGetUniformLocation(m_programID, "depthBGTextureSampler");
    //m_paintColorUniform = glGetUniformLocation(m_programID, "paintColor");
    
    updateVB();
    
    glGenBuffers(1, &m_quadVBPos);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBPos);
    glBufferData(GL_ARRAY_BUFFER, sizeof(m_quadVBDataPos), m_quadVBDataPos, GL_STATIC_DRAW);
    
    glGenBuffers(1, &m_quadVBUV);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBUV);
    glBufferData(GL_ARRAY_BUFFER, sizeof(m_quadVBDataUV), m_quadVBDataUV, GL_STATIC_DRAW);
    
    isInit = true;
}

void Quad::updateVB() {
    
    glDeleteBuffers(1, &m_quadVBPos);
    
    if (m_customCorners) {
        
        // Bottom left
        m_quadVBDataPos[0] = m_bottomLeft.x;
        m_quadVBDataPos[1] = m_bottomLeft.y;
        m_quadVBDataPos[2] = m_zCoord;
        
        // Bottom right
        m_quadVBDataPos[3] = m_bottomRight.x;
        m_quadVBDataPos[4] = m_bottomRight.y;
        m_quadVBDataPos[5] = m_zCoord;
        m_quadVBDataPos[15] = m_quadVBDataPos[3];
        m_quadVBDataPos[16] = m_quadVBDataPos[4];
        m_quadVBDataPos[17] = m_zCoord;
        
        // Top left
        m_quadVBDataPos[6] = m_topLeft.x;
        m_quadVBDataPos[7] = m_topLeft.y;
        m_quadVBDataPos[8] = m_zCoord;
        m_quadVBDataPos[12] = m_quadVBDataPos[6];
        m_quadVBDataPos[13] = m_quadVBDataPos[7];
        m_quadVBDataPos[14] = m_zCoord;
        
        // Top right
        m_quadVBDataPos[9] = m_topRight.x;
        m_quadVBDataPos[10] = m_topRight.y;
        m_quadVBDataPos[11] = m_zCoord;
        
    // Copy corners from the pre-defined array
    } else {
        for (int i = 0; i < 18; i++) {
            m_quadVBDataPos[i] = m_quadVBDataPosWindow[i];
        }
    }
    
    glGenBuffers(1, &m_quadVBPos);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBPos);
    glBufferData(GL_ARRAY_BUFFER, sizeof(m_quadVBDataPos), m_quadVBDataPos, GL_STATIC_DRAW);
}

void Quad::setCornersToRatio(float windowAR, float imageAR) {
    float targetWidth = 2.0f * imageAR * 1.0f / windowAR;
    float margin = (2.0f - targetWidth) / 2.0f;
    m_topLeft  = {-1.0f + margin, -1.0f};
    m_topRight = {1.0f - margin, -1.0f};
    m_bottomLeft = {-1.0f + margin, 1.0f};
    m_bottomRight = {1.0f - margin, 1.0f};
    
    if (isInit) {
        updateVB();
    }
}

void Quad::zoomCorners(float mag) {
    
    cv::Point2f center = (m_topLeft + m_topRight + m_bottomLeft + m_bottomRight) / 4.0f;
    
    cv::Point2f tlVec = m_topLeft - center;
    tlVec.y /= -tlVec.x;
    tlVec.x = -1.0f;
    m_topLeft = m_topLeft + tlVec * mag;
    
    cv::Point2f trVec = m_topRight - center;
    trVec.y /= trVec.x;
    trVec.x = 1.0f;
    m_topRight = m_topRight + trVec * mag;
    
    cv::Point2f blVec = m_bottomLeft - center;
    blVec.y /= -blVec.x;
    blVec.x = -1.0f;
    m_bottomLeft = m_bottomLeft + blVec * mag;
    
    cv::Point2f brVec = m_bottomRight - center;
    brVec.y /= brVec.x;
    brVec.x = 1.0f;
    m_bottomRight = m_bottomRight + brVec * mag;
    
    updateVB();
}

void Quad::moveAllCorners(cv::Point2f offset) {
    
    moveTopLeft(offset);
    moveTopRight(offset);
    moveBottomLeft(offset);
    moveBottomRight(offset);
    updateVB();
}

void Quad::setCornerMode(bool useCustomCorners) {
    m_customCorners = useCustomCorners;
    updateVB();
}

bool Quad::getCornerMode() {
    return m_customCorners;
}

void Quad::draw(const GLuint depthTex, const GLuint depthTexBG, const glm::mat4 mvp) {
    
    // Use our shader
    glUseProgram(m_programID);
    glUniformMatrix4fv(m_mvpUniform, 1, GL_FALSE, &mvp[0][0]);
    
    // Bind our depth texture in Texture Unit 0
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, depthTex);
    // Set our "depthTextureSampler" sampler to use Texture Unit 0
    glUniform1i(m_textureSamplerUniform1, 0);
    
    // Bind our depth texture in Texture Unit 1
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, depthTexBG);
    // Set our "depthBGTextureSampler" sampler to use Texture Unit 1
    glUniform1i(m_textureSamplerUniform2, 1);
    
    //
    //glUniform3fv(m_paintColorUniform, 4, reinterpret_cast<GLfloat *>(vec.data()));
    
    // 1rst attribute buffer : vertices
    glEnableVertexAttribArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBPos);
    glVertexAttribPointer(0,                  // attribute 0
                          3,                  // size
                          GL_FLOAT,           // type
                          GL_FALSE,           // normalized?
                          0,                  // stride
                          (void*)0);          // array buffer offset
    
    // 2nd attribute buffer : UVs
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, m_quadVBUV);
    glVertexAttribPointer(1,                                // attribute 1
                          2,                                // size : U+V => 2
                          GL_FLOAT,                         // type
                          GL_FALSE,                         // normalized?
                          0,                                // stride
                          (void*)0);                        // array buffer offset
    
    // Draw the triangle
    glDrawArrays(GL_TRIANGLES, 0, 6); // 6 indices starting at 0
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    
}

void Quad::freeGL() {
    glDeleteBuffers(1, &m_quadVBPos);
    glDeleteBuffers(1, &m_quadVBUV);
    glDeleteVertexArrays(1, &m_vertexArrayID);
    glDeleteProgram(m_programID);
}

void Quad::saveCorners(std::string fname) {
    std::ofstream ofile;
    ofile.open(fname, std::ios::trunc);
    ofile << m_topLeft.x << " " << m_topLeft.y << std::endl;
    ofile << m_topRight.x << " " << m_topRight.y << std::endl;
    ofile << m_bottomLeft.x << " " << m_bottomLeft.y << std::endl;
    ofile << m_bottomRight.x << " " << m_bottomRight.y << std::endl;
    ofile.close();
}

void Quad::loadCorners(std::string fname) {
    
    std::fstream ifile(fname, std::ios_base::in);

    ifile >> m_topLeft.x >> m_topLeft.y
    >> m_topRight.x >> m_topRight.y
    >> m_bottomLeft.x >> m_bottomLeft.y
    >> m_bottomRight.x >> m_bottomRight.y;
    
    ifile.close();
    
    if (isInit) {
        updateVB();
    }
}
