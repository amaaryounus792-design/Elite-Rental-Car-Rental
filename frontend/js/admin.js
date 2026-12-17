/* ============================================================
   admin.js — Admin login, dashboard, cars, bookings, customers
   ============================================================ */

/* ---------- ADMIN LOGIN (admin/index.html) ---------- */
const adminLoginForm = document.getElementById("adminLoginForm");
if (adminLoginForm) {
  adminLoginForm.addEventListener("submit", async (e) => {
    e.preventDefault();
    const username = document.getElementById("adminUser").value.trim();
    const password = document.getElementById("adminPass").value;

    const btn = adminLoginForm.querySelector("button[type=submit]");
    btn.disabled = true;
    btn.textContent = "Signing in...";

    const res = await api("/api/admin/login", {
      method: "POST",
      body: { username, password },
    });

    btn.disabled = false;
    btn.textContent = "Sign In";

    if (res.success) {
      window.location.href = "dashboard.html";
    } else {
      showAlert("adminAlert", "danger", res.message || "Login failed.");
    }
  });
}

/* ---------- Admin page guard ---------- */
async function requireAdmin() {
  const s = await loadSession();
  if (!s || s.role !== "admin") {
    window.location.href = "index.html";
    return false;
  }
  return true;
}

/* ---------- Sidebar toggle (mobile) ---------- */
document.addEventListener("DOMContentLoaded", () => {
  const toggle = document.getElementById("sidebarToggle");
  const sidebar = document.getElementById("adminSidebar");
  if (toggle && sidebar) {
    toggle.addEventListener("click", () => sidebar.classList.toggle("open"));
  }
  const logoutBtn = document.getElementById("adminLogout");
  if (logoutBtn) {
    logoutBtn.addEventListener("click", async (e) => {
      e.preventDefault();
      await api("/api/logout", { method: "POST" });
      window.location.href = "index.html";
    });
  }
});

/* ============================================================
   DASHBOARD
   ============================================================ */
async function initDashboard() {
  if (!document.getElementById("dashboardStats")) return;
  if (!(await requireAdmin())) return;
  await loadDashboard();
}

async function loadDashboard() {
  const res = await api("/api/admin/dashboard");
  if (!res.success) {
    showAlert("dashboardAlert", "danger", res.message || "Failed to load stats.");
    return;
  }
  const s = res.stats;

  document.getElementById("dashboardStats").innerHTML = `
    <div class="col-md-3">
      <div class="stat-card bg-grad-1">
        <div class="stat-value">${s.totalCars}</div>
        <div class="stat-label">Total Cars</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-4">
        <div class="stat-value">${s.availableCars}</div>
        <div class="stat-label">Available Cars</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-2">
        <div class="stat-value">${s.unavailableCars}</div>
        <div class="stat-label">Unavailable Cars</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-3">
        <div class="stat-value">${s.totalCustomers}</div>
        <div class="stat-label">Total Customers</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-5">
        <div class="stat-value">${s.totalBookings}</div>
        <div class="stat-label">Total Bookings</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-6">
        <div class="stat-value">${s.pendingBookings}</div>
        <div class="stat-label">Pending Bookings</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-7">
        <div class="stat-value">${s.approvedBookings}</div>
        <div class="stat-label">Approved Bookings</div>
      </div>
    </div>
    <div class="col-md-3">
      <div class="stat-card bg-grad-8">
        <div class="stat-value">${fmtPrice(s.totalRevenue)}</div>
        <div class="stat-label">Total Revenue</div>
      </div>
    </div>`;

  // Recent bookings table
  const rb = document.getElementById("recentBookings");
  if (rb) {
    rb.innerHTML = s.recentBookings.length
      ? s.recentBookings.map((b) => `
        <tr>
          <td><code>${b.id}</code></td>
          <td>${b.customerName}</td>
          <td>${b.carBrand} ${b.carModel}</td>
          <td>${b.pickupDate} → ${b.returnDate}</td>
          <td>${statusBadge(b.status)}</td>
          <td>${fmtPrice(b.totalPrice)}</td>
        </tr>`).join("")
      : `<tr><td colspan="6" class="text-center text-muted py-3">No bookings yet.</td></tr>`;
  }

  // Recent customers
  const rc = document.getElementById("recentCustomers");
  if (rc) {
    rc.innerHTML = s.recentCustomers.length
      ? s.recentCustomers.map((c) => `
        <tr>
          <td>${c.fullName}</td>
          <td>${c.email}</td>
          <td>${c.phone}</td>
          <td>${c.createdAt || "—"}</td>
        </tr>`).join("")
      : `<tr><td colspan="4" class="text-center text-muted py-3">No customers yet.</td></tr>`;
  }

  // Pending queue + admin stack
  const queueEl = document.getElementById("pendingQueueList");
  if (queueEl) {
    queueEl.innerHTML = s.pendingQueue.length
      ? s.pendingQueue.map((id, i) => `<li><code>${id}</code>${i === 0 ? ' <span class="badge bg-warning text-dark">Next</span>' : ''}</li>`).join("")
      : `<li class="text-muted">Queue is empty.</li>`;
  }

  const stackEl = document.getElementById("adminStackList");
  if (stackEl) {
    stackEl.innerHTML = s.adminOperationStack.length
      ? s.adminOperationStack.map((op) => `<li class="small">${op}</li>`).join("")
      : `<li class="text-muted">No operations yet.</li>`;
  }
}

