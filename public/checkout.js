
const statusMessage = document.getElementById("checkout-status");
const checkoutItems = document.getElementById("checkout-items");
const checkoutTotal = document.getElementById("checkout-total");
const placeOrderButton = document.getElementById("place-order-button");

async function loadSummary() {
    try {
        const response = await fetch("/cgi-bin/cart.cgi");
        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(data.error || "Could not load cart.");
        }

        checkoutItems.replaceChildren();

        if (data.items.length === 0) {
            statusMessage.textContent = "Your cart is empty.";
            checkoutTotal.textContent = "";
            return;
        }

        statusMessage.textContent = "";

        data.items.forEach(item => {
            const line = document.createElement("p");
            line.textContent =
                `${item.name} × ${item.quantity} = ₹${item.subtotal}`;
            checkoutItems.appendChild(line);
        });

        checkoutTotal.textContent =
            `Total Amount: ₹${Number(data.total).toFixed(2)}`;

        placeOrderButton.disabled = false;

    } catch (error) {
        statusMessage.textContent = error.message;
    }
}

placeOrderButton.addEventListener("click", async () => {
    if (!confirm("Confirm your order?")) return;

    placeOrderButton.disabled = true;
    statusMessage.textContent = "Processing your order...";

    try {
        const response = await fetch("/cgi-bin/checkout.cgi", {
            method: "POST"
        });

        const data = await response.json();

        if (!response.ok || !data.success) {
            throw new Error(data.error || "Checkout failed.");
        }

        statusMessage.textContent =
            `Order #${data.order_id} placed successfully!`;

        checkoutItems.replaceChildren();

        checkoutTotal.textContent =
            `Amount Paid (Simulated): ₹${Number(data.total).toFixed(2)}`;

        placeOrderButton.hidden = true;

    } catch (error) {
        statusMessage.textContent = error.message;
        placeOrderButton.disabled = false;
    }
});

loadSummary();
