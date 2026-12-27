#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>

struct Point {
  int X;
  int Y;
};

alignas(std::max_align_t) unsigned char mem[1024]; 
std::size_t offset;

void* alloc(std::size_t size, std::size_t alignment = alignof(std::max_align_t)) {

  if (alignment == 0 || (alignment & (alignment - 1)) != 0) return nullptr;

  std::size_t aligned_offset = (offset + alignment - 1) & ~(alignment - 1);

  if (aligned_offset > sizeof(mem) || size > sizeof(mem) - offset) return nullptr;

  void* ptr_to_allocate = &mem[aligned_offset];
  offset = aligned_offset + size;

  return ptr_to_allocate;
}

void reset() {
  offset = 0;
}

bool is_aligned(const void* ptr, std::size_t alignment) {
  return (reinterpret_cast<std::uintptr_t>(ptr) % alignment == 0);
}

int main() {

  std::cout << "offset before char: " << offset << "\n";
  void* raw_c = alloc(sizeof(char) /*, alignof(char)*/);
  if (!raw_c) {
    std::cerr << "Out of memory\n";
    return EXIT_FAILURE;
  }
  char* c = new (raw_c) char('A');
  std::cout << "offset after char: " << offset << "\n";

  std::cout << "offset before Point: " << offset << "\n";
  void* raw_p = alloc(sizeof(Point) /*, alignof(Point)*/);
  if (!raw_p) {
    std::cerr << "Out of memory\n";
    return EXIT_FAILURE;
  }
  Point* p = new (raw_p) Point{12, 13};
  std::cout << "offset after Point: " << offset << "\n";

  std::cout << "offset before double: " << offset << "\n";
  void* raw_d = alloc(sizeof(double)  /*, alignof(double)*/);
  if (!raw_d) {
    std::cerr << "Out of memory\n";
    return EXIT_FAILURE;
  }
  double* d = new (raw_d) double(3.14);
  std::cout << "offset after double: " << offset << "\n";


  assert(is_aligned(c, alignof(char)));
  assert(is_aligned(p, alignof(Point)));
  assert(is_aligned(d, alignof(double)));

  std::cout << "char:   " << *c << " at " << static_cast<void*>(c) << "\n";
  std::cout << "Point:  (" << p->X << ", " << p->Y << ") at " << static_cast<void*>(p) << "\n";
  std::cout << "double: " << *d << " at " << static_cast<void*>(d) << "\n";
  std::cout << "bytes used (including padding): " << offset << "\n";


  reset();
  void* raw_p2 = alloc(sizeof(Point), alignof(Point));
  if (!raw_p2) return EXIT_FAILURE;
  Point* p2 = new (raw_p2) Point{34, 78};
  std::cout << "after reset, Point: (" << p2->X << ", " << p2->Y << ") at "
            << static_cast<void*>(p2) << "\n";

  return EXIT_SUCCESS;
}