/* ============================================================
   MANAGE CARS
   ============================================================ */
let editingCarId = null;

async function initAdminCars() {
  if (!document.getElementById("carsTableBody")) return;
  if (!(await requireAdmin())) return;
  await loadCarsTable();

  document.getElementById("addCarBtn")?.addEventListener("click", () => openCarForm());
  document.getElementById("carForm")?.addEventListener("submit", saveCar);
  document.getElementById("carSearch")?.addEventListener("input", loadCarsTable);
}

async function loadCarsTable() {
  const tbody = document.getElementById("carsTableBody");
  const q = (document.getElementById("carSearch")?.value || "").toLowerCase();

  const res = await api("/api/cars");
  if (!res.success) { showAlert("carsAlert", "danger", res.message); return; }

  const cars = res.cars.filter((c) =>
    !q || (c.brand + " " + c.model).toLowerCase().includes(q)
  );

  tbody.innerHTML = cars.length
    ? cars.map((c) => `
      <tr>
        <td><code>${c.id}</code></td>
        <td><img src="${c.imagePath}" width="50" height="36" style="object-fit:cover;border-radius:6px"
                 onerror="this.style.display='none'"></td>
        <td>${c.brand} ${c.model}</td>
        <td>${c.year}</td>
        <td>${c.category}</td>
        <td>${fmtPrice(c.dailyPrice)}</td>
        <td>${c.available ? '<span class="badge badge-available">Yes</span>' : '<span class="badge badge-unavailable">No</span>'}</td>
        <td>
          <button class="btn btn-sm btn-outline-primary me-1 edit-car-btn" data-id="${c.id}">Edit</button>
          <button class="btn btn-sm btn-outline-danger delete-car-btn" data-id="${c.id}">Delete</button>
        </td>
      </tr>`).join("")
    : `<tr><td colspan="8" class="text-center text-muted py-3">No cars.</td></tr>`;

  tbody.querySelectorAll(".edit-car-btn").forEach((b) =>
    b.addEventListener("click", () => openCarForm(b.dataset.id))
  );
  tbody.querySelectorAll(".delete-car-btn").forEach((b) =>
    b.addEventListener("click", () => deleteCar(b.dataset.id))
  );
}

async function openCarForm(id = null) {
  editingCarId = id;
  const form = document.getElementById("carForm");
  form.reset();

  if (id) {
    const res = await api("/api/cars/" + encodeURIComponent(id));
    if (res.success) {
      const c = res.car;
      document.getElementById("carBrand").value = c.brand;
      document.getElementById("carModel").value = c.model;
      document.getElementById("carYear").value = c.year;
      document.getElementById("carCategory").value = c.category;
      document.getElementById("carReg").value = c.registrationNumber;
      document.getElementById("carPrice").value = c.dailyPrice;
      document.getElementById("carTransmission").value = c.transmission;
      document.getElementById("carFuel").value = c.fuelType;
      document.getElementById("carSeats").value = c.seatingCapacity;
      document.getElementById("carDesc").value = c.description;
      document.getElementById("carImage").value = c.imagePath;
      document.getElementById("carAvailable").checked = c.available;
    }
  }
  document.getElementById("carModalTitle").textContent = id ? "Edit Car" : "Add Car";
  new bootstrap.Modal(document.getElementById("carModal")).show();
}

