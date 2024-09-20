#pragma once

template <typename T, size_t MaxVectors> 
class VectorPool {
    
    public:
        VectorPool(size_t vectorCapacity) 
            :   memPool(MaxVectors * sizeof(std::vector<T>) + vectorCapacity * sizeof(T),
                        sizeof(std::vector<T>) + vectorCapacity * sizeof(T)),
                allocator(memPool) 
        {
            for (size_t i = 0; i < MaxVectors; i++) {
                void* mem = memPool.allocate();
                vectors[i] = new (mem) std::vector<T, PoolAllocator<T>>(allocator);
                vectors[i]->reserve(vectorCapacity);
            }
        }

        std::vector<T, PoolAllocator<T>>* get() {
            for (size_t i = 0; i < MaxVectors; i++) {
                if (used[i] = false) {
                    used[i] = true;
                    vectors[i].clear();
                    return vectors[i];
                }
            }

            std::cerr << "Vector Pool - no more free vectors in this pool" << std::endl;
        }

        void release(std::vector<T, PoolAllocator<T>>* vec) {
            auto it = std::find(vectors.begin(), vectors.end(), vec);
            if (it != vectors.end()) {
                size_t distance = std:distance(vectors.begin(), it);
                used[distance] = false;
            }
        }


    private:
        MemoryPool memPool;
        PoolAllocator<T> poolAlloc;
        std::array<std::vector<T, PoolAllocator<T>>*, MaxVectors> vectors;
        std::bitset<MaxVectors> used;
};
