#include <iostream>
#include <string>
#include "Eigen.h"
#include "ImplicitSurface.h"
#include "Volume.h"
#include "MarchingCubes.h"

int main(int argc, char** argv){

  std::string surfaceType = "sphere";

  const std::string baseData = "../../Data/";
  const std::string defaultPCB = baseData + "normalized.pcb";

  if (argc > 1) surfaceType = argv[1];

  std::cout << "Selected surface: " << surfaceType << "\n";


  std::string filenameOut = std::string(argv[1]) + ".off";
  std::cout << "Output file: " << filenameOut << "\n";

	// implicit surface
	ImplicitSurface* surface;

  if (surfaceType == "sphere") {
      surface = new Sphere(Eigen::Vector3d(0.5, 0.5, 0.5), 0.4);
  } 
  else if (surfaceType == "torus") {
      surface = new Torus(Eigen::Vector3d(0.5, 0.5, 0.5), 0.4, 0.1);
  } 
  else if (surfaceType == "hoppe") {
      surface = new Hoppe(defaultPCB);
  } 
  else if (surfaceType == "rbf") {
      surface = new RBF(defaultPCB);
  } 
  else {
      std::cerr << "Unknown surface type: " << surfaceType << "\n";
      std::cerr << "Available surface types: sphere, torus, hoppe, rbf\n";
      return EXIT_FAILURE;
  }

	// fill volume with signed distance values
	unsigned int mc_res = 50; // resolution of the grid, for debugging you can reduce the resolution (-> faster)
	Volume vol(Vector3d(-0.1,-0.1,-0.1), Vector3d(1.1,1.1,1.1), mc_res, mc_res, mc_res, 1);
	for (unsigned int x = 0; x < vol.getDimX(); x++)
	{
		for (unsigned int y = 0; y < vol.getDimY(); y++)
		{
			for (unsigned int z = 0; z < vol.getDimZ(); z++)
			{
				Eigen::Vector3d p = vol.pos(x, y, z);
				double val = surface->Eval(p);
				vol.set(x,y,z, val);
			}
		}
	}

	// extract the zero iso-surface using marching cubes
	SimpleMesh mesh;
	for (unsigned int x = 0; x < vol.getDimX() - 1; x++)
	{
		std::cerr << "Marching Cubes on slice " << x << " of " << vol.getDimX() << std::endl;

		for (unsigned int y = 0; y < vol.getDimY() - 1; y++)
		{
			for (unsigned int z = 0; z < vol.getDimZ() - 1; z++)
			{
				ProcessVolumeCell(&vol, x, y, z, 0.00f, &mesh);
			}
		}
	}

	// write mesh to file
	if (!mesh.WriteMesh(filenameOut))
	{
		std::cout << "ERROR: unable to write output file!" << std::endl;
		return -1;
	}

	delete surface;

	return 0;
}