async function saveCar(e) {
  e.preventDefault();
  const payload = {
    brand: document.getElementById("carBrand").value.trim(),
    model: document.getElementById("carModel").value.trim(),
    year: parseInt(document.getElementById("carYear").value, 10),
    category: document.getElementById("carCategory").value.trim(),
    registrationNumber: document.getElementById("carReg").value.trim(),
    dailyPrice: parseFloat(document.getElementById("carPrice").value),
    transmission: document.getElementById("carTransmission").value,
    fuelType: document.getElementById("carFuel").value,
    seatingCapacity: parseInt(document.getElementById("carSeats").value, 10),
    description: document.getElementById("carDesc").value.trim(),
    imagePath: document.getElementById("carImage").value.trim() || "assets/images/car1.jpg",
    available: document.getElementById("carAvailable").checked,
  };

  const res = editingCarId
    ? await api("/api/cars/" + encodeURIComponent(editingCarId), { method: "PUT", body: payload })
    : await api("/api/cars", { method: "POST", body: payload });

  if (res.success) {
    bootstrap.Modal.getInstance(document.getElementById("carModal")).hide();
    showAlert("carsAlert", "success", res.message);
    await loadCarsTable();
  } else {
    alert(res.message || "Failed to save car.");
  }
}

async function deleteCar(id) {
  if (!confirm("Delete this car?")) return;
  const res = await api("/api/cars/" + encodeURIComponent(id), { method: "DELETE" });
  if (res.success) {
    showAlert("carsAlert", "success", "Car deleted.");
    await loadCarsTable();
  } else {
    alert(res.message || "Delete failed.");
  }
}

/* ============================================================
   MANAGE BOOKINGS
   ============================================================ */
async function initAdminBookings() {
  if (!document.getElementById("bookingsTableBody")) return;
  if (!(await requireAdmin())) return;
  await loadBookingsTable();

  document.getElementById("bookingSearch")?.addEventListener("input", loadBookingsTable);
  document.getElementById("bookingStatusFilter")?.addEventListener("change", loadBookingsTable);
}

async function loadBookingsTable() {
  const tbody = document.getElementById("bookingsTableBody");
  const q = (document.getElementById("bookingSearch")?.value || "").toLowerCase();
  const statusFilter = document.getElementById("bookingStatusFilter")?.value || "";

  const res = await api("/api/bookings");
  if (!res.success) { showAlert("bookingsAlert", "danger", res.message); return; }

  let bookings = res.bookings;
  if (q) bookings = bookings.filter((b) =>
    b.id.toLowerCase().includes(q) ||
    b.customerName.toLowerCase().includes(q) ||
    (b.carBrand + " " + b.carModel).toLowerCase().includes(q)
  );
  if (statusFilter) bookings = bookings.filter((b) => b.status === statusFilter);

  tbody.innerHTML = bookings.length
    ? bookings.map((b) => `
      <tr>
        <td><code>${b.id}</code></td>
        <td>${b.customerName}</td>
        <td>${b.carBrand} ${b.carModel}</td>
        <td>${b.pickupDate} → ${b.returnDate}</td>
        <td>${fmtPrice(b.totalPrice)}</td>
        <td>${statusBadge(b.status)}</td>
        <td>${statusBadge(b.paymentStatus)}</td>
        <td>
          <select class="form-select form-select-sm status-select" data-id="${b.id}">
            ${["Pending", "Approved", "Rejected", "Cancelled", "Completed"]
              .map((s) => `<option ${s === b.status ? "selected" : ""}>${s}</option>`).join("")}
          </select>
          <select class="form-select form-select-sm payment-select mt-1" data-id="${b.id}">
            ${["Unpaid", "Paid", "Refunded"]
              .map((s) => `<option ${s === b.paymentStatus ? "selected" : ""}>${s}</option>`).join("")}
          </select>
        </td>
      </tr>`).join("")
    : `<tr><td colspan="8" class="text-center text-muted py-3">No bookings match.</td></tr>`;

  tbody.querySelectorAll(".status-select").forEach((sel) =>
    sel.addEventListener("change", () => updateBookingStatus(sel.dataset.id, sel.value))
  );
  tbody.querySelectorAll(".payment-select").forEach((sel) =>
    sel.addEventListener("change", () => updatePaymentStatus(sel.dataset.id, sel.value))
  );
}

async function updateBookingStatus(id, status) {
  const res = await api(`/api/bookings/${encodeURIComponent(id)}/status`, {
    method: "PUT", body: { status },
  });
  if (res.success) {
    showAlert("bookingsAlert", "success", `Booking ${id} → ${status}.`);
    await loadBookingsTable();
  } else {
    alert(res.message || "Update failed.");
    await loadBookingsTable();
  }
}

