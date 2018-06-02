//
//  Sensor.hpp
//  playground
//
//  Created by Gabe Montague on 6/1/18.
//

#ifndef Sensor_hpp
#define Sensor_hpp

#include <stdio.h>
#include <opencv2/core/types.hpp>
#include <OpenNI.h>

class Sensor {
public:
    void initialize();
    void waitForImage(cv::Mat& outMat);
    bool isValid();
    void shutDown();
    
    // Change these for your sensor!
    static const int WIDTH = 512;
    static const int HEIGHT = 424;
private:
    openni::Device m_device;
    openni::VideoFrameRef m_depthFrame;
    openni::VideoStream m_depthStream;
};


#endif /* Sensor_hpp */
