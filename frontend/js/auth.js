/* ============================================================
   auth.js — Login & Registration
   ============================================================ */

/* ---------- LOGIN ---------- */
const loginForm = document.getElementById("loginForm");
if (loginForm) {
  loginForm.addEventListener("submit", async (e) => {
    e.preventDefault();
    const email = document.getElementById("loginEmail").value.trim();
    const password = document.getElementById("loginPassword").value;

    const btn = loginForm.querySelector("button[type=submit]");
    btn.disabled = true;
    btn.textContent = "Logging in...";

    const res = await api("/api/login", {
      method: "POST",
      body: { email, password },
    });

    btn.disabled = false;
    btn.textContent = "Login";

    if (res.success) {
      showAlert("loginAlert", "success", "Login successful! Redirecting...");
      setTimeout(() => (window.location.href = "index.html"), 600);
    } else {
      showAlert("loginAlert", "danger", res.message || "Login failed.");
    }
  });
}

/* ---------- REGISTER ---------- */
const registerForm = document.getElementById("registerForm");
if (registerForm) {
  registerForm.addEventListener("submit", async (e) => {
    e.preventDefault();
    const fullName = document.getElementById("regFullName").value.trim();
    const email = document.getElementById("regEmail").value.trim();
    const phone = document.getElementById("regPhone").value.trim();
    const password = document.getElementById("regPassword").value;
    const confirmPassword = document.getElementById("regConfirm").value;

    if (password !== confirmPassword) {
      showAlert("registerAlert", "danger", "Passwords do not match.");
      return;
    }

    const btn = registerForm.querySelector("button[type=submit]");
    btn.disabled = true;
    btn.textContent = "Creating account...";

    const res = await api("/api/register", {
      method: "POST",
      body: { fullName, email, phone, password, confirmPassword },
    });

    btn.disabled = false;
    btn.textContent = "Register";

    if (res.success) {
      showAlert("registerAlert", "success", "Registration successful! Redirecting to login...");
      setTimeout(() => (window.location.href = "login.html"), 900);
    } else {
      showAlert("registerAlert", "danger", res.message || "Registration failed.");
    }
  });
}