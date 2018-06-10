//
//  Sensor.cpp
//  playground
//
//  Created by Gabe Montague on 6/1/18.
//

#include "Sensor.hpp"
#include <opencv2/opencv.hpp>
#include <exception>

using openni::OpenNI;
using openni::STATUS_OK;

// Mine is "freenect2://0?serial=<your-serial>" which can be used instead of ANY_DEVICE

void Sensor::initialize() {
    printf("Initializing..\n");
    OpenNI::initialize();
    
    // Open and configure m_device
    if (m_device.open(openni::ANY_DEVICE) != STATUS_OK) {
        fprintf(stderr, "Open m_device failed:\n%s\n", OpenNI::getExtendedError());
        throw std::runtime_error("Sensor Error: No sensor found.");
    }
    printf("Kinect opened\n");
    m_device.setImageRegistrationMode(openni::IMAGE_REGISTRATION_OFF);
    assert(m_device.setDepthColorSyncEnabled(false) == STATUS_OK);
    
    const openni::SensorInfo* info = m_device.getSensorInfo(openni::SENSOR_DEPTH);
    assert(info != nullptr);
    const openni::Array<openni::VideoMode>& modes = info->getSupportedVideoModes();
    const openni::VideoMode mode = modes[0];
    
    // Make sure my mode[0] is the same VideoMode as your mode[0]
    assert(mode.getFps() == 30);
    assert(mode.getResolutionX() == WIDTH);
    assert(mode.getResolutionY() == HEIGHT);
    assert(mode.getPixelFormat() == ONI_PIXEL_FORMAT_DEPTH_1_MM);
    
    m_depthStream.create(m_device, openni::SENSOR_DEPTH);
    m_depthStream.start();
    assert(m_depthStream.setVideoMode(mode) == STATUS_OK);
    printf("Depth sensor OK\n");
}

void Sensor::waitForImage(cv::Mat &outMat) {
    
    // Update depth image
    openni::Status rc = m_depthStream.readFrame(&m_depthFrame);
    if (rc != STATUS_OK || !m_depthFrame.isValid() || outMat.empty()) {
        printf("Error getting video frame\n");
    } else {
        outMat.data = (uchar*) m_depthFrame.getData();
    }
}

bool Sensor::isValid() {
    return m_device.isValid();
}

void Sensor::shutDown() {
    m_depthStream.stop();
    m_depthStream.destroy();
    m_device.close();
    OpenNI::shutdown(); // Commented out because segfault
}
