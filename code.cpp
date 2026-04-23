
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <algorithm>

// Simple memory allocator using a free list
class MemoryAllocator {
private:
    // Header for each memory block
    struct BlockHeader {
        size_t size;           // Size of the block (excluding header)
        bool is_free;          // Whether the block is free
        BlockHeader* next;     // Next block in free list
    };
    
    static const size_t HEAP_SIZE = 1024 * 1024; // 1MB heap
    static const size_t ALIGNMENT = 8; // 8-byte alignment
    static const size_t MIN_BLOCK_SIZE = sizeof(BlockHeader) + ALIGNMENT;
    
    char heap[HEAP_SIZE];      // The actual heap memory
    BlockHeader* free_list;    // Head of the free list
    
    // Align size to nearest multiple of ALIGNMENT
    size_t align_size(size_t size) {
        return (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
    }
    
    // Initialize the heap with a single free block
    void initialize() {
        free_list = reinterpret_cast<BlockHeader*>(heap);
        free_list->size = HEAP_SIZE - sizeof(BlockHeader);
        free_list->is_free = true;
        free_list->next = nullptr;
    }
    
    // Find a free block that can fit the requested size
    BlockHeader* find_block(size_t size) {
        BlockHeader* current = free_list;
        BlockHeader* best_fit = nullptr;
        
        while (current) {
            if (current->is_free && current->size >= size) {
                if (!best_fit || current->size < best_fit->size) {
                    best_fit = current;
                }
            }
            current = current->next;
        }
        
        return best_fit;
    }
    
    // Split a block if it's larger than needed
    void split_block(BlockHeader* block, size_t size) {
        if (block->size >= size + MIN_BLOCK_SIZE) {
            char* block_end = reinterpret_cast<char*>(block) + sizeof(BlockHeader) + size;
            BlockHeader* new_block = reinterpret_cast<BlockHeader*>(block_end);
            
            new_block->size = block->size - size - sizeof(BlockHeader);
            new_block->is_free = true;
            new_block->next = block->next;
            
            block->size = size;
            block->is_free = false;
            block->next = nullptr;
            
            // Add the new block to the free list
            add_to_free_list(new_block);
        } else {
            block->is_free = false;
            block->next = nullptr;
        }
    }
    
    // Add a block to the free list
    void add_to_free_list(BlockHeader* block) {
        block->next = free_list;
        free_list = block;
    }
    
    // Coalesce adjacent free blocks
    void coalesce() {
        BlockHeader* current = free_list;
        
        while (current) {
            BlockHeader* next = free_list;
            while (next) {
                if (next != current) {
                    char* current_end = reinterpret_cast<char*>(current) + sizeof(BlockHeader) + current->size;
                    if (current_end == reinterpret_cast<char*>(next)) {
                        // Blocks are adjacent, merge them
                        current->size += sizeof(BlockHeader) + next->size;
                        current->next = next->next;
                        
                        // Restart the search as the list has changed
                        current = free_list;
                        next = free_list;
                        continue;
                    }
                }
                next = next->next;
            }
            current = current->next;
        }
    }

public:
    MemoryAllocator() {
        initialize();
    }
    
    // Allocate memory
    void* allocate(size_t size) {
        if (size == 0) return nullptr;
        
        size = align_size(size);
        
        BlockHeader* block = find_block(size);
        if (!block) {
            return nullptr; // No suitable block found
        }
        
        // Remove block from free list
        if (block == free_list) {
            free_list = block->next;
        } else {
            BlockHeader* prev = free_list;
            while (prev && prev->next != block) {
                prev = prev->next;
            }
            if (prev) {
                prev->next = block->next;
            }
        }
        
        split_block(block, size);
        return reinterpret_cast<void*>(reinterpret_cast<char*>(block) + sizeof(BlockHeader));
    }
    
    // Free allocated memory
    void deallocate(void* ptr) {
        if (!ptr) return;
        
        BlockHeader* block = reinterpret_cast<BlockHeader*>(reinterpret_cast<char*>(ptr) - sizeof(BlockHeader));
        block->is_free = true;
        block->next = nullptr;
        
        add_to_free_list(block);
        coalesce();
    }
};

// Global allocator instance
static MemoryAllocator allocator;

// Override malloc
extern "C" void* malloc(size_t size) {
    return allocator.allocate(size);
}

// Override free
extern "C" void free(void* ptr) {
    allocator.deallocate(ptr);
}

// Override calloc
extern "C" void* calloc(size_t num, size_t size) {
    size_t total_size = num * size;
    void* ptr = malloc(total_size);
    if (ptr) {
        std::memset(ptr, 0, total_size);
    }
    return ptr;
}

// Override realloc
extern "C" void* realloc(void* ptr, size_t size) {
    if (!ptr) {
        return malloc(size);
    }
    if (size == 0) {
        free(ptr);
        return nullptr;
    }
    
    // Simple implementation: allocate new memory, copy data, free old
    void* new_ptr = malloc(size);
    if (new_ptr) {
        // Copy the minimum of old and new size
        // Note: We don't have access to the original size, so this is a limitation
        // In a real implementation, we would store block sizes in the header
        std::memcpy(new_ptr, ptr, size);
        free(ptr);
    }
    
    return new_ptr;
}
