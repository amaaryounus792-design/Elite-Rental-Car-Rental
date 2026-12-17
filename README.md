# Elite Rental Car Rental

**Drive Your Dreams, Rent with Confidence.**

A complete, production-style car rental management system built for a **Data Structures & Algorithms** semester project.

- **Frontend:** HTML5, CSS3, Bootstrap 5, Vanilla JavaScript (fetch API)
- **Backend:** C++17 with cpp-httplib (HTTP) + nlohmann/json (JSON)
- **Storage:** C++ File Handling — JSON files under `data/`
- **No SQL database, no PHP, no Python, no Node.js backend**

---

## Project Objectives

- Provide a premium customer portal for browsing, searching, filtering, and booking cars.
- Provide an admin panel with four sections: Dashboard, Manage Cars, Manage Bookings, Manage Customers.
- Persist all application data through C++ file handling (`ifstream`/`ofstream`/`fstream`).
- Demonstrate real DSA implementations integrated into website operations:
  - Vectors / arrays for records
  - Linear search & binary search
  - Bubble, Selection, and Insertion sort
  - Singly linked list (activity log)
  - Queue (pending booking queue)
  - Stack (admin operation history)
  - Hash map (sessions, ID indexing)
- Apply business rules: no double bookings on overlapping dates, unique IDs, password hashing, RBAC.

---

## Features

### Customer Portal
- Home page with hero, search form, featured cars
- All Cars with search, filters (category, availability, price), and sort (price asc/desc, name)
- Car Details page with full specs
- Booking form with date validation, live total calculation, and overlap prevention
- Registration / Login with SHA-256 hashed passwords + salt
- My Bookings with cancel option
- About Us, Contact Us (saved to `contact_messages.json`)

### Admin Panel (`/admin/`)
- **Dashboard** — 8 live stats + recent bookings + recent customers + pending queue (FIFO) + operation stack
- **Manage Cars** — add / edit / delete / toggle availability / update price
- **Manage Bookings** — search, filter by status, approve/reject/cancel, update payment status
- **Manage Customers** — view, search, activate/deactivate, inspect booking history

---

## Folder Structure
Elite-Rental-Car-Rental/
├── frontend/
│ ├── .html (9 customer pages)
│ ├── admin/.html (5 admin pages)
│ ├── css/ (style.css, admin.css, responsive.css)
│ ├── js/ (main, cars, booking, auth, contact, my-bookings, admin)
│ └── assets/images/ (car1.jpg … car12.jpg)
├── backend/
│ ├── main.cpp
│ ├── server.h / server.cpp
│ ├── models/ (Car.h, Customer.h, Booking.h)
│ ├── services/ (Auth, Car, Booking, Customer, Contact)
│ ├── storage/ (FileHandler.h/.cpp)
│ ├── dsa/ (Searching, Sorting, LinkedList, Queue, Stack)
│ └── utils/ (Sha256, Validation, Helpers)
├── data/ (cars.json, customers.json, bookings.json, contact_messages.json, admin.json)
├── include/ (httplib.h, json.hpp)
├── docs/ (README, DSA_Explanation, Project_Report, API_Documentation)
└── CMakeLists.txt

---

## Dependencies

| Library | Version | Type | Purpose |
|---|---|---|---|
| cpp-httplib | ≥ 0.14 | header-only | HTTP server |
| nlohmann/json | ≥ 3.11 | header-only | JSON parse/serialize |
| MinGW-w64 g++ | ≥ 8.1 | compiler | C++17 |
| CMake (optional) | ≥ 3.15 | build | alternative to direct g++ |

**No external crypto library** — SHA-256 is implemented in `backend/utils/Sha256.h`.

---

## Installation & Running (Windows + VS Code)

### 1. Install MinGW-w64

