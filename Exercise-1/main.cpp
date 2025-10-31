#include <iostream>
#include <fstream>
#include <array>

#include "Eigen.h"
#include "VirtualSensor.h"

struct Vertex
{
	EIGEN_MAKE_ALIGNED_OPERATOR_NEW

	// position stored as 4 floats (4th component is supposed to be 1.0)
	Vector4f position;
	// color stored as 4 unsigned char
	Vector4uc color;

  bool isValid() { return position.x() != MINF; }
};

bool isTriangleValid(const Vector4i& triangleIndex, const Vertex* const vertices, const float& threshold) {
  const Vector4f& v0 = vertices[triangleIndex[0]].position;
  const Vector4f& v1 = vertices[triangleIndex[1]].position;
  const Vector4f& v2 = vertices[triangleIndex[2]].position;


  float e0 = (v0 - v1).norm();
  float e1 = (v1 - v2).norm();
  float e2 = (v0 - v2).norm();
  return !(e0 >= threshold || e1 >= threshold || e2 >= threshold);
}
    
bool WriteMesh(Vertex* vertices, unsigned int width, unsigned int height, const std::string& filename)
{
	float edgeThreshold = 0.01f; // 1cm


	// TODO: Get number of vertices
	unsigned int nVertices = height * width;


  std::vector<Vector4i> faces;
  faces.reserve(nVertices*2);
  for(int idx = 0; idx < nVertices; ++idx) {
    int v = idx / width;
    int u = idx % width;
    if(u == width - 1 || v == height -1) continue;
    
    int bot = idx + width;
    int right = idx + 1;
    if (vertices[idx].isValid() && vertices[bot].isValid() && vertices[right].isValid()) {
      

      if(isTriangleValid(Vector4i(idx, bot, right, 1), vertices, edgeThreshold))
        faces.emplace_back(idx,bot,right, 1);
    }

    int bottomRight = bot + 1;
    if (vertices[bottomRight].isValid() && vertices[bot].isValid() && vertices[right].isValid()) {
      if(isTriangleValid(Vector4i(bottomRight, right, bot, 1), vertices, edgeThreshold))
        faces.emplace_back(bottomRight, right, bot, 1);
    }
  }
	unsigned nFaces = faces.size();
  
	// Write off file
	std::ofstream outFile(filename);
	if (!outFile.is_open()) return false;

	// write header
	outFile << "COFF" << std::endl;

	outFile << "# numVertices numFaces numEdges" << std::endl;

	outFile << nVertices << " " << nFaces << " 0" << std::endl;

  for(int i = 0; i < width * height; ++i) {
    float x = vertices[i].position.x();
    float y = vertices[i].position.y();
    float z = vertices[i].position.z();

    float r = vertices[i].color[0];
    float g = vertices[i].color[1];
    float b = vertices[i].color[2];
    float xx = vertices[i].color[3];
    if (x != MINF) {
    outFile << x << " " << y << " " << z << " " 
            << r << " " << g << " " << b << " " << xx << std::endl;
    }
    else {
      outFile << 0 << " " << 0 << " " << 0 << " " 
              << 0 << " " << 0 << " " << 0 << " " << 0 << std::endl;
    }
  }


	std::cout << "# list of faces" << std::endl;
	std::cout << "# nVerticesPerFace idx0 idx1 idx2 ..." << std::endl;
  for(const auto& f : faces) {
      outFile << 3 << " " <<  f[0] << " " << f[1] << " " << f[2] << std::endl;
  }


	// close file
	outFile.close();

	return true;
}

int main()
{
	// Make sure this path points to the data folder
	std::string filenameIn = "../rgbd_dataset_freiburg1_xyz/";
	std::string filenameBaseOut = "mesh_";

	// load video
	std::cout << "Initialize virtual sensor..." << std::endl;
	VirtualSensor sensor;
	if (!sensor.Init(filenameIn))
	{
		std::cout << "Failed to initialize the sensor!\nCheck file path!" << std::endl;
		return -1;
	}

	// convert video to meshes
	while (sensor.ProcessNextFrame())
	{
		// get ptr to the current depth frame
		// depth is stored in row major (get dimensions via sensor.GetDepthImageWidth() / GetDepthImageHeight())
		float* depthMap = sensor.GetDepth();


		// get ptr to the current color frame
		// color is stored as RGBX in row major (4 byte values per pixel, get dimensions via sensor.GetColorImageWidth() / GetColorImageHeight())
		BYTE* colorMap = sensor.GetColorRGBX();

		// get depth intrinsics
		Matrix3f depthIntrinsics = sensor.GetDepthIntrinsics();
		Matrix3f depthIntrinsicsInv = depthIntrinsics.inverse();

		float fX = depthIntrinsics(0, 0);
		float fY = depthIntrinsics(1, 1);
		float cX = depthIntrinsics(0, 2);
		float cY = depthIntrinsics(1, 2);

		// compute inverse depth extrinsics
		Matrix4f depthExtrinsicsInv = sensor.GetDepthExtrinsics().inverse();

		Matrix4f trajectory = sensor.GetTrajectory();
		Matrix4f trajectoryInv = sensor.GetTrajectory().inverse();
  
    

		Vertex* vertices = new Vertex[sensor.GetDepthImageWidth() * sensor.GetDepthImageHeight()];

    for(int i = 0; i < sensor.GetDepthImageWidth() * sensor.GetDepthImageHeight(); ++i) {
      float v = i / sensor.GetDepthImageWidth();
      float u = i % sensor.GetDepthImageWidth();
      float depthVal = *(depthMap + i);
      if(depthVal != MINF) {
        Vector3f imageCoord(u,v,1);

        Vector3f cameraPosOfVert = depthVal * depthIntrinsicsInv * imageCoord;
        vertices[i].position = trajectoryInv * cameraPosOfVert.homogeneous();

        int j = i * 4;
        BYTE r = colorMap[j + 0];
        BYTE g = colorMap[j + 1];
        BYTE b = colorMap[j + 2];
        BYTE x = colorMap[j + 3];

        vertices[i].color = Vector4uc((int) r,(int) g,(int) b, (int) x);
      }
      else {

        vertices[i].position = Vector4f(MINF, MINF, MINF, MINF);
        vertices[i].color = Vector4uc(0,0,0,0);
      }    
    }
		// write mesh file
		std::stringstream ss;
		ss << filenameBaseOut << sensor.GetCurrentFrameCnt() << ".off";
		if (!WriteMesh(vertices, sensor.GetDepthImageWidth(), sensor.GetDepthImageHeight(), ss.str()))
		{
			std::cout << "Failed to write mesh!\nCheck file path!" << std::endl;
			return -1;
		}

		// free mem
		delete[] vertices;
	}

	return 0;
}