async function updatePaymentStatus(id, paymentStatus) {
  const res = await api(`/api/bookings/${encodeURIComponent(id)}/payment`, {
    method: "PUT", body: { paymentStatus },
  });
  if (res.success) {
    showAlert("bookingsAlert", "success", `Payment ${id} → ${paymentStatus}.`);
    await loadBookingsTable();
  } else {
    alert(res.message || "Update failed.");
  }
}

/* ============================================================
   MANAGE CUSTOMERS
   ============================================================ */
async function initAdminCustomers() {
  if (!document.getElementById("customersTableBody")) return;
  if (!(await requireAdmin())) return;
  await loadCustomersTable();
  document.getElementById("customerSearch")?.addEventListener("input", loadCustomersTable);
}

async function loadCustomersTable() {
  const tbody = document.getElementById("customersTableBody");
  const q = (document.getElementById("customerSearch")?.value || "").toLowerCase();

  const res = await api("/api/customers");
  if (!res.success) { showAlert("customersAlert", "danger", res.message); return; }

  let customers = res.customers;
  if (q) customers = customers.filter((c) =>
    c.fullName.toLowerCase().includes(q) ||
    c.email.toLowerCase().includes(q) ||
    c.id.toLowerCase().includes(q)
  );

  tbody.innerHTML = customers.length
    ? customers.map((c) => `
      <tr>
        <td><code>${c.id}</code></td>
        <td>${c.fullName}</td>
        <td>${c.email}</td>
        <td>${c.phone}</td>
        <td>${c.createdAt || "—"}</td>
        <td>${c.active ? '<span class="badge badge-available">Active</span>' : '<span class="badge badge-unavailable">Inactive</span>'}</td>
        <td>
          <button class="btn btn-sm btn-outline-primary me-1 view-customer-btn" data-id="${c.id}">View</button>
          <button class="btn btn-sm ${c.active ? "btn-outline-danger" : "btn-outline-success"} toggle-customer-btn" data-id="${c.id}" data-active="${c.active}">
            ${c.active ? "Deactivate" : "Activate"}
          </button>
        </td>
      </tr>`).join("")
    : `<tr><td colspan="7" class="text-center text-muted py-3">No customers.</td></tr>`;

  tbody.querySelectorAll(".view-customer-btn").forEach((b) =>
    b.addEventListener("click", () => viewCustomer(b.dataset.id))
  );
  tbody.querySelectorAll(".toggle-customer-btn").forEach((b) =>
    b.addEventListener("click", () => toggleCustomer(b.dataset.id, b.dataset.active === "true"))
  );
}

async function viewCustomer(id) {
  const res = await api("/api/customers/" + encodeURIComponent(id));
  if (!res.success) { alert(res.message); return; }
  const c = res.customer;
  const bookings = res.bookings || [];
  document.getElementById("customerModalBody").innerHTML = `
    <div class="mb-3">
      <div class="fw-bold">${c.fullName}</div>
      <div class="text-muted small">${c.email} • ${c.phone}</div>
      <div class="text-muted small">Joined: ${c.createdAt || "—"}</div>
    </div>
    <h6>Bookings (${bookings.length})</h6>
    <table class="table table-sm">
      <thead><tr><th>ID</th><th>Car</th><th>Dates</th><th>Status</th></tr></thead>
      <tbody>
        ${bookings.length
          ? bookings.map((b) => `<tr>
              <td><code>${b.id}</code></td>
              <td>${b.carBrand} ${b.carModel}</td>
              <td>${b.pickupDate} → ${b.returnDate}</td>
              <td>${statusBadge(b.status)}</td>
            </tr>`).join("")
          : `<tr><td colspan="4" class="text-muted text-center">No bookings.</td></tr>`}
      </tbody>
    </table>`;
  new bootstrap.Modal(document.getElementById("customerModal")).show();
}

async function toggleCustomer(id, isActive) {
  const newActive = !isActive;
  const res = await api(`/api/customers/${encodeURIComponent(id)}/status`, {
    method: "PUT", body: { active: newActive },
  });
  if (res.success) {
    showAlert("customersAlert", "success", `Customer ${newActive ? "activated" : "deactivated"}.`);
    await loadCustomersTable();
  } else {
    alert(res.message || "Update failed.");
  }
}

/* ---------- Boot by page ---------- */
document.addEventListener("DOMContentLoaded", () => {
  initDashboard();
  initAdminCars();
  initAdminBookings();
  initAdminCustomers();
});