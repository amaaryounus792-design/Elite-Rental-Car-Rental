/* ============================================================
   contact.js — Contact form submission
   ============================================================ */

const contactForm = document.getElementById("contactForm");
if (contactForm) {
  contactForm.addEventListener("submit", async (e) => {
    e.preventDefault();
    const name = document.getElementById("cName").value.trim();
    const email = document.getElementById("cEmail").value.trim();
    const subject = document.getElementById("cSubject").value.trim();
    const message = document.getElementById("cMessage").value.trim();

    const btn = contactForm.querySelector("button[type=submit]");
    btn.disabled = true;
    btn.textContent = "Sending...";

    const res = await api("/api/contact", {
      method: "POST",
      body: { name, email, subject, message },
    });

    btn.disabled = false;
    btn.textContent = "Send Message";

    if (res.success) {
      showAlert("contactAlert", "success", res.message || "Message sent!");
      contactForm.reset();
    } else {
      showAlert("contactAlert", "danger", res.message || "Failed to send.");
    }
  });
}