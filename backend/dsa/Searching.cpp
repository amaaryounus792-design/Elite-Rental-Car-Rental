#include "Searching.h"
#include <algorithm>

namespace dsa {

int binarySearchCarById(const std::vector<Car>& sortedCars, const std::string& id) {
    int lo = 0, hi = (int)sortedCars.size() - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        if (sortedCars[mid].id == id) return mid;
        if (sortedCars[mid].id < id) lo = mid + 1;
        else hi = mid - 1;
    }
    return -1;
}

void sortCarsById(std::vector<Car>& cars) {
    std::sort(cars.begin(), cars.end(),
              [](const Car& a, const Car& b) { return a.id < b.id; });
}

} // namespace dsa