Use MSYS2 (recommended):
```bash
pacman -Syu
pacman -S --needed base-devel mingw-w64-ucrt-x86_64-gcc
Add C:\msys64\ucrt64\bin to PATH. Verify with g++ --version.

2. Download header-only libraries
mkdir include
cd include
curl -L -o httplib.h https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.14.3/httplib.h
curl -L -o json.hpp https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp
3. Compile the backend
From the project root (where backend/, frontend/, data/ live):
g++ -std=c++17 -O2 -Iinclude -Ibackend ^
    backend/main.cpp ^
    backend/server.cpp ^
    backend/storage/FileHandler.cpp ^
    backend/services/AuthService.cpp ^
    backend/services/CarService.cpp ^
    backend/services/BookingService.cpp ^
    backend/services/CustomerService.cpp ^
    backend/services/ContactService.cpp ^
    backend/dsa/Searching.cpp ^
    backend/dsa/LinkedList.cpp ^
    -o elite_server.exe -lws2_32

Or with CMake:

cmake -S . -B build -G "MinGW Makefiles"
cmake --build build
4. Run the server
./elite_server.exe
You should see:

====================================================
  ELITE RENTAL CAR RENTAL — C++ Backend
  Listening on   : http://localhost:8080
  Website        : http://localhost:8080/
  Admin Panel    : http://localhost:8080/admin/
  Data directory : data
  Default admin  : admin / admin123 (change in data/admin.json)
====================================================

5. Open in browser
Customer site: http://localhost:8080/

Admin panel: http://localhost:8080/admin/

6. First-run admin account
On first start, if data/admin.json is missing or its passwordHash is empty, the server auto-creates:

username: admin

password: admin123

Change it by editing data/admin.json (compute the new hash with the helper in docs/API_Documentation.md → Admin password).

How File Handling Works
All persistent data is stored as JSON files under data/. The FileHandler class (see backend/storage/FileHandler.cpp) provides:

ensureFile(path, default) — creates the file with valid default JSON if missing; if an existing file is corrupt (cannot parse), it backs it up to <file>.corrupt and resets it.

readJson(path, default) — reads & parses; returns default if empty or invalid.

writeJson(path, data) — writes atomically: writes to <path>.tmp, then renames over the original. Reduces risk of corruption on crash.

readArray / writeArray — convenience wrappers for array documents.

initializeDataDirectory(dir) — called at server startup.

On every state change (register, add car, create booking, approve booking, …), the affected array is rewritten atomically. Data survives server restarts.

Business Rules
A customer cannot book an unavailable car.

A car cannot have overlapping approved bookings.

Pickup date must be ≥ today; return must be after pickup.

Total price is always calculated on the backend (never trusted from the client).

Each car / customer / booking has a unique ID.

Customers cannot view or modify other customers' bookings.

Customers cannot call admin endpoints (RBAC via session token).

Only admins can manage cars and approve/reject bookings.

Rejected / cancelled bookings do not block future bookings.

Re-checked overlap on admin approval.

Passwords are never stored in plain text — salted SHA-256.

Overlap definition: half-open interval [pickup, return). The return date is the checkout day — the car is available again starting the day after.

Documentation
docs/DSA_Explanation.md — every data structure/algorithm with complexity and examples

docs/Project_Report.md — university-style semester report

docs/API_Documentation.md — every endpoint with request/response examples

Known Limitations (Academic Project)
No real payment gateway — payment status is a manual admin field.

Sessions are in-memory — restarting the server invalidates all logins.

Single-process file writes — a mutex guards shared state, but the system is not designed for multi-instance deployments.

Password hashing is SHA-256 + salt — acceptable for a course project; production systems should use bcrypt/argon2 with a proper cost parameter.

No HTTPS — deploy behind a reverse proxy (nginx) for TLS.

Car images are file paths — uploads are not implemented; place images under frontend/assets/images/.

No email delivery — the contact form saves messages to contact_messages.json; no outbound email.


---

## 12.2 `docs/DSA_Explanation.md`

```markdown
# DSA Explanation — Elite Rental Car Rental

Every data structure and algorithm below is **implemented in real C++ code** and **wired into live website operations**. No disconnected demo programs.

---

## 1. Vectors / Dynamic Arrays

**File:** `backend/services/CarService.cpp`, `BookingService.cpp`, `CustomerService.cpp`

**Where used:** Loading all cars, customers, and bookings from JSON files into `std::vector<T>`.

**Why:** O(1) random access, contiguous memory, easy iteration. All filter/sort/search operations operate on these vectors.

**Operations:**
- **Insert** — `push_back` is amortized O(1). Used when adding a car (`CarService::addCar`).
- **Delete** — `std::remove_if` + `erase` is O(n) (`CarService::deleteCar`).
- **Update** — direct index assignment after search (O(n) to find, O(1) to modify).
- **Traversal** — range-for loop over the vector (O(n)).

**Complexity:** Read file O(n) · Filter O(n) · Sort O(n²) with our custom sorts or O(n log n) with std::sort.

---

## 2. Linear Search

**File:** `backend/dsa/Searching.h` (template `linearSearch`)

**Where used:**
- Finding a customer by ID (`AuthService::findCustomerById`)
- Finding a booking by ID (`BookingService::getBookingById`)
- Finding a car by ID for edit/delete/update (`CarService::updateCar`, `deleteCar`, duplicate registration check)

**Why:** Data is not pre-sorted by ID in most files. Linear search works on unsorted arrays.

