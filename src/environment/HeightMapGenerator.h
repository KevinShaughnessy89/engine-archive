#pragma once

class HeightMapGenerator {

    public:
         public:
        int HEIGHTMAP_RESOLUTION = 1024;
        static const int NUM_GRADIENTS = 12;
        int triangleCount = 11;
        float tileCount = 10;
        int minX;
        int maxX;
        int minZ;
        int maxZ;
        int width;
        int depth;
        float scale;
        float minHeight;
        float maxHeight;
        int resolution = 1;
        static uint32_t seed;
        static const int PERM_SIZE = 256;
        static uint8_t perm[PERM_SIZE];
        void generate();
        static void initPermutationTable();
        void generateHeightMap();
        void generateMesh();
        float smoothstep(float t);
        void laplacianSmooth(int iterations, float lambda);
        float lerp(float a, float b, float t);
        float perlin2D(float x, float z);
        float octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity);
        float fade(float t);
        float heightMapAt(float x, float z);
        float grad(int hash, float x, float z) const;
        static void setSeed(uint32_t newSeed);
        static int chunkSize;
        static void setChunkSize(int newChunkSize) { chunkSize = newChunkSize; }

};
}