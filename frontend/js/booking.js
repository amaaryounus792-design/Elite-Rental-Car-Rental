/* ============================================================
   booking.js — Booking page
   ============================================================ */

let SELECTED_CAR = null;

async function initBookingPage() {
  const form = document.getElementById("bookingForm");
  if (!form) return;

  // Require customer login
  const ok = await requireCustomerLogin("login.html?redirect=booking.html");
  if (!ok) return;

  // Prefill customer info
  const c = CURRENT_SESSION.customer;
  if (c) {
    document.getElementById("bCustomerName").value = c.fullName || "";
    document.getElementById("bPhone").value = c.phone || "";
    document.getElementById("bEmail").value = c.email || "";
  }

  // Load car from query string
  const urlParams = new URLSearchParams(window.location.search);
  const carId = urlParams.get("carId");
  if (!carId) {
    showAlert("bookingAlert", "warning", "No car selected. <a href='cars.html'>Browse cars</a>.");
    form.style.display = "none";
    return;
  }

  const res = await api("/api/cars/" + encodeURIComponent(carId));
  if (!res.success) {
    showAlert("bookingAlert", "danger", "Car not found. <a href='cars.html'>Browse cars</a>.");
    form.style.display = "none";
    return;
  }
  SELECTED_CAR = res.car;

  if (!SELECTED_CAR.available) {
    showAlert("bookingAlert", "warning", "This car is currently unavailable.");
    form.style.display = "none";
    return;
  }

  document.getElementById("bCar").value =
    `${SELECTED_CAR.brand} ${SELECTED_CAR.model} (${SELECTED_CAR.year}) — ${fmtPrice(SELECTED_CAR.dailyPrice)}/day`;

  document.getElementById("summaryCarInfo").innerHTML = `
    <div class="d-flex align-items-center">
      <img src="${SELECTED_CAR.imagePath}" alt="" width="80" height="60" style="object-fit:cover;border-radius:8px;"
           onerror="this.style.display='none'">
      <div class="ms-3">
        <div class="fw-bold">${SELECTED_CAR.brand} ${SELECTED_CAR.model}</div>
        <div class="text-muted small">${SELECTED_CAR.category} • ${SELECTED_CAR.transmission}</div>
      </div>
    </div>`;

  document.getElementById("sumDaily").textContent = fmtPrice(SELECTED_CAR.dailyPrice);

  // Bind date listeners
  const pickup = document.getElementById("bPickup");
  const ret = document.getElementById("bReturn");
  pickup.addEventListener("change", updateSummary);
  ret.addEventListener("change", updateSummary);

  // Form submit
  form.addEventListener("submit", submitBooking);
}

function daysBetween(a, b) {
  const da = new Date(a + "T00:00:00");
  const db = new Date(b + "T00:00:00");
  return Math.round((db - da) / 86400000);
}

function updateSummary() {
  const pickup = document.getElementById("bPickup").value;
  const ret = document.getElementById("bReturn").value;
  const daysEl = document.getElementById("sumDays");
  const totalEl = document.getElementById("sumTotal");

  if (!pickup || !ret || !SELECTED_CAR) {
    daysEl.textContent = "0";
    totalEl.textContent = fmtPrice(0);
    return;
  }
  const days = daysBetween(pickup, ret);
  if (days < 1) {
    daysEl.textContent = "0";
    totalEl.textContent = fmtPrice(0);
    return;
  }
  daysEl.textContent = days;
  totalEl.textContent = fmtPrice(days * SELECTED_CAR.dailyPrice);
}

async function submitBooking(e) {
  e.preventDefault();
  const pickup = document.getElementById("bPickup").value;
  const ret = document.getElementById("bReturn").value;
  const pickupLoc = document.getElementById("bPickupLoc").value.trim();
  const returnLoc = document.getElementById("bReturnLoc").value.trim();

  if (!pickup || !ret) {
    showAlert("bookingAlert", "danger", "Please select pickup and return dates.");
    return;
  }
  if (ret <= pickup) {
    showAlert("bookingAlert", "danger", "Return date must be after pickup date.");
    return;
  }
  if (!pickupLoc || !returnLoc) {
    showAlert("bookingAlert", "danger", "Pickup and return locations are required.");
    return;
  }

  const btn = document.querySelector("#bookingForm button[type=submit]");
  btn.disabled = true;
  btn.textContent = "Confirming...";

  const res = await api("/api/bookings", {
    method: "POST",
    body: {
      carId: SELECTED_CAR.id,
      pickupDate: pickup,
      returnDate: ret,
      pickupLocation: pickupLoc,
      returnLocation: returnLoc,
    },
  });

  btn.disabled = false;
  btn.textContent = "Confirm Booking";

  if (res.success) {
    showAlert(
      "bookingAlert",
      "success",
      `Booking created! Booking ID: <strong>${res.booking.id}</strong>. Status: Pending.
       <a href="my-bookings.html" class="fw-bold">View My Bookings →</a>`
    );
    document.getElementById("bookingForm").style.display = "none";
  } else {
    showAlert("bookingAlert", "danger", res.message || "Booking failed.");
  }
}

document.addEventListener("DOMContentLoaded", initBookingPage);