**Algorithm:**
```cpp
template <typename T, typename Pred>
int linearSearch(const std::vector<T>& arr, Pred matches) {
    for (int i = 0; i < (int)arr.size(); ++i)
        if (matches(arr[i])) return i;
    return -1;
}


Complexity: Best O(1), average O(n/2), worst O(n).

Practical example: Admin opens Manage Bookings and searches BKG-2003 — the service linearly scans bookings.json to find the row.

3. Binary Search
File: backend/dsa/Searching.cpp (binarySearchCarById)

Where used: CarService::getCarById — used by the Car Details page (GET /api/cars/:id) and by BookingService when validating the car.

Why: Car IDs follow the format CAR-1001, CAR-1002, … and are sorted lexicographically. Sorting the vector by ID first makes binary search possible.

Algorithm:

cpp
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
Important: getCarById first calls dsa::sortCarsById(cars) (std::sort, O(n log n)) and then binary search (O(log n)). Combined per-request cost: O(n log n). For a production system this would be cached; here it's an explicit demonstration.

Complexity: Binary search itself is O(log n). Sort-first cost is O(n log n).

Practical example: Opening /car-details.html?id=CAR-1006 triggers GET /api/cars/CAR-1006 → service sorts cars by ID → binary search finds the row → returns BMW 3 Series details.

4. Bubble Sort
File: backend/dsa/Sorting.h (bubbleSort)

Where used: CarService::queryCars when sort=price_asc — car price low to high on the All Cars page.

Algorithm: Repeatedly swap adjacent elements out of order, shrinking the range after each pass. Early exit if a pass makes no swaps.

Complexity: Best O(n) (already sorted), average/worst O(n²). Stable.

Practical example: User selects "Price: Low → High" on cars.html — GET /api/cars?sort=price_asc returns the fleet sorted from Alto (Rs 3,500) to Mercedes C-Class (Rs 28,000).

5. Selection Sort
File: backend/dsa/Sorting.h (selectionSort)

Where used: CarService::queryCars when sort=price_desc — car price high to low.

Algorithm: Repeatedly select the minimum (or maximum) from the unsorted suffix and swap it into position.

Complexity: Always O(n²). Not stable. Fewer swaps than bubble sort.

Practical example: User selects "Price: High → Low" → selection sort produces the descending list.

6. Insertion Sort
File: backend/dsa/Sorting.h (insertionSort)

Where used:

CarService::queryCars when sort=name — sorts cars alphabetically by brand + model.

BookingService::getBookingsForCustomer — sorts a customer's bookings by pickup date descending (most recent first).

Algorithm: Build a sorted prefix one element at a time by shifting larger elements right.

Complexity: Best O(n), average/worst O(n²). Stable. Excellent for nearly-sorted data (which a customer's bookings often are).

Practical example: Customer opens My Bookings — bookings appear newest-first because insertion sort orders them by pickupDate descending.

7. Singly Linked List
File: backend/dsa/LinkedList.h / LinkedList.cpp (ActivityList)

Where used: Recent booking activity feed shown on the admin Dashboard (GET /api/admin/dashboard → activity). Persisted by the server and rebuilt from data/activity.json on startup.

Operations implemented:

insertHead(id, description, timestamp) — O(1)

traverse(limit) — O(min(n, limit))

search(id) — O(n)

remove(id) — O(n)

Why a linked list: Activity logs grow at the head (most recent first). Inserting at head is O(1) with no shifting — better than a vector for this use case.

Complexity: Insert O(1), search O(n), remove O(n), traverse O(n).

Practical example: After POST /api/bookings, the new booking is pushed to the head of the activity list; the admin dashboard shows it at the top.

8. Queue (FIFO)
File: backend/dsa/Queue.h (BookingQueue)

Where used: Pending booking queue displayed on the admin Dashboard. Every new booking enqueues its ID; when an admin approves or rejects, the ID is dequeued. On server startup, BookingService::rebuildQueueFromPending() scans bookings.json for all Pending bookings and re-enqueues them in createdAt order.

Operations:

enqueue(id) — O(1)

dequeue() — O(1)

front() — O(1)

contains(id) / remove(id) — O(n)

Why a queue: Pending bookings should be handled in the order they arrived (FIFO). The admin sees the "Next" booking highlighted.

Practical example: Sara's booking BKG-2002

---

## Run the Complete Project on Windows

Open PowerShell in the project root and run these commands. This requires MinGW-w64 g++ on `PATH`.

```powershell
Set-Location "C:\Users\AMMAR -SAGAR\Downloads\Elite-Rental-Car-Rental"

# Download the header-only dependencies if they are not already present.
New-Item -ItemType Directory -Force include\nlohmann | Out-Null
if (-not (Test-Path include\httplib.h)) {
    curl.exe -L --fail "https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.14.3/httplib.h" -o include\httplib.h
}
if (-not (Test-Path include\nlohmann\json.hpp)) {
    curl.exe -L --fail "https://github.com/nlohmann/json/releases/download/v3.11.3/json.hpp" -o include\nlohmann\json.hpp
}

# Compile the C++17 backend.
g++ -std=c++17 -O2 -Iinclude -Ibackend `
    backend\main.cpp `
    backend\server.cpp `
    backend\storage\FileHandler.cpp `
    backend\services\AuthService.cpp `
    backend\services\CarService.cpp `
    backend\services\BookingService.cpp `
    backend\services\CustomerService.cpp `
    backend\services\ContactService.cpp `
    backend\dsa\Searching.cpp `
    backend\dsa\LinkedList.cpp `
    -o elite_server.exe -lws2_32

# Start the server (keep this terminal open; press Ctrl+C to stop it).
.\elite_server.exe
```

Once the server reports that it is listening, open:

- Customer website: <http://localhost:8080/>
- Admin panel: <http://localhost:8080/admin/>

Default admin login: `admin` / `admin123`.