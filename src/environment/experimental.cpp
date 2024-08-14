void Terrain::Grid::GenerateHighResHeightMap_RAY() {
    const float MAX_HEIGHT = 50.0f; // Adjust this based on your terrain's maximum height
    const float EPSILON = 1e-6f;

    int heightmapWidth = gridWidth * gridSize * HEIGHTMAP_RESOLUTION_CAMERA;
    int heightmapDepth = gridDepth * gridSize * HEIGHTMAP_RESOLUTION_CAMERA;
    // std::cout << "heightmap width: " << heightmapWidth << " heightmap depth: " << heightmapDepth << std::endl;

    cameraHeightMap.resize(heightmapDepth, 
                           std::vector<float>(heightmapWidth, -std::numeric_limits<float>::max()));

    for (int gridZ = 0; gridZ < gridDepth; ++gridZ) {
        for (int gridX = 0; gridX < gridWidth; ++gridX) {
            glm::vec2 cellMin(gridX * gridSize, gridZ * gridSize);
            glm::vec2 cellMax((gridX + 1) * gridSize, (gridZ + 1) * gridSize);

            std::vector<Triangle> cellTriangles = getTrianglesInArea(cellMin, cellMax);
            // std::cout << "number of triangles in this grid: " << cellTriangles.size() << std::endl;
            
            for (int localZ = 0; localZ < heightmapWidth - cellMin.y; ++localZ) { // gridSize = 8 rez = 5
                for (int localX = 0; localX < heightmapDepth - cellMin.x; ++localX) {

                    int worldX = cellMin.x + float(localX) / float(HEIGHTMAP_RESOLUTION_CAMERA);
                    int worldZ = cellMin.y + float(localZ) / float(HEIGHTMAP_RESOLUTION_CAMERA);
                    int globalX = cellMin.x * HEIGHTMAP_RESOLUTION_CAMERA + localX;
                    int globalZ = cellMin.y * HEIGHTMAP_RESOLUTION_CAMERA + localZ;

                    // std::cout << "globalX: " << globalX << " globalZ: " << globalZ << std::endl;
                    // std::cout << "worldX: " << worldX << " worldZ: " << worldZ << std::endl;
                    // std::cout << "cellMin: " << glm::to_string(cellMin) << " cellMax: " << glm::to_string(cellMax) << std::endl;
                    Ray ray;
                    ray.direction = glm::vec3(0, -1, 0);
                    ray.origin = glm::vec3(worldMin.x + worldX, MAX_HEIGHT, worldMin.y + worldZ);
                    //  std::cout << "ray origin: " << glm::to_string(ray.origin) << std::endl;

                    for (const auto triangle : cellTriangles) {

                        if (ray.origin.x < triangle.min[0] - EPSILON || ray.origin.x > triangle.max[0] + EPSILON ||
                            ray.origin.z < triangle.min[1] - EPSILON || ray.origin.z > triangle.max[1] + EPSILON) {
                        //std::cout << "skipping due to bounds check." << std::endl;
                        //std::cout << "triMin: (" << triangle.min[0] << ", " << triangle.min[1] << "triMax: (" << triangle.max[0] << ", " << triangle.max[1] << std::endl;
                        continue; // Ray origin is outside triangle's bounding box in XZ plane
                        }

                            // std::cout << "Triangle vertices: " << std::endl;
                            // std::cout << "  " << glm::to_string(triangle.vertices[0]) << std::endl;
                            // std::cout << "  " << glm::to_string(triangle.vertices[1]) << std::endl;
                            // std::cout << "  " << glm::to_string(triangle.vertices[2]) << std::endl;
                            // std::cout << "ray origin: " << glm::to_string(ray.origin) << std::endl; 

                        CollisionResult * result = triangle.intersectRay(ray);
                        if (result->collided) {
                            float distance = triangle.getDistanceAlongNormal(ray);
                            if (distance > EPSILON) {
                                cameraHeightMap[globalZ][globalX] = MAX_HEIGHT - distance;
                                // std::cout << "recorded height for  globalX :" << globalX << " globalZ: " << globalZ << " height: " << cameraHeightMap[globalZ][globalX] << std::endl;
                                // Debug output for intersection
                               // debugRayIntersection(ray, triangle, true, distance);
                               break;
                            } else {
                                // std::cout << "collision but distance < EPSILON" << std::endl;
                                // std::cout << "distance: " << distance << std::endl;
                            }
                        } else {
                            // std::cout << "this triangle does not intersect ray - " << std::endl;                               
                        }
                        delete result;
                        result = nullptr;
                    }
                    //assert(cameraHeightMap[globalZ][globalX] > -std::numeric_limits<float>::max());
                }
            }
        }
    }

    // Print a section of the heightmap for debugging
    debugPrintHeightmapSection(0, 0, 64, 64);
}