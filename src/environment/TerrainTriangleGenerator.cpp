std::vector<TerrainTriangle*> TerrainTriangleGenerator::generateTriangles() {
    
    std::vector<std::vector<TerrainTriangle*>> triangleGrid((trianglesPerGrid - 1) * 2, std::vector<TerrainTriangle*>(trianglesPerGrid - 1));

    for (int z = 0; z < trianglesPerGrid - 1; z++) {
        for (int x = 0; x < trianglesPerGrid - 1; x++) {
            // First triangle of the quad
            TerrainTriangle* triangle1 = new Triangle(
                vertices[z * trianglesPerGrid + x],
                vertices[z * trianglesPerGrid + (x + 1)],
                vertices[(z + 1) * trianglesPerGrid + x],
                z * trianglesPerGrid + x,
                z * trianglesPerGrid + (x + 1),
                (z + 1) * trianglesPerGrid + x
            );
            triangles.push_back(triangle1);
            triangleGrid[z * 2][x] = triangle1;
            // Second triangle of the quad
            TerrainTriangle* triangle2 = new Triangle(
                vertices[z * trianglesPerGrid + (x + 1)],
                vertices[(z + 1) * trianglesPerGrid + (x + 1)],
                vertices[(z + 1) * trianglesPerGrid + x],
                z * trianglesPerGrid + (x + 1),
                (z + 1) * trianglesPerGrid + (x + 1),
                (z + 1) * trianglesPerGrid + x
            );
            triangles.push_back(triangle2);
            triangleGrid[z * 2 + 1][x] = triangle2;
        }
    }

    // Second pass: Establish connections
    for (int z = 0; z < (trianglesPerGrid - 1) * 2; z++) {
        for (int x = 0; x < trianglesPerGrid - 1; x++) {
            
            TerrainTriangle* currentTriangle = triangleGrid[z][x];
            // Connect to the triangle sharing the hypotenuse (always exists)
            currentTriangle->adjacentTriangles[0] = triangleGrid[z ^ 1][x];
            if (currentTriangle->adjacentTriangles[0]) {
            }
            // Connect to the triangle on the right (if it exists)
            if (x < trianglesPerGrid - 2) {
                currentTriangle->adjacentTriangles[1] = triangleGrid[z][x + 1];
                // std::cout << "triangle sharing right side: " << currentTriangle->adjacentTriangles[1]->index << std::endl;
            }

            int zAdjacent = (z % 2 == 0) ? z + 2 : z - 2;
        
            // Connect to the triangle above/below (if it exists)
            if (zAdjacent >= 0 && zAdjacent < (trianglesPerGrid - 1) * 2) {
                currentTriangle->adjacentTriangles[2] = triangleGrid[zAdjacent][x];
            }
            else {
                currentTriangle->adjacentTriangles[2] = nullptr;
            }
        }

    // Clean up the temporary grid
    triangleGrid.clear();
}

std::vector<int> TerrainTriangleGenerator::generateGridIndices() {

    std::vector<int> triangleIndices;
    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            unsigned int topLeft = z * (triangleCount + 1) + x;
            unsigned int topRight = topLeft + 1;
            unsigned int bottomLeft = (z + 1) * (triangleCount + 1) + x;
            unsigned int bottomRight = bottomLeft + 1;

            // First triangle
            triangleIndices.push_back(topLeft);
            triangleIndices.push_back(bottomLeft);
            triangleIndices.push_back(topRight);

            // Second triangle
            triangleIndices.push_back(topRight);
            triangleIndices.push_back(bottomLeft);
            triangleIndices.push_back(bottomRight);
        }
    }

    return triangleIndices;
}
