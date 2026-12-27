#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <sys/mman.h>
#include <unistd.h>

unsigned char* mem = nullptr;
std::size_t capacity = 0;
std::size_t offset = 0;
std::size_t page_size = 0;

bool init(std::size_t requested_size) {
  if (mem != nullptr || requested_size == 0) return false;

  long ps = sysconf(_SC_PAGESIZE);
  if (ps <= 0) return false;
  std::size_t os_page = static_cast<std::size_t>(ps);

  if (requested_size > SIZE_MAX - (os_page - 1)) return false;
  std::size_t mapped_size = (requested_size + os_page - 1) & ~(os_page - 1);

  void* raw = mmap(nullptr, mapped_size, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (raw == MAP_FAILED) return false;

  mem = static_cast<unsigned char*>(raw);
  capacity = mapped_size;
  offset = 0;
  page_size = os_page;
  return true;
}

void destroy() {
  if (mem != nullptr) {
    if (munmap(mem, capacity) != 0) {
      std::cerr << "Warning: munmap failed\n";
    }
    mem = nullptr;
    capacity = 0;
    offset = 0;
    page_size = 0;
  }
}

void* alloc(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) {
  if (mem == nullptr) return nullptr;

  if (alignment == 0 || (alignment & (alignment - 1)) != 0) return nullptr;
  if (alignment > page_size) return nullptr;

  if (alignment - 1 > SIZE_MAX - offset) return nullptr;
  std::size_t aligned_offset = (offset + alignment - 1) & ~(alignment - 1);

  if (aligned_offset > capacity || size > capacity - aligned_offset) {
    return nullptr;
  }

  void* ptr = &mem[aligned_offset];
  offset = aligned_offset + size;
  return ptr;
}

void reset() {
  offset = 0;
}

struct Point {
  int X;
  int Y;
};

bool is_aligned(const void* ptr, std::size_t alignment) {
  return (reinterpret_cast<std::uintptr_t>(ptr) % alignment) == 0;
}

int main() {
  // Request 1 MB of virtual memory from the OS.
  if (!init(1024 * 1024)) {
    std::cerr << "Failed to map memory\n";
    return EXIT_FAILURE;
  }

  std::cout << "OS page size: " << page_size << " bytes\n";
  std::cout << "Mapped capacity: " << capacity << " bytes at "
            << static_cast<void*>(mem) << "\n\n";


  void* raw_c = alloc(sizeof(char), alignof(char));
  void* raw_p = alloc(sizeof(Point), alignof(Point));
  void* raw_d = alloc(sizeof(double), 64);  
  if (!raw_c || !raw_p || !raw_d) {
    std::cerr << "Out of memory\n";
    destroy();
    return EXIT_FAILURE;
  }

  char* c = new (raw_c) char('A');
  Point* p = new (raw_p) Point{69, 67};
  double* d = new (raw_d) double(3.14);

  assert(is_aligned(c, alignof(char)));
  assert(is_aligned(p, alignof(Point)));
  assert(is_aligned(d, 64));

  std::cout << "char:   " << *c << " at " << static_cast<void*>(c) << "\n";
  std::cout << "Point:  (" << p->X << ", " << p->Y << ") at " << static_cast<void*>(p) << "\n";
  std::cout << "double: " << *d << " at " << static_cast<void*>(d) << " (64-byte aligned)\n\n";

  // 2. Allocate 10,000 Points (~80 KB), well beyond the old 1024-byte static array.
  Point* first_in_batch = nullptr;
  Point* last_in_batch = nullptr;
  for (int i = 0; i < 10000; ++i) {
    void* raw = alloc(sizeof(Point), alignof(Point));
    if (!raw) {
      std::cerr << "Out of memory at iteration " << i << "\n";
      destroy();
      return EXIT_FAILURE;
    }
    Point* pt = new (raw) Point{i, i * 2};
    if (i == 0) first_in_batch = pt;
    last_in_batch = pt;
  }

  std::cout << "Batch first: (" << first_in_batch->X << ", " << first_in_batch->Y
            << ") at " << static_cast<void*>(first_in_batch) << "\n";
  std::cout << "Batch last:  (" << last_in_batch->X << ", " << last_in_batch->Y
            << ") at " << static_cast<void*>(last_in_batch) << "\n";
  std::cout << "Total bytes used: " << offset << " / " << capacity << "\n\n";

  reset();
  void* raw_after_reset = alloc(sizeof(Point), alignof(Point));
  assert(raw_after_reset == mem);
  std::cout << "After reset, next alloc lands at: " << raw_after_reset << "\n";

  destroy();
  return EXIT_SUCCESS;
}
