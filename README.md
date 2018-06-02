# Ironman

A projective touch screen computer interface.

### Prerequisites
1. **Depth sensor** connectable to your computer. I use the Kinect v2.
2. **OpenNI2-compatible driver software** for your depth sensor. I use libfreenect2. You replace `libfreenect2-openni2.0.dylib` with your own drivers in `ironman/OpenNI2/Drivers`.
3. [**OpenNI2**](https://structure.io/openni). Make sure you can get NiViewer to display something.
4. **OpenCV** follow building/installing instructions.
5. **OpenGL** (glfw?)
6. **cmake** version 3.3 at least

Note that the code currently assumes the sensor/driver outputs depth images with a pixel format of `unsigned short`.

### Building with Xcode
First clone the repository, try opening the Xcode project found in `build`. If it doesn't work then you need to regenerate the project:
1. From the root run `mkdir build`, `cd build`, and `cmake .. -G Xcode` to generate the Xcode project
2. Open `build/Ironman.xcodeproj`.
3. Set the scheme to `ironman`.
4. Edit the `ironman` scheme. Select "Run" from the side and the "Arguments" tab from the top. Pass in environment variables that your driver might need, such as setting `LIBFREENECT2_PIPELINE` to `cuda` for me.
5. Should now be able to build and run. OpenNI.ini is set to verbose for easy debugging of issues.

### Building with other systems
This project uses cmake based on the setup at [https://github.com/opengl-tutorials/ogl](https://github.com/opengl-tutorials/ogl), so use that as a baseline.
