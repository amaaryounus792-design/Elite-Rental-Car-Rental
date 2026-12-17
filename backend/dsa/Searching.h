#pragma once
#include <vector>
#include <string>
#include "../models/Car.h"

namespace dsa {

// ---------- Linear Search ----------
template <typename T, typename Pred>
int linearSearch(const std::vector<T>& arr, Pred matches) {
    for (int i = 0; i < (int)arr.size(); ++i)
        if (matches(arr[i])) return i;
    return -1;
}

// ---------- Binary Search (array must be sorted by id ascending) ----------
int binarySearchCarById(const std::vector<Car>& sortedCars, const std::string& id);

// Sort helper that orders cars by id (needed before binary search)
void sortCarsById(std::vector<Car>& cars);

} // namespace dsa