#pragma once
#include <vector>
#include <functional>
#include <algorithm>

namespace dsa {

template <typename T, typename Compare>
void bubbleSort(std::vector<T>& arr, Compare cmp) {
    int n = (int)arr.size();
    for (int i = 0; i < n - 1; ++i) {
        bool swapped = false;
        for (int j = 0; j < n - i - 1; ++j) {
            if (cmp(arr[j + 1], arr[j])) {
                std::swap(arr[j], arr[j + 1]);
                swapped = true;
            }
        }
        if (!swapped) break;
    }
}

template <typename T, typename Compare>
void selectionSort(std::vector<T>& arr, Compare cmp) {
    int n = (int)arr.size();
    for (int i = 0; i < n - 1; ++i) {
        int minIdx = i;
        for (int j = i + 1; j < n; ++j)
            if (cmp(arr[j], arr[minIdx])) minIdx = j;
        if (minIdx != i) std::swap(arr[i], arr[minIdx]);
    }
}

template <typename T, typename Compare>
void insertionSort(std::vector<T>& arr, Compare cmp) {
    int n = (int)arr.size();
    for (int i = 1; i < n; ++i) {
        T key = arr[i];
        int j = i - 1;
        while (j >= 0 && cmp(key, arr[j])) {
            arr[j + 1] = arr[j];
            --j;
        }
        arr[j + 1] = key;
    }
}

} // namespace dsa