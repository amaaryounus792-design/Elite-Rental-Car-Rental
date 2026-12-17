/* ============================================================
   ELITE RENTAL — main.js
   Shared utilities: api(), session(), navbar, formatting
   ============================================================ */

const API_BASE = ""; // same-origin

/**
 * Fetch wrapper.
 * @param {string} path
 * @param {object} opts { method, body, headers }
 * @returns {Promise<object>} parsed JSON (always resolves; throws on network error)
 */
async function api(path, opts = {}) {
  const config = {
    method: opts.method || "GET",
    credentials: "same-origin",
    headers: { "Content-Type": "application/json", ...(opts.headers || {}) },
  };
  if (opts.body !== undefined) {
    config.body = typeof opts.body === "string" ? opts.body : JSON.stringify(opts.body);
  }
  const res = await fetch(API_BASE + path, config);
  let data;
  try {
    data = await res.json();
  } catch (e) {
    data = { success: false, message: "Invalid server response." };
  }
  data._status = res.status;
  return data;
}

/* ---------- Currency ---------- */
function fmtPrice(n) {
  return "Rs " + Number(n || 0).toLocaleString("en-PK", { maximumFractionDigits: 0 });
}

/* ---------- Alert helper ---------- */
function showAlert(containerId, type, message) {
  const el = document.getElementById(containerId);
  if (!el) return;
  el.innerHTML = `<div class="alert alert-${type} alert-dismissible fade show" role="alert">
      ${message}
      <button type="button" class="btn-close" data-bs-dismiss="alert"></button>
    </div>`;
}

/* ---------- Session management ---------- */
let CURRENT_SESSION = null;

async function loadSession() {
  const res = await api("/api/session");
  if (res.success && res.data) {
    CURRENT_SESSION = res.data;
  } else {
    CURRENT_SESSION = null;
  }
  return CURRENT_SESSION;
}

function isLoggedInCustomer() {
  return CURRENT_SESSION && CURRENT_SESSION.role === "customer";
}

function isLoggedInAdmin() {
  return CURRENT_SESSION && CURRENT_SESSION.role === "admin";
}

/* ---------- Navbar state ---------- */
function renderNavbarState() {
  const loginEl = document.getElementById("navLogin");
  const regEl = document.getElementById("navRegister");
  const bookEl = document.getElementById("navBookings");
  const logoutEl = document.getElementById("navLogout");

  if (isLoggedInCustomer()) {
    if (loginEl) loginEl.style.display = "none";
    if (regEl) regEl.style.display = "none";
    if (bookEl) bookEl.style.display = "block";
    if (logoutEl) logoutEl.style.display = "block";
  } else {
    if (loginEl) loginEl.style.display = "block";
    if (regEl) regEl.style.display = "block";
    if (bookEl) bookEl.style.display = "none";
    if (logoutEl) logoutEl.style.display = "none";
  }

  const logoutLink = document.getElementById("logoutLink");
  if (logoutLink && !logoutLink._bound) {
    logoutLink._bound = true;
    logoutLink.addEventListener("click", async (e) => {
      e.preventDefault();
      await api("/api/logout", { method: "POST" });
      CURRENT_SESSION = null;
      window.location.href = "index.html";
    });
  }
}

/* ---------- Protect customer-only pages ---------- */
async function requireCustomerLogin(redirectTo = "login.html") {
  const s = await loadSession();
  if (!isLoggedInCustomer()) {
    window.location.href = redirectTo;
    return false;
  }
  return true;
}

/* ---------- Date helpers ---------- */
function todayISO() {
  const d = new Date();
  return d.toISOString().split("T")[0];
}

function setMinDates() {
  document.querySelectorAll('input[type="date"]').forEach((inp) => {
    if (!inp.min) inp.min = todayISO();
  });
}

/* ---------- Car card renderer (shared) ---------- */
function renderCarCard(car, options = {}) {
  const availBadge = car.available
    ? `<span class="badge badge-available">Available</span>`
    : `<span class="badge badge-unavailable">Unavailable</span>`;

  const bookBtn = car.available
    ? `<a href="booking.html?carId=${encodeURIComponent(car.id)}" class="btn btn-warning btn-sm text-dark fw-semibold">Book Now</a>`
    : `<button class="btn btn-secondary btn-sm" disabled>Unavailable</button>`;

  return `
    <div class="col-md-6 col-xl-4">
      <div class="car-card">
        <img src="${car.imagePath}" class="car-img" alt="${car.brand} ${car.model}"
             onerror="this.src='https://via.placeholder.com/400x220?text=${encodeURIComponent(car.brand + ' ' + car.model)}'">
        <div class="card-body">
          <div class="d-flex justify-content-between align-items-start mb-1">
            <h6 class="car-title mb-0">${car.brand} ${car.model}</h6>
            ${availBadge}
          </div>
          <div class="car-meta mb-2">${car.year} • ${car.category}</div>
          <div class="car-meta mb-2">
            ⚙️ ${car.transmission} • ⛽ ${car.fuelType} • 👥 ${car.seatingCapacity} seats
          </div>
          <div class="d-flex justify-content-between align-items-center mb-3">
            <span class="car-price">${fmtPrice(car.dailyPrice)}<small class="text-muted fw-normal"> /day</small></span>
          </div>
          <div class="d-grid gap-2 d-flex">
            <a href="car-details.html?id=${encodeURIComponent(car.id)}" class="btn btn-outline-dark btn-sm flex-fill">View Details</a>
            ${bookBtn}
          </div>
        </div>
      </div>
    </div>`;
}

/* ---------- Boot ---------- */
document.addEventListener("DOMContentLoaded", async () => {
  await loadSession();
  renderNavbarState();
  setMinDates();
});