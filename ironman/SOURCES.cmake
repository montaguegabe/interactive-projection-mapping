# Main executable
add_executable(ironman 

    ironman/main.cpp
    ironman/Sensor.hpp
    ironman/Sensor.cpp
    ironman/Quad.hpp
    ironman/Quad.cpp

    # Headers
    ironman/util.h

    # Shaders
    ironman/Quad.vertexshader
    ironman/Quad.fragmentshader

    # Common
    common/Shader.hpp
    common/Shader.cpp
    common/Texture.hpp
    common/Texture.cpp
)
