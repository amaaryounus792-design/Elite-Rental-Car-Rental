/* ============================================================
   my-bookings.js — Customer's own bookings
   ============================================================ */

async function initMyBookings() {
  const listEl = document.getElementById("myBookingsList");
  if (!listEl) return;

  const ok = await requireCustomerLogin("login.html?redirect=my-bookings.html");
  if (!ok) return;

  await loadMyBookings();
}

async function loadMyBookings() {
  const listEl = document.getElementById("myBookingsList");
  const emptyEl = document.getElementById("emptyBookings");
  listEl.innerHTML = `<div class="spinner-center"><div class="spinner-border text-warning"></div></div>`;

  const res = await api("/api/bookings");
  if (!res.success) {
    showAlert("myBookingsAlert", "danger", res.message || "Failed to load bookings.");
    listEl.innerHTML = "";
    return;
  }
  if (res.bookings.length === 0) {
    listEl.innerHTML = "";
    if (emptyEl) emptyEl.style.display = "block";
    return;
  }
  if (emptyEl) emptyEl.style.display = "none";

  listEl.innerHTML = res.bookings.map(renderBookingCard).join("");
  // Bind cancel buttons
  document.querySelectorAll(".cancel-booking-btn").forEach((btn) => {
    btn.addEventListener("click", () => cancelBooking(btn.dataset.id));
  });
}

function statusBadge(status) {
  const map = {
    Pending: "badge-pending",
    Approved: "badge-approved",
    Rejected: "badge-rejected",
    Cancelled: "badge-cancelled",
    Completed: "badge-completed",
    Unpaid: "badge-unpaid",
    Paid: "badge-paid",
    Refunded: "badge-refunded",
  };
  return `<span class="badge ${map[status] || "bg-secondary"}">${status}</span>`;
}

function renderBookingCard(b) {
  const canCancel = b.status === "Pending" || b.status === "Approved";
  const cancelBtn = canCancel
    ? `<button class="btn btn-sm btn-outline-danger cancel-booking-btn" data-id="${b.id}">Cancel Booking</button>`
    : `<button class="btn btn-sm btn-outline-secondary" disabled>No actions</button>`;

  return `
    <div class="col-lg-6">
      <div class="card border-0 shadow-sm rounded-4 h-100">
        <div class="card-body p-4">
          <div class="d-flex justify-content-between align-items-start mb-2">
            <div>
              <div class="fw-bold">${b.carBrand} ${b.carModel}</div>
              <div class="text-muted small">Booking ID: <code>${b.id}</code></div>
            </div>
            <div class="text-end">
              ${statusBadge(b.status)}
              <div class="mt-1">${statusBadge(b.paymentStatus)}</div>
            </div>
          </div>
          <hr>
          <div class="row g-2 small">
            <div class="col-6"><span class="text-muted">Pickup:</span><br><strong>${b.pickupDate}</strong></div>
            <div class="col-6"><span class="text-muted">Return:</span><br><strong>${b.returnDate}</strong></div>
            <div class="col-6"><span class="text-muted">Days:</span><br><strong>${b.rentalDays}</strong></div>
            <div class="col-6"><span class="text-muted">Total:</span><br><strong class="text-warning">${fmtPrice(b.totalPrice)}</strong></div>
            <div class="col-12 mt-2"><span class="text-muted">Pickup Location:</span> ${b.pickupLocation}</div>
            <div class="col-12"><span class="text-muted">Return Location:</span> ${b.returnLocation}</div>
          </div>
          <div class="d-flex justify-content-end mt-3">
            ${cancelBtn}
          </div>
        </div>
      </div>
    </div>`;
}

async function cancelBooking(id) {
  if (!confirm("Are you sure you want to cancel this booking?")) return;
  const res = await api("/api/bookings/" + encodeURIComponent(id), { method: "DELETE" });
  if (res.success) {
    showAlert("myBookingsAlert", "success", "Booking cancelled.");
    await loadMyBookings();
  } else {
    showAlert("myBookingsAlert", "danger", res.message || "Cancel failed.");
  }
}

document.addEventListener("DOMContentLoaded", initMyBookings);