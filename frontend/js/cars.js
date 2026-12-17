/* ============================================================
   cars.js — Home featured, All Cars listing, Car Details
   ============================================================ */

/* ---------- HOME: featured cars ---------- */
async function loadFeaturedCars() {
  const container = document.getElementById("featuredCars");
  if (!container) return;
  container.innerHTML = `<div class="spinner-center"><div class="spinner-border text-warning"></div></div>`;

  const res = await api("/api/cars?sort=price_asc");
  if (!res.success) {
    container.innerHTML = `<div class="alert alert-danger">Failed to load cars.</div>`;
    return;
  }
  const featured = res.cars.slice(0, 6);
  container.innerHTML = featured.map((c) => renderCarCard(c)).join("");
}

/* ---------- HOME: search form ---------- */
const homeSearchForm = document.getElementById("homeSearchForm");
if (homeSearchForm) {
  homeSearchForm.addEventListener("submit", (e) => {
    e.preventDefault();
    const q = document.getElementById("homeSearchQ").value.trim();
    const pickup = document.getElementById("homePickup").value;
    const ret = document.getElementById("homeReturn").value;
    const params = new URLSearchParams();
    if (q) params.set("q", q);
    if (pickup) params.set("pickup", pickup);
    if (ret) params.set("return", ret);
    window.location.href = "cars.html?" + params.toString();
  });
}

/* ---------- ALL CARS page ---------- */
async function loadAllCars() {
  const grid = document.getElementById("carsGrid");
  if (!grid) return;

  const q = document.getElementById("filterQ")?.value.trim() || "";
  const category = document.getElementById("filterCategory")?.value || "";
  const availability = document.getElementById("filterAvailability")?.value || "";
  const minPrice = document.getElementById("filterMin")?.value || "";
  const maxPrice = document.getElementById("filterMax")?.value || "";
  const sort = document.getElementById("filterSort")?.value || "";

  const params = new URLSearchParams();
  if (q) params.set("q", q);
  if (category) params.set("category", category);
  if (availability) params.set("availability", availability);
  if (minPrice) params.set("minPrice", minPrice);
  if (maxPrice) params.set("maxPrice", maxPrice);
  if (sort) params.set("sort", sort);

  grid.innerHTML = `<div class="spinner-center"><div class="spinner-border text-warning"></div></div>`;

  const res = await api("/api/cars?" + params.toString());
  if (!res.success) {
    grid.innerHTML = `<div class="alert alert-danger">Failed to load cars.</div>`;
    return;
  }

  const countEl = document.getElementById("carCount");
  if (countEl) countEl.textContent = `${res.count} car${res.count !== 1 ? "s" : ""}`;

  const emptyEl = document.getElementById("emptyState");
  if (res.cars.length === 0) {
    grid.innerHTML = "";
    if (emptyEl) emptyEl.style.display = "block";
    return;
  }
  if (emptyEl) emptyEl.style.display = "none";
  grid.innerHTML = res.cars.map((c) => renderCarCard(c)).join("");
}

/* Bind filter controls if on cars page */
(function bindCarsFilters() {
  const applyBtn = document.getElementById("applyFilters");
  const clearBtn = document.getElementById("clearFilters");
  if (applyBtn) applyBtn.addEventListener("click", loadAllCars);

  if (clearBtn) {
    clearBtn.addEventListener("click", () => {
      ["filterQ", "filterCategory", "filterAvailability", "filterMin", "filterMax", "filterSort"]
        .forEach((id) => {
          const el = document.getElementById(id);
          if (el) el.value = "";
        });
      loadAllCars();
    });
  }

  // Prefill from query string (from home search)
  const urlParams = new URLSearchParams(window.location.search);
  const q = urlParams.get("q");
  if (q && document.getElementById("filterQ")) {
    document.getElementById("filterQ").value = q;
  }
})();

/* ---------- CAR DETAILS page ---------- */
async function loadCarDetails() {
  const container = document.getElementById("carDetailsContainer");
  if (!container) return;

  const urlParams = new URLSearchParams(window.location.search);
  const id = urlParams.get("id");
  if (!id) {
    container.innerHTML = `<div class="alert alert-warning">No car ID provided.</div>`;
    return;
  }

  container.innerHTML = `<div class="spinner-center"><div class="spinner-border text-warning"></div></div>`;

  const res = await api("/api/cars/" + encodeURIComponent(id));
  if (!res.success) {
    container.innerHTML = `<div class="alert alert-danger">${res.message || "Car not found."}</div>`;
    return;
  }
  const car = res.car;
  const availBadge = car.available
    ? `<span class="badge badge-available px-3 py-2">Available</span>`
    : `<span class="badge badge-unavailable px-3 py-2">Unavailable</span>`;
  const bookBtn = car.available
    ? `<a href="booking.html?carId=${encodeURIComponent(car.id)}" class="btn btn-warning btn-lg text-dark fw-semibold w-100">Book Now</a>`
    : `<button class="btn btn-secondary btn-lg w-100" disabled>Currently Unavailable</button>`;

  container.innerHTML = `
    <div class="row g-4">
      <div class="col-lg-6">
        <img src="${car.imagePath}" class="detail-image" alt="${car.brand} ${car.model}"
             onerror="this.src='https://via.placeholder.com/700x420?text=${encodeURIComponent(car.brand + ' ' + car.model)}'">
      </div>
      <div class="col-lg-6">
        <div class="d-flex justify-content-between align-items-start">
          <h2 class="fw-bold mb-1">${car.brand} ${car.model}</h2>
          ${availBadge}
        </div>
        <div class="text-muted mb-3">${car.year} • ${car.category}</div>
        <div class="fs-3 fw-bold text-warning mb-3">${fmtPrice(car.dailyPrice)} <small class="fs-6 text-muted fw-normal">/day</small></div>
        <p class="text-muted">${car.description || "Well-maintained vehicle available for rental."}</p>
        <div class="mb-3">
          <div class="detail-spec"><span>Registration Number</span><span>${car.registrationNumber}</span></div>
          <div class="detail-spec"><span>Transmission</span><span>${car.transmission}</span></div>
          <div class="detail-spec"><span>Fuel Type</span><span>${car.fuelType}</span></div>
          <div class="detail-spec"><span>Seating Capacity</span><span>${car.seatingCapacity} seats</span></div>
          <div class="detail-spec"><span>Category</span><span>${car.category}</span></div>
        </div>
        ${bookBtn}
        <a href="cars.html" class="btn btn-outline-secondary w-100 mt-2">← Back to All Cars</a>
      </div>
    </div>`;
}

/* ---------- Boot by page ---------- */
document.addEventListener("DOMContentLoaded", () => {
  if (document.getElementById("featuredCars")) loadFeaturedCars();
  if (document.getElementById("carsGrid")) loadAllCars();
  if (document.getElementById("carDetailsContainer")) loadCarDetails();
});