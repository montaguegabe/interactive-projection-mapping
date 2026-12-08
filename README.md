# Interactive Projection Mapping

An interactive projection mapping experiment: a depth sensor watches a wall, a projector lights it, and whatever your hand passes over gets painted. Built with OpenNI2, OpenCV and OpenGL in June 2018 under the working name "Ironman", which is why the code and the Xcode scheme still use that name.

The write-up is at [Homemade Interactive Projection Mapping with Kinect + OpenGL](https://projections.gabemontague.com/jekyll/update/2018/06/09/diy-projection-mapping.html).

### Prerequisites
1. **Depth sensor** connectable to your computer. I use the Kinect v2.
2. **OpenNI2-compatible driver software** for your depth sensor. I use libfreenect2. Build it with `-DBUILD_OPENNI2_DRIVER=ON` and copy the resulting `libfreenect2-openni2.0.dylib` into `ironman/OpenNI2/Drivers`. This repository does not include it.
3. [**OpenNI2**](https://structure.io/openni). Make sure you can get NiViewer to display something.
4. **OpenCV** follow building/installing instructions.
5. **OpenGL** (GLFW, GLEW and GLM are bundled in `external/`)
6. **cmake** version 3.3 at least

Note that the code currently assumes the sensor/driver outputs depth images with a pixel format of `unsigned short`.

### Building with Xcode
1. From the root run `mkdir build`, `cd build`, and `cmake .. -G Xcode` to generate the Xcode project.
2. Open `build/Ironman.xcodeproj`.
3. Set the scheme to `ironman`.
4. Edit the `ironman` scheme. Select "Run" from the side and the "Arguments" tab from the top. Pass in environment variables that your driver might need, such as setting `LIBFREENECT2_PIPELINE` to `cuda` for me.
5. Should now be able to build and run. OpenNI.ini is set to verbose for easy debugging of issues.

### Building with other systems
This project uses cmake based on the setup at [https://github.com/opengl-tutorials/ogl](https://github.com/opengl-tutorials/ogl), so use that as a baseline.

### Controls
| Key | Action |
|---|---|
| `1`-`4` | Set a calibration corner (then click it in the depth image) |
| `B` | Save the current frame as the background |
| `Space` | Pause the depth stream |
| Drag in a corner of the window | Nudge that corner of the quad (hold Shift to move the whole quad) |
| `=` / `-` | Grow or shrink the quad (hold Shift for fine steps) |
| `S` | Save the quad corners to `quad.corners` |
| `Esc` | Quit (saves the homography) |

### Third-party code
- `external/`, `common/` and the CMake setup come from [opengl-tutorials/ogl](https://github.com/opengl-tutorials/ogl), which bundles GLFW, GLEW, GLM, AntTweakBar and assimp under their own licenses.
- `libOpenNI2.dylib`, `org.openni.jar` and the files in `ironman/OpenNI2/Drivers` are prebuilt macOS binaries from the OpenNI 2.2 SDK, distributed under the [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0